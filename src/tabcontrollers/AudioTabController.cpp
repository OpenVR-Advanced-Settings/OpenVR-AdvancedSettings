#include "AudioTabController.h"
#include <QQuickWindow>
#include <QApplication>
#include <QtLogging>
#include <QtDebug>
#include "../overlaycontroller.h"
#include "../settings/settings.h"
#include "../settings/settings_object.h"
#include "../utils/update_rate.h"
#include "../utils/ImageUtils.h"
#include "../openvr/ovr_overlay_wrapper.h"
#ifdef _WIN32
#    include "audiomanager/AudioManagerWindows.h"
#elif defined( AUDIO_PIPEWIRE )
#    include "audiomanager/AudioManagerPipewire.h"
#elif defined( AUDIO_PULSE )
#    include "audiomanager/AudioManagerPulse.h"
#else
#    include "audiomanager/AudioManagerDummy.h"
#endif

// application namespace
namespace advsettings
{
namespace
{
    std::string getHmdStringProperty( vr::TrackedDeviceProperty property )
    {
        char buffer[vr::k_unMaxPropertyStringSize];
        vr::ETrackedPropertyError error = vr::TrackedProp_Success;
        vr::VRSystem()->GetStringTrackedDeviceProperty(
            vr::k_unTrackedDeviceIndex_Hmd,
            property,
            buffer,
            vr::k_unMaxPropertyStringSize,
            &error );
        return error == vr::TrackedProp_Success ? buffer : "";
    }
    //For w/e reason valve thought it was a good idea to make this per headset
    //they use the key and append hmd_name + model
    std::string getHmdAudioSettingKey( const char* setting )
    {
        const auto manufacturer
            = getHmdStringProperty( vr::Prop_ManufacturerName_String );
        const auto model = getHmdStringProperty( vr::Prop_ModelNumber_String );
        if ( manufacturer.empty() || model.empty() )
        {
            return "";
        }
        return std::string( setting ) + "_" + manufacturer + "_" + model;
    }

    void setHmdAudioString( const char* setting, const char* value )
    {
        const auto key = getHmdAudioSettingKey( setting );
        if ( key.empty() )
        {
            return;
        }
        vr::EVRSettingsError vrSettingsError;
        vr::VRSettings()->SetString(
            vr::k_pch_audio_Section, key.c_str(), value, &vrSettingsError );
        if ( vrSettingsError != vr::VRSettingsError_None )
        {
            qWarning() << "Could not write \"" << key << "\" setting: "
                       << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                              vrSettingsError );
        }
    }

    // Returns false if there is no HMD or no per-headset copy of the setting.
    bool getHmdAudioBool( const char* setting, bool& value )
    {
        const auto key = getHmdAudioSettingKey( setting );
        if ( key.empty() )
        {
            return false;
        }
        vr::EVRSettingsError vrSettingsError;
        const auto result = vr::VRSettings()->GetBool(
            vr::k_pch_audio_Section, key.c_str(), &vrSettingsError );
        if ( vrSettingsError != vr::VRSettingsError_None )
        {
            return false;
        }
        value = result;
        return true;
    }

    void setHmdAudioBool( const char* setting, const bool value )
    {
        const auto key = getHmdAudioSettingKey( setting );
        if ( key.empty() )
        {
            return;
        }
        vr::EVRSettingsError vrSettingsError;
        vr::VRSettings()->SetBool(
            vr::k_pch_audio_Section, key.c_str(), value, &vrSettingsError );
        if ( vrSettingsError != vr::VRSettingsError_None )
        {
            qWarning() << "Could not write \"" << key << "\" setting: "
                       << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                              vrSettingsError );
        }
    }

    void removeHmdAudioKey( const char* setting )
    {
        const auto key = getHmdAudioSettingKey( setting );
        if ( key.empty() )
        {
            return;
        }
        vr::EVRSettingsError vrSettingsError;
        vr::VRSettings()->RemoveKeyInSection(
            vr::k_pch_audio_Section, key.c_str(), &vrSettingsError );
        if ( vrSettingsError != vr::VRSettingsError_None )
        {
            qWarning() << "Could not remove \"" << key << "\" setting: "
                       << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                              vrSettingsError );
        }
    }
} // namespace

void AudioTabController::initStage1()
{
    vr::EVRSettingsError vrSettingsError;
#ifdef _WIN32
    audioManager.reset( new AudioManagerWindows() );
#elif defined( AUDIO_PIPEWIRE )
    audioManager.reset( new AudioManagerPipewire() );
#elif defined( AUDIO_PULSE )
    audioManager.reset( new AudioManagerPulse() );
#else
    audioManager.reset( new AudioManagerDummy() );
#endif
    audioManager->init( this );
    initOverride();
    m_playbackDevices = audioManager->getPlaybackDevices();
    m_recordingDevices = audioManager->getRecordingDevices();
    findPlaybackDeviceIndex( audioManager->getPlaybackDevId(), false );
    char deviceId[1024];
    vr::VRSettings()->GetString( vr::k_pch_audio_Section,
                                 vr::k_pch_audio_PlaybackMirrorDevice_String,
                                 deviceId,
                                 1024,
                                 &vrSettingsError );
    if ( vrSettingsError != vr::VRSettingsError_None )
    {
        qWarning() << "Could not read \""
                   << vr::k_pch_audio_PlaybackMirrorDevice_String
                   << "\" setting: "
                   << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                          vrSettingsError );
    }
    else
    {
        audioManager->setMirrorDevice( deviceId );
        findMirrorDeviceIndex( audioManager->getMirrorDevId(), false );
        lastMirrorDevId = deviceId;
        m_mirrorVolume = audioManager->getMirrorVolume();
        m_mirrorMuted = audioManager->getMirrorMuted();
    }
    findMicDeviceIndex( audioManager->getMicDevId(), false );
    m_micVolume = audioManager->getMicVolume();
    m_micMuted = audioManager->getMicMuted();
    // Temporarily disabled audio profiles for 1.8.19 until api is clear.
    // reloadAudioProfiles();
    reloadAudioSettings();

    eventLoopTick();
}

void AudioTabController::initStage2( OverlayController* var_parent )
{
    this->parent = var_parent;
    const auto pushToTalkOverlayKey
        = std::string( application_strings::applicationKey )
          + ".pptnotification";

    const auto overlayError
        = vr::VROverlay()->CreateOverlay( pushToTalkOverlayKey.c_str(),
                                          pushToTalkOverlayKey.c_str(),
                                          &m_pushToTalkValues.overlayHandle );
    if ( overlayError != vr::VROverlayError_None )
    {
        qCritical() << "Could not create ptt notification overlay: "
                    << vr::VROverlay()->GetOverlayErrorNameFromEnum(
                           overlayError );

        emit defaultProfileDisplay();

        return;
    }

    constexpr QSize k_pttIconSize( 64, 64 );
    m_pushToTalkValues.pushToTalkImg = std::make_unique<QImage>(
        utils::renderSvgToImage( ":/qt/qml/AdvancedSettings/img/audio/"
                                 "microphone/mic_on.svg",
                                 k_pttIconSize ) );
    m_pushToTalkValues.pushToMuteImg = std::make_unique<QImage>(
        utils::renderSvgToImage( ":/qt/qml/AdvancedSettings/img/audio/"
                                 "microphone/mic_off.svg",
                                 k_pttIconSize ) );

    updatePttNotificationImage(
        settings::getSetting( settings::BoolSetting::AUDIO_micReversePtt ) );
    vr::VROverlay()->SetOverlayWidthInMeters( m_pushToTalkValues.overlayHandle,
                                              0.02f );
    vr::HmdMatrix34_t notificationTransform
        = { { { 1.0f, 0.0f, 0.0f, 0.12f },
              { 0.0f, 1.0f, 0.0f, 0.08f },
              { 0.0f, 0.0f, 1.0f, -0.3f } } };
    vr::VROverlay()->SetOverlayTransformTrackedDeviceRelative(
        m_pushToTalkValues.overlayHandle,
        vr::k_unTrackedDeviceIndex_Hmd,
        &notificationTransform );

    emit defaultProfileDisplay();
}

void AudioTabController::reloadAudioSettings()
{
    std::lock_guard<std::recursive_mutex> lock( eventLoopMutex );

    setMicProximitySensorCanMute(
        settings::getSetting(
            settings::BoolSetting::AUDIO_micProximitySensorCanMute ),
        false );

    setMicReversePtt(
        settings::getSetting( settings::BoolSetting::AUDIO_micReversePtt ) );
}

float AudioTabController::mirrorVolume() const
{
    return m_mirrorVolume;
}

bool AudioTabController::mirrorMuted() const
{
    return m_mirrorMuted;
}

float AudioTabController::micVolume() const
{
    return m_micVolume;
}

bool AudioTabController::micMuted() const
{
    return m_micMuted;
}

bool AudioTabController::micProximitySensorCanMute() const
{
    return settings::getSetting(
        settings::BoolSetting::AUDIO_micProximitySensorCanMute );
}

bool AudioTabController::micReversePtt() const
{
    return settings::getSetting( settings::BoolSetting::AUDIO_micReversePtt );
}

bool AudioTabController::audioProfileDefault() const
{
    return m_isDefaultAudioProfile;
}

void AudioTabController::eventLoopTick()
{
    if ( updateRate.shouldSubjectNotRun( UpdateSubject::AudioTabController ) )
    {
        return;
    }

    if ( !eventLoopMutex.try_lock() )
    {
        return;
    }

    vr::EVRSettingsError vrSettingsError;
    char mirrorDeviceId[1024];
    vr::VRSettings()->GetString( vr::k_pch_audio_Section,
                                 vr::k_pch_audio_PlaybackMirrorDevice_String,
                                 mirrorDeviceId,
                                 1024,
                                 &vrSettingsError );
    if ( vrSettingsError != vr::VRSettingsError_None )
    {
        qWarning() << "Could not read \""
                   << vr::k_pch_audio_PlaybackMirrorDevice_String
                   << "\" setting: "
                   << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                          vrSettingsError );
    }
    if ( lastMirrorDevId.compare( mirrorDeviceId ) != 0 )
    {
        audioManager->setMirrorDevice( mirrorDeviceId );
        findMirrorDeviceIndex( audioManager->getMirrorDevId() );
        lastMirrorDevId = mirrorDeviceId;
    }
    if ( m_mirrorDeviceIndex >= 0 )
    {
        setMirrorVolume( audioManager->getMirrorVolume() );
        setMirrorMuted( audioManager->getMirrorMuted() );
    }
    if ( m_recordingDeviceIndex >= 0 )
    {
        setMicVolume( audioManager->getMicVolume() );
        setMicMuted( audioManager->getMicMuted() );
    }

    eventLoopMutex.unlock();
}

bool AudioTabController::pttChangeValid()
{
    return audioManager && audioManager->isMicValid();
}

void AudioTabController::onPttStart()
{
    if ( micReversePtt() )
    {
        setMicMuted( true );
    }
    else
    {
        setMicMuted( false );
    }
}

void AudioTabController::onPttEnabled()
{
    if ( micReversePtt() )
    {
        setMicMuted( false );
    }
    else
    {
        setMicMuted( true );
    }
}

void AudioTabController::onPttStop()
{
    if ( micReversePtt() )
    {
        setMicMuted( false );
    }
    else
    {
        setMicMuted( true );
    }
}

void AudioTabController::onPttDisabled()
{
    setMicMuted( false );
}

void AudioTabController::setMirrorVolume( float value, bool notify )
{
    std::lock_guard<std::recursive_mutex> lock( eventLoopMutex );
    if ( value != m_mirrorVolume )
    {
        m_mirrorVolume = value;
        if ( audioManager->isMirrorValid() )
        {
            audioManager->setMirrorVolume( value );
        }
        if ( notify )
        {
            emit mirrorVolumeChanged( value );
        }
    }
}

void AudioTabController::setMirrorMuted( bool value, bool notify )
{
    std::lock_guard<std::recursive_mutex> lock( eventLoopMutex );
    if ( value != m_mirrorMuted )
    {
        m_mirrorMuted = value;
        if ( audioManager->isMirrorValid() )
        {
            audioManager->setMirrorMuted( value );
        }
        if ( notify )
        {
            emit mirrorMutedChanged( value );
        }
    }
}

void AudioTabController::setMicVolume( float value, bool notify )
{
    std::lock_guard<std::recursive_mutex> lock( eventLoopMutex );
    if ( value != m_micVolume )
    {
        m_micVolume = value;
        if ( audioManager->isMicValid() )
        {
            audioManager->setMicVolume( value );
        }
        if ( notify )
        {
            emit micVolumeChanged( value );
        }
    }
}

void AudioTabController::setMicMuted( bool value, bool notify )
{
    std::lock_guard<std::recursive_mutex> lock( eventLoopMutex );

    if ( value != m_micMuted )
    {
        m_micMuted = value;
        if ( audioManager->isMicValid() )
        {
            audioManager->setMicMuted( value );
        }
        if ( notify )
        {
            emit micMutedChanged( value );
        }
    }
}

void AudioTabController::setMicProximitySensorCanMute( bool value, bool notify )
{
    std::lock_guard<std::recursive_mutex> lock( eventLoopMutex );

    settings::setSetting(
        settings::BoolSetting::AUDIO_micProximitySensorCanMute, value );

    if ( notify )
    {
        emit micProximitySensorCanMuteChanged( value );
    }
}

void AudioTabController::setMicReversePtt( bool value, bool notify )
{
    std::lock_guard<std::recursive_mutex> lock( eventLoopMutex );

    settings::setSetting( settings::BoolSetting::AUDIO_micReversePtt, value );

    updatePttNotificationImage( value );

    if ( pttEnabled() )
    {
        if ( m_pttActive )
        {
            setMicMuted( value );
        }
        else
        {
            setMicMuted( !value );
        }
    }
    if ( notify )
    {
        emit micReversePttChanged( value );
    }
}

void AudioTabController::updatePttNotificationImage( bool reversePtt )
{
    if ( m_pushToTalkValues.overlayHandle == vr::k_ulOverlayHandleInvalid )
    {
        return;
    }

    auto* image = reversePtt ? m_pushToTalkValues.pushToMuteImg.get()
                             : m_pushToTalkValues.pushToTalkImg.get();
    if ( image == nullptr || image->isNull() )
    {
        return;
    }

    ovr_overlay_wrapper::setOverlayFromQImage( m_pushToTalkValues.overlayHandle,
                                               *image );
}

void AudioTabController::setAudioProfileDefault( bool value, bool notify )
{
    std::lock_guard<std::recursive_mutex> lock( eventLoopMutex );
    if ( value != m_isDefaultAudioProfile )
    {
        m_isDefaultAudioProfile = value;
        if ( notify )
        {
            emit audioProfileDefaultChanged( value );
        }
    }
}

void AudioTabController::onNewRecordingDevice()
{
    findMicDeviceIndex( audioManager->getMicDevId() );
}

void AudioTabController::onNewPlaybackDevice()
{
    findPlaybackDeviceIndex( audioManager->getPlaybackDevId() );
}

void AudioTabController::onNewMirrorDevice()
{
    auto devid = audioManager->getMirrorDevId();
    if ( devid.empty() )
    {
        m_mirrorDeviceIndex = -1;
        emit mirrorDeviceIndexChanged( m_mirrorDeviceIndex );
    }
    else
    {
        findMirrorDeviceIndex( devid );
    }
}

void AudioTabController::onDeviceStateChanged()
{
    // I'm too lazy to find out which device has changed, so let's invalidate
    // all device lists
    m_playbackDevices = audioManager->getPlaybackDevices();
    m_recordingDevices = audioManager->getRecordingDevices();
    findPlaybackDeviceIndex( audioManager->getPlaybackDevId(), false );
    findMirrorDeviceIndex( audioManager->getMirrorDevId(), false );
    findMicDeviceIndex( audioManager->getMicDevId(), false );
    emit playbackDeviceListChanged();
    emit recordingDeviceListChanged();
}

int AudioTabController::getPlaybackDeviceCount()
{
    return static_cast<int>( m_playbackDevices.size() );
}

bool indexIsValid( const int index,
                   const std::vector<AudioDevice>& devices,
                   const std::string& functionName ) noexcept
{
    if ( index < 0 )
    {
        qCritical() << functionName
                    << " called with index below zero: " << index;
        return false;
    }

    if ( static_cast<size_t>( index ) >= devices.size() )
    {
        qCritical() << functionName
                    << " called with index greater than size of "
                       "devices '"
                    << devices.size() << "', index '" << index << "'.";
        return false;
    }

    return true;
}

QString AudioTabController::getPlaybackDeviceName( int index )
{
    if ( indexIsValid( index, m_playbackDevices, "getPlaybackDeviceName" ) )
    {
        return QString::fromStdString(
            m_playbackDevices.at( static_cast<size_t>( index ) ).name() );
    }
    else
    {
        return "<PBN:ERROR>";
    }
}

std::string AudioTabController::getPlaybackDeviceID( int index )
{
    if ( indexIsValid( index, m_playbackDevices, "getPlaybackDeviceID" ) )
    {
        return m_playbackDevices.at( static_cast<size_t>( index ) ).id();
    }
    else
    {
        return "<PBI:ERROR>";
    }
}

std::string AudioTabController::getMirrorDeviceID( int index )
{
    return getPlaybackDeviceID( index );
}

int AudioTabController::getRecordingDeviceCount()
{
    return static_cast<int>( m_recordingDevices.size() );
}

std::string AudioTabController::getRecordingDeviceID( int index )
{
    if ( indexIsValid( index, m_recordingDevices, "getRecordingDeviceID" ) )
    {
        return m_recordingDevices.at( static_cast<size_t>( index ) ).id();
    }
    else
    {
        return "<RCI:ERROR>";
    }
}

QString AudioTabController::getRecordingDeviceName( int index )
{
    if ( indexIsValid( index, m_recordingDevices, "getRecordingDeviceName" ) )
    {
        return QString::fromStdString(
            m_recordingDevices.at( static_cast<size_t>( index ) ).name() );
    }
    else
    {
        return "<RCN:ERROR>";
    }
}

int AudioTabController::playbackDeviceIndex() const
{
    return m_playbackDeviceIndex;
}

int AudioTabController::mirrorDeviceIndex() const
{
    return m_mirrorDeviceIndex;
}

int AudioTabController::micDeviceIndex() const
{
    return m_recordingDeviceIndex;
}

void AudioTabController::setPlaybackDeviceIndex( int index, bool notify )
{
    if ( index != m_playbackDeviceIndex )
    {
        if ( index >= 0
             && static_cast<size_t>( index ) < m_playbackDevices.size()
             && index != m_mirrorDeviceIndex )
        {
            // Code to only change the Device and not apply changes to SteamVR
            audioManager->setPlaybackDevice(
                m_playbackDevices[static_cast<size_t>( index )].id(), notify );
        }
        else if ( notify )
        {
            emit playbackDeviceIndexChanged( m_playbackDeviceIndex );
        }
    }
}

void AudioTabController::setMirrorDeviceIndex( int index, bool notify )
{
    if ( index != m_mirrorDeviceIndex )
    {
        if ( index == -1 )
        {
            vr::EVRSettingsError vrSettingsError;
            vr::VRSettings()->RemoveKeyInSection(
                vr::k_pch_audio_Section,
                vr::k_pch_audio_PlaybackMirrorDevice_String,
                &vrSettingsError );
            if ( vrSettingsError != vr::VRSettingsError_None )
            {
                qWarning() << "Could not remove \""
                           << vr::k_pch_audio_PlaybackMirrorDevice_String
                           << "\" setting: "
                           << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                                  vrSettingsError );
            }
            else
            {
                setSteamVRMirrorEnabled( false );
                audioManager->setMirrorDevice( "", notify );
            }
        }
        else if ( index >= 0
                  && static_cast<size_t>( index ) < m_playbackDevices.size()
                  && index != m_playbackDeviceIndex
                  && index != m_mirrorDeviceIndex )
        {
            vr::EVRSettingsError vrSettingsError;
            vr::VRSettings()->SetString(
                vr::k_pch_audio_Section,
                vr::k_pch_audio_PlaybackMirrorDevice_String,
                m_playbackDevices[static_cast<size_t>( index )].id().c_str(),
                &vrSettingsError );
            if ( vrSettingsError != vr::VRSettingsError_None )
            {
                qWarning() << "Could not write \""
                           << vr::k_pch_audio_PlaybackMirrorDevice_String
                           << "\" setting: "
                           << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                                  vrSettingsError );
            }
            else
            {
                setSteamVRMirrorEnabled( true );
                audioManager->setMirrorDevice(
                    m_playbackDevices[static_cast<size_t>( index )].id(),
                    notify );
            }
        }
        else if ( notify )
        {
            emit mirrorDeviceIndexChanged( m_mirrorDeviceIndex );
        }
    }
}

void AudioTabController::setMicDeviceIndex( int index, bool notify )
{
    std::lock_guard<std::recursive_mutex> lock( eventLoopMutex );
    if ( index != m_recordingDeviceIndex )
    {
        if ( index >= 0
             && static_cast<size_t>( index ) < m_recordingDevices.size() )
        {
            // un-mute mic before switching to ensure on exit all recording
            // devices will be un-muted
            bool tempProx = false;
            if ( micProximitySensorCanMute() )
            {
                setMicProximitySensorCanMute( false );
                tempProx = true;
            }
            setMicMuted( false, true );
            // code to just change Mic
            audioManager->setMicDevice(
                m_recordingDevices[static_cast<size_t>( index )].id(), notify );
            m_recordingDeviceIndex = index;
            if ( tempProx )
            {
                setMicProximitySensorCanMute( true );
            }
        }
        if ( notify )
        {
            emit micDeviceIndexChanged( m_recordingDeviceIndex );
        }
    }
}

void AudioTabController::findPlaybackDeviceIndex( std::string id, bool notify )
{
    int i = 0;
    bool deviceFound = false;
    for ( auto d : m_playbackDevices )
    {
        if ( d.id().compare( id ) == 0 )
        {
            deviceFound = true;
            break;
        }
        else
        {
            ++i;
        }
    }
    if ( deviceFound )
    {
        m_playbackDeviceIndex = i;
        if ( notify )
        {
            emit playbackDeviceIndexChanged( i );
        }
    }
}

void AudioTabController::findMirrorDeviceIndex( std::string id, bool notify )
{
    int i = 0;
    bool deviceFound = false;
    for ( auto d : m_playbackDevices )
    {
        if ( d.id().compare( id ) == 0 )
        {
            deviceFound = true;
            break;
        }
        else
        {
            ++i;
        }
    }
    if ( deviceFound && m_mirrorDeviceIndex != i )
    {
        m_mirrorDeviceIndex = i;
        if ( notify )
        {
            emit mirrorDeviceIndexChanged( i );
        }
    }
}

void AudioTabController::findMicDeviceIndex( std::string id, bool notify )
{
    int i = 0;
    bool deviceFound = false;
    for ( auto d : m_recordingDevices )
    {
        if ( d.id().compare( id ) == 0 )
        {
            deviceFound = true;
            break;
        }
        else
        {
            ++i;
        }
    }
    if ( deviceFound )
    {
        m_recordingDeviceIndex = i;
        if ( notify )
        {
            emit micDeviceIndexChanged( i );
        }
    }
}

void AudioTabController::reloadAudioProfiles()
{
    settings::loadAllObjects( audioProfiles );
}

void AudioTabController::saveAudioProfiles()
{
    settings::saveAllObjects( audioProfiles );
}

/*
Name: addAudioProfile

Inputs: args: Qstring name - the name of the audio profile
other: none


Output: return: none
other: audioProfile to audioProfiles array

Description: Creates an audioProfile, and adds it to the working copy of
audioProfiles[]

*/

void AudioTabController::addAudioProfile( QString name )
{
    AudioProfile* profile = nullptr;
    for ( auto& p : audioProfiles )
    {
        if ( p.profileName.compare( name.toStdString() ) == 0 )
        {
            profile = &p;
            break;
        }
    }
    if ( !profile )
    {
        auto i = audioProfiles.size();
        audioProfiles.emplace_back();
        profile = &audioProfiles[i];
    }
    profile->profileName = name.toStdString();
    profile->playbackName
        = getPlaybackDeviceName( m_playbackDeviceIndex ).toStdString();
    profile->mirrorName
        = getPlaybackDeviceName( m_mirrorDeviceIndex ).toStdString();
    profile->micName
        = getRecordingDeviceName( m_recordingDeviceIndex ).toStdString();
    profile->micMute = m_micMuted;
    profile->mirrorMute = m_mirrorMuted;
    profile->mirrorVol = m_mirrorVolume;
    profile->micVol = m_micVolume;
    profile->defaultProfile = m_isDefaultAudioProfile;

    profile->playbackID = getPlaybackDeviceID( m_playbackDeviceIndex );
    profile->mirrorID = getMirrorDeviceID( m_mirrorDeviceIndex );
    profile->recordingID = getRecordingDeviceID( m_recordingDeviceIndex );

    if ( m_isDefaultAudioProfile )
    {
        setDefaultMic( m_recordingDeviceIndex );
        setDefaultPlayback( m_playbackDeviceIndex );

        removeOtherDefaultProfiles( name );

        setAudioProfileDefault( false );
    }
    saveAudioProfiles();
    emit audioProfilesUpdated();
    emit audioProfileAdded();
}

/*
Name: applyAudioProfile

Inputs: args: index - index of audioProfile in audioProfiles[]
other: audioProfile based on index


Output: return: none
other: none

Description: Applies the required logic to activate the audio profile.

*/

void AudioTabController::applyAudioProfile( unsigned index )
{
    std::lock_guard<std::recursive_mutex> lock( eventLoopMutex );
    if ( index < audioProfiles.size() )
    {
        auto& profile = audioProfiles[index];
        int mInd = getMirrorIndex( profile.mirrorID );
        int pInd = getPlaybackIndex( profile.playbackID );

        // Needed to keep remembering when swtiching from mirror/main etc.
        // TODO OPTI can possibly clean up logic to reduce overhead in future.
        setMicMuted( false, false );
        setMirrorMuted( false, false );

        if ( ( m_playbackDeviceIndex == mInd )
             && ( m_mirrorDeviceIndex == pInd ) )
        {
            setMirrorDeviceIndex( -1, true );
        }
        if ( m_playbackDeviceIndex == mInd )
        {
            setPlaybackDeviceIndex( pInd, true );
            setMirrorDeviceIndex( mInd, true );
        }
        else
        {
            setMirrorDeviceIndex( mInd, true );
            setPlaybackDeviceIndex( pInd, true );
        }

        setMicDeviceIndex( getRecordingIndex( profile.recordingID ), true );
        setMicMuted( profile.micMute, true );
        setMirrorMuted( profile.mirrorMute, true );
        setMicVolume( profile.micVol, true );
        setMirrorVolume( profile.mirrorVol, true );
    }
}

/*
Name: deleteAudioProfile

Inputs: args: index - index of audioProfile in audioProfiles[]
other: audioProfile based on index


Output: return: none
other: none

Description: Removes selected Audio Profile

*/
void AudioTabController::deleteAudioProfile( unsigned index )
{
    if ( index < audioProfiles.size() )
    {
        auto pos = audioProfiles.begin() + index;
        // Remove PlayBack and Mic from Steam API Mirror Is handled @ shutdown
        // This is necessary because Mirror Device does not appear to be handled
        // via native windows api.
        if ( audioProfiles.at( index ).defaultProfile )
        {
            vr::EVRSettingsError vrSettingsError;
            vr::VRSettings()->RemoveKeyInSection(
                vr::k_pch_audio_Section,
                vr::k_pch_audio_PlaybackDeviceOverrideName_String,
                &vrSettingsError );
            if ( vrSettingsError != vr::VRSettingsError_None )
            {
                qWarning() << "Could not remove \""
                           << vr::k_pch_audio_PlaybackDeviceOverrideName_String
                           << "\" setting: "
                           << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                                  vrSettingsError );
            }
            removeHmdAudioKey(
                vr::k_pch_audio_PlaybackDeviceOverrideName_String );

            vr::VRSettings()->RemoveKeyInSection(
                vr::k_pch_audio_Section,
                vr::k_pch_audio_RecordingDeviceOverrideName_String,
                &vrSettingsError );
            if ( vrSettingsError != vr::VRSettingsError_None )
            {
                qWarning() << "Could not remove \""
                           << vr::k_pch_audio_RecordingDeviceOverrideName_String
                           << "\" setting: "
                           << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                                  vrSettingsError );
            }
            removeHmdAudioKey(
                vr::k_pch_audio_RecordingDeviceOverrideName_String );
        }
        audioProfiles.erase( pos );
        saveAudioProfiles();
        emit audioProfilesUpdated();
    }
}

// 1.8.19 changes
//********************

bool AudioTabController::playbackOverride() const
{
    return m_isPlaybackOverride;
}

bool AudioTabController::recordingOverride() const
{
    return m_isRecordingOverride;
}
void AudioTabController::setPlaybackOverride( bool value, bool notify )
{
    if ( value != m_isPlaybackOverride )
    {
        m_isPlaybackOverride = value;
        vr::EVRSettingsError vrSettingsError;
        vr::VRSettings()->SetBool(
            vr::k_pch_audio_Section,
            vr::k_pch_audio_EnablePlaybackDeviceOverride_Bool,
            m_isPlaybackOverride,
            &vrSettingsError );
        if ( vrSettingsError != vr::VRSettingsError_None )
        {
            qCritical() << "Could not set playback override setting: "
                        << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                               vrSettingsError );
        }
        setHmdAudioBool( vr::k_pch_audio_EnablePlaybackDeviceOverride_Bool,
                         m_isPlaybackOverride );
        if ( notify )
        {
            emit playbackOverrideChanged();
        }
    }
}
void AudioTabController::setRecordingOverride( bool value, bool notify )
{
    if ( value != m_isRecordingOverride )
    {
        m_isRecordingOverride = value;
        vr::EVRSettingsError vrSettingsError;
        vr::VRSettings()->SetBool(
            vr::k_pch_audio_Section,
            vr::k_pch_audio_EnableRecordingDeviceOverride_Bool,
            m_isRecordingOverride,
            &vrSettingsError );
        if ( vrSettingsError != vr::VRSettingsError_None )
        {
            qCritical() << "Could not set recording override setting: "
                        << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                               vrSettingsError );
        }
        setHmdAudioBool( vr::k_pch_audio_EnableRecordingDeviceOverride_Bool,
                         m_isRecordingOverride );
        if ( notify )
        {
            emit recordingOverrideChanged();
        }
    }
}

/*
 Name: setPlaybackOverrideDevice/setRecordingOverrideDevice

 input int index = index of m_playbackDevices/m_recordingDevices to set,
 -1 to disable the SteamVR override and let SteamVR pick the device

 description: Switches to the device and makes it the SteamVR override device
*/
void AudioTabController::setPlaybackOverrideDevice( int index )
{
    if ( index < 0 )
    {
        setPlaybackOverride( false );
    }
    else if ( static_cast<size_t>( index ) < m_playbackDevices.size()
              && index != m_mirrorDeviceIndex )
    {
        setDefaultPlayback( index );
    }
    else
    {
        // Rejected, reset the shown device.
        emit playbackDeviceIndexChanged( m_playbackDeviceIndex );
    }
}

void AudioTabController::setRecordingOverrideDevice( int index )
{
    if ( index < 0 )
    {
        setRecordingOverride( false );
    }
    else if ( static_cast<size_t>( index ) < m_recordingDevices.size() )
    {
        setDefaultMic( index );
    }
    else
    {
        // Rejected, reset the shown device.
        emit micDeviceIndexChanged( m_recordingDeviceIndex );
    }
}

void AudioTabController::initOverride()
{
    // The current headset's own setting wins, the global one is the fallback.
    bool hmdValue = false;
    vr::EVRSettingsError vrSettingsError;
    if ( getHmdAudioBool( vr::k_pch_audio_EnableRecordingDeviceOverride_Bool,
                          hmdValue ) )
    {
        setRecordingOverride( hmdValue );
    }
    else
    {
        const auto temp = vr::VRSettings()->GetBool(
            vr::k_pch_audio_Section,
            vr::k_pch_audio_EnableRecordingDeviceOverride_Bool,
            &vrSettingsError );
        if ( vrSettingsError != vr::VRSettingsError_None )
        {
            qCritical() << "Could not get recording override setting: "
                        << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                               vrSettingsError );
            qInfo() << "Setting recording override to false";
            setRecordingOverride( false );
        }
        else
        {
            setRecordingOverride( temp );
        }
    }

    if ( getHmdAudioBool( vr::k_pch_audio_EnablePlaybackDeviceOverride_Bool,
                          hmdValue ) )
    {
        setPlaybackOverride( hmdValue );
    }
    else
    {
        const auto temp = vr::VRSettings()->GetBool(
            vr::k_pch_audio_Section,
            vr::k_pch_audio_EnablePlaybackDeviceOverride_Bool,
            &vrSettingsError );
        if ( vrSettingsError != vr::VRSettingsError_None )
        {
            qCritical() << "Could not get playback override setting: "
                        << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                               vrSettingsError );
            qInfo() << "Setting playback override to false";
            setPlaybackOverride( false );
        }
        else
        {
            setPlaybackOverride( temp );
        }
    }
}
//********************

unsigned AudioTabController::getAudioProfileCount()
{
    return static_cast<unsigned int>( audioProfiles.size() );
}

QString AudioTabController::getAudioProfileName( unsigned index )
{
    if ( index < audioProfiles.size() )
    {
        return QString::fromStdString( audioProfiles[index].profileName );
    }
    return "";
}

/*
Name: getPlaybackIndex,  getRecordingIndex, and getMirrorIndex
input: string, of microphone/playback device ID
output: integer for use In: setMicDeviceIndex(int,bool),
setMirrorDeviceIndex(int,bool) setPlayBackDeviceIndex(int,bool)
description: Gets proper index value for selecting specific devices.
*/
int AudioTabController::getPlaybackIndex( std::string str )
{
    // Unsigned to avoid two casts. it won't be negative because we only
    // increment it.
    for ( unsigned int i = 0; i < m_playbackDevices.size(); i++ )
    {
        if ( str.compare( m_playbackDevices[i].id() ) == 0 )
        {
            return static_cast<int>( i );
        }
    }
    return m_playbackDeviceIndex;
}

int AudioTabController::getRecordingIndex( std::string str )
{
    // Unsigned to avoid two casts. it won't be negative because we only
    // increment it.
    for ( unsigned int i = 0; i < m_recordingDevices.size(); i++ )
    {
        if ( str.compare( m_recordingDevices[i].id() ) == 0 )
        {
            return static_cast<int>( i );
        }
    }
    return m_recordingDeviceIndex;
}

int AudioTabController::getMirrorIndex( std::string str )
{
    // Unsigned to avoid two casts. it won't be negative because we only
    // increment it.
    for ( unsigned int i = 0; i < m_playbackDevices.size(); i++ )
    {
        if ( str.compare( m_playbackDevices[i].id() ) == 0 )
        {
            return static_cast<int>( i );
        }
    }
    return -1;
}

/*
 Name: setDefaultPlayback/Mirror/Mic

 input int index = index of m_playbackDevices to set

 description: sets the SteamVR "on launch" audio options

 NOTE: We Assume Index passed is good, and valid
*/

void AudioTabController::setDefaultPlayback( int index, bool notify )
{
    if ( !indexIsValid( index, m_playbackDevices, "setDefaultPlayback" ) )
    {
        return;
    }
    const auto& device = m_playbackDevices[static_cast<size_t>( index )];
    vr::EVRSettingsError vrSettingsError;
    vr::VRSettings()->SetString( vr::k_pch_audio_Section,
                                 vr::k_pch_audio_PlaybackDeviceOverride_String,
                                 device.id().c_str(),
                                 &vrSettingsError );
    if ( vrSettingsError != vr::VRSettingsError_None )
    {
        qWarning() << "Could not write \""
                   << vr::k_pch_audio_PlaybackDeviceOverride_String
                   << "\" setting: "
                   << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                          vrSettingsError );
    }
    else
    {
        vr::VRSettings()->SetString(
            vr::k_pch_audio_Section,
            vr::k_pch_audio_PlaybackDeviceOverrideName_String,
            device.name().c_str(),
            &vrSettingsError );
        setHmdAudioString( vr::k_pch_audio_PlaybackDeviceOverride_String,
                           device.id().c_str() );
        setHmdAudioString( vr::k_pch_audio_PlaybackDeviceOverrideName_String,
                           device.name().c_str() );
        // SteamVR ignores the override device unless the override is enabled
        setPlaybackOverride( true );
        audioManager->setPlaybackDevice( device.id(), notify );
    }
}

void AudioTabController::setDefaultMic( int index, bool notify )
{
    if ( !indexIsValid( index, m_recordingDevices, "setDefaultMic" ) )
    {
        return;
    }
    const auto& device = m_recordingDevices[static_cast<size_t>( index )];
    vr::EVRSettingsError vrSettingsError;
    vr::VRSettings()->SetString( vr::k_pch_audio_Section,
                                 vr::k_pch_audio_RecordingDeviceOverride_String,
                                 device.id().c_str(),
                                 &vrSettingsError );
    if ( vrSettingsError != vr::VRSettingsError_None )
    {
        qWarning() << "Could not write \""
                   << vr::k_pch_audio_RecordingDeviceOverride_String
                   << "\" setting: "
                   << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                          vrSettingsError );
    }
    else
    {
        vr::VRSettings()->SetString(
            vr::k_pch_audio_Section,
            vr::k_pch_audio_RecordingDeviceOverrideName_String,
            device.name().c_str(),
            &vrSettingsError );
        setHmdAudioString( vr::k_pch_audio_RecordingDeviceOverride_String,
                           device.id().c_str() );
        setHmdAudioString( vr::k_pch_audio_RecordingDeviceOverrideName_String,
                           device.name().c_str() );
        // SteamVR ignores the override device unless the override is enabled
        setRecordingOverride( true );
        // Goes through setMicDeviceIndex so the old mic is un-muted first.
        setMicDeviceIndex( index, notify );
    }
}

void AudioTabController::setDefaultMirror( int index, bool notify )
{
    if ( index == -1 )
    {
        vr::EVRSettingsError vrSettingsError;
        vr::VRSettings()->RemoveKeyInSection(
            vr::k_pch_audio_Section,
            vr::k_pch_audio_PlaybackMirrorDevice_String,
            &vrSettingsError );
        if ( vrSettingsError != vr::VRSettingsError_None )
        {
            qWarning() << "Could not remove \""
                       << vr::k_pch_audio_PlaybackMirrorDevice_String
                       << "\" setting: "
                       << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                              vrSettingsError );
        }
        else
        {
            setSteamVRMirrorEnabled( false );
            audioManager->setMirrorDevice( "", notify );
        }
    }
    else
    {
        vr::EVRSettingsError vrSettingsError;
        vr::VRSettings()->SetString(
            vr::k_pch_audio_Section,
            vr::k_pch_audio_PlaybackMirrorDevice_String,
            m_playbackDevices[static_cast<size_t>( index )].id().c_str(),
            &vrSettingsError );
        if ( vrSettingsError != vr::VRSettingsError_None )
        {
            qWarning() << "Could not write \""
                       << vr::k_pch_audio_PlaybackMirrorDevice_String
                       << "\" setting: "
                       << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                              vrSettingsError );
        }
        else
        {
            setSteamVRMirrorEnabled( true );
            audioManager->setMirrorDevice(
                m_playbackDevices[static_cast<size_t>( index )].id(), notify );
        }
    }
}

// SteamVR only mirrors when enablePlaybackMirror is set; the device id alone
// is not enough.
void AudioTabController::setSteamVRMirrorEnabled( bool enabled )
{
    vr::EVRSettingsError vrSettingsError;
    vr::VRSettings()->SetBool( vr::k_pch_audio_Section,
                               vr::k_pch_audio_EnablePlaybackMirror_Bool,
                               enabled,
                               &vrSettingsError );
    if ( vrSettingsError != vr::VRSettingsError_None )
    {
        qWarning() << "Could not write \""
                   << vr::k_pch_audio_EnablePlaybackMirror_Bool
                   << "\" setting: "
                   << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                          vrSettingsError );
    }
    if ( !enabled )
    {
        return;
    }
    vr::VRSettings()->SetBool(
        vr::k_pch_audio_Section,
        vr::k_pch_audio_EnablePlaybackMirrorIndependentVolume_Bool,
        true,
        &vrSettingsError );
    if ( vrSettingsError != vr::VRSettingsError_None )
    {
        qWarning() << "Could not write \""
                   << vr::k_pch_audio_EnablePlaybackMirrorIndependentVolume_Bool
                   << "\" setting: "
                   << vr::VRSettings()->GetSettingsErrorNameFromEnum(
                          vrSettingsError );
    }
}

/*
Name: removeOtherDefaultProfiles

input: QString name - name of new default profile
output: none

description: checks all profiles and removes any OTHERS that are set as default.
*/
void AudioTabController::removeOtherDefaultProfiles( QString name )
{
    AudioProfile* profile = nullptr;
    for ( auto& p : audioProfiles )
    {
        if ( p.profileName.compare( name.toStdString() ) != 0 )
        {
            profile = &p;
            profile->defaultProfile = false;
        }
    }
}

/*
Name: applyDefaultProfile

input: none
output: none

description: checks all profiles and applies the one (if any) with the default
flag);
*/

void AudioTabController::applyDefaultProfile()
{
    for ( unsigned i = 0; i < audioProfiles.size(); i++ )
    {
        auto& profile = audioProfiles[i];
        if ( profile.defaultProfile )
        {
            applyAudioProfile( i );
            m_defaultProfileIndex = static_cast<int>( i );
            break;
        }
    }
}

int AudioTabController::getDefaultAudioProfileIndex()
{
    return m_defaultProfileIndex;
}

/* ---------------------------*/
/*----------------------------*/

void AudioTabController::shutdown()
{
    setMicMuted( false, true );
    std::string mID;
    bool hasDefaultProfile = false;

    // Un-mutes mic to prevent confusion on exit.

    setMicMuted( false );

    // handles Setting Mirror back to User based settings
    // since we have to change the Mirror Device via valve api.
    // possibly could change windows tab controller to allow us to do
    // natively.
    for ( unsigned i = 0; i < audioProfiles.size(); i++ )
    {
        auto& profile = audioProfiles[i];
        if ( profile.defaultProfile )
        {
            mID = profile.mirrorID;
            hasDefaultProfile = true;
            break;
        }
    }
    if ( hasDefaultProfile )
    {
        setMirrorDeviceIndex( getMirrorIndex( mID ) );
    }
    else
    {
        setMirrorDeviceIndex( -1 );
    }
    qInfo() << "Audio Tab Controller Has Shut Down";
}

bool AudioTabController::pttEnabled() const
{
    return settings::getSetting( settings::BoolSetting::AUDIO_pttEnabled );
}

bool AudioTabController::pttActive() const
{
    return m_pttActive;
}

bool AudioTabController::pttShowNotification() const
{
    return settings::getSetting(
        settings::BoolSetting::AUDIO_pttShowNotification );
}

void AudioTabController::startPtt()
{
    m_pttActive = true;
    onPttStart();
    if ( pttShowNotification()
         && getNotificationOverlayHandle() != vr::k_ulOverlayHandleInvalid )
    {
        vr::VROverlay()->ShowOverlay( getNotificationOverlayHandle() );
    }
    emit pttActiveChanged( m_pttActive );
}

void AudioTabController::stopPtt()
{
    m_pttActive = false;
    onPttStop();
    if ( pttShowNotification()
         && getNotificationOverlayHandle() != vr::k_ulOverlayHandleInvalid )
    {
        vr::VROverlay()->HideOverlay( getNotificationOverlayHandle() );
    }
    emit pttActiveChanged( m_pttActive );
}

void AudioTabController::setPttEnabled( bool value, bool notify )
{
    std::lock_guard<std::recursive_mutex> lock( eventLoopMutex );

    settings::setSetting( settings::BoolSetting::AUDIO_pttEnabled, value );

    if ( value )
    {
        onPttEnabled();
    }
    else
    {
        onPttDisabled();
    }

    if ( notify )
    {
        emit pttEnabledChanged( value );
    }
}

void AudioTabController::setPttShowNotification( bool value, bool notify )
{
    std::lock_guard<std::recursive_mutex> lock( eventLoopMutex );

    settings::setSetting( settings::BoolSetting::AUDIO_pttShowNotification,
                          value );

    if ( notify )
    {
        emit pttShowNotificationChanged( value );
    }
}

} // namespace advsettings
