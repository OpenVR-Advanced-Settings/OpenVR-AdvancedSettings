#include "AudioManagerWindows.h"
#include <exception>
#include <QtLogging>
#include <QtDebug>
#include <QMetaObject>
#include "../AudioTabController.h"

#include <QString>

// application namespace
namespace advsettings
{
namespace
{
    // Qt's conversions replace invalid UTF-16/UTF-8 (e.g. a lone surrogate in a
    // device name) instead of throwing like std::wstring_convert did. An
    // exception escaping a COM notification callback terminates the process.
    std::string wideToUtf8( const wchar_t* str )
    {
        if ( !str )
        {
            return "";
        }
        return QString::fromWCharArray( str ).toStdString();
    }

    std::wstring utf8ToWide( const std::string& str )
    {
        return QString::fromStdString( str ).toStdWString();
    }
} // namespace

AudioManagerWindows::~AudioManagerWindows()
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    audioDeviceEnumerator->UnregisterEndpointNotificationCallback(
        static_cast<IMMNotificationClient*>( this ) );
    if ( mirrorAudioEndpointVolume )
    {
        mirrorAudioEndpointVolume->Release();
    }
    if ( micAudioEndpointVolume )
    {
        micAudioEndpointVolume->Release();
    }
    if ( mirrorAudioDevice )
    {
        mirrorAudioDevice->Release();
    }
    if ( micAudioDevice )
    {
        micAudioDevice->Release();
    }
    if ( playbackAudioDevice )
    {
        playbackAudioDevice->Release();
    }
    if ( policyConfig )
    {
        policyConfig->Release();
    }
    audioDeviceEnumerator->Release();
}

void AudioManagerWindows::init( AudioTabController* var_controller )
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    audioDeviceEnumerator = getAudioDeviceEnumerator();
    if ( !audioDeviceEnumerator )
    {
        throw std::exception( "Could not create audio device enumerator" );
    }
    playbackAudioDevice = getDefaultPlaybackDevice( audioDeviceEnumerator );
    if ( !playbackAudioDevice )
    {
        qWarning() << "Could not find a default recording device.";
    }
    micAudioDevice = getDefaultRecordingDevice( audioDeviceEnumerator );
    if ( micAudioDevice )
    {
        micAudioEndpointVolume = getAudioEndpointVolume( micAudioDevice );
    }
    else
    {
        qWarning() << "Could not find a default recording device.";
    }
    this->controller = var_controller;
    audioDeviceEnumerator->RegisterEndpointNotificationCallback(
        static_cast<IMMNotificationClient*>( this ) );
    policyConfig = getPolicyConfig();
    if ( !policyConfig )
    {
        qCritical() << "Could not find PolicyConfig interface";
    }
}

void AudioManagerWindows::setPlaybackDevice( const std::string& id,
                                             bool notify )
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    if ( !id.empty() )
    {
        auto dev = getDevice( audioDeviceEnumerator, id );
        if ( !dev )
        {
            qWarning() << "Could not find playback device \"" << id << "\".";
        }
        else
        {
            if ( playbackAudioDevice )
            {
                playbackAudioDevice->Release();
            }
            playbackAudioDevice = dev;
            if ( policyConfig )
            {
                LPWSTR devId = nullptr;
                if ( dev->GetId( &devId ) >= 0 )
                {
                    policyConfig->SetDefaultEndpoint( devId, eConsole );
                    CoTaskMemFree( devId );
                }
            }
        }
    }
    if ( notify )
    {
        controller->onNewPlaybackDevice();
    }
}

std::string AudioManagerWindows::getPlaybackDevName()
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    if ( playbackAudioDevice )
    {
        return getDeviceName( playbackAudioDevice );
    }
    return "";
}

std::string AudioManagerWindows::getPlaybackDevId()
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    if ( playbackAudioDevice )
    {
        return getDeviceId( playbackAudioDevice );
    }
    return "";
}

void AudioManagerWindows::setMirrorDevice( const std::string& id, bool notify )
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    if ( id.empty() )
    {
        deleteMirrorDevice();
        if ( notify )
        {
            controller->onNewMirrorDevice();
        }
    }
    else
    {
        auto dev = getDevice( audioDeviceEnumerator, id );
        if ( dev )
        {
            deleteMirrorDevice();
            mirrorAudioDevice = dev;
            mirrorAudioEndpointVolume
                = getAudioEndpointVolume( mirrorAudioDevice );
        }
        else
        {
            qWarning() << "Could not find mirror device \"" << id << "\".";
        }
    }
    if ( notify )
    {
        controller->onNewMirrorDevice();
    }
}

void AudioManagerWindows::deleteMirrorDevice()
{
    if ( mirrorAudioEndpointVolume )
    {
        mirrorAudioEndpointVolume->Release();
        mirrorAudioEndpointVolume = nullptr;
    }
    if ( mirrorAudioDevice )
    {
        mirrorAudioDevice->Release();
        mirrorAudioDevice = nullptr;
    }
}

bool AudioManagerWindows::isMirrorValid()
{
    return mirrorAudioEndpointVolume != nullptr;
}

std::string AudioManagerWindows::getMirrorDevName()
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    if ( mirrorAudioDevice )
    {
        return getDeviceName( mirrorAudioDevice );
    }
    return "";
}

std::string AudioManagerWindows::getMirrorDevId()
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    if ( mirrorAudioDevice )
    {
        return getDeviceId( mirrorAudioDevice );
    }
    return "";
}

float AudioManagerWindows::getMirrorVolume()
{
    float value;
    if ( mirrorAudioEndpointVolume
         && mirrorAudioEndpointVolume->GetMasterVolumeLevelScalar( &value )
                >= 0 )
    {
        return value;
    }
    else
    {
        return 0.0;
    }
}

bool AudioManagerWindows::setMirrorVolume( float value )
{
    if ( mirrorAudioEndpointVolume )
    {
        if ( mirrorAudioEndpointVolume->SetMasterVolumeLevelScalar( value,
                                                                    nullptr )
             >= 0 )
        {
            return true;
        }
    }
    return false;
}

bool AudioManagerWindows::getMirrorMuted()
{
    BOOL value;
    if ( mirrorAudioEndpointVolume
         && mirrorAudioEndpointVolume->GetMute( &value ) >= 0 )
    {
        return value;
    }
    else
    {
        return false;
    }
}

bool AudioManagerWindows::setMirrorMuted( bool value )
{
    if ( mirrorAudioEndpointVolume )
    {
        if ( mirrorAudioEndpointVolume->SetMute( value, nullptr ) >= 0 )
        {
            return true;
        }
    }
    return false;
}

bool AudioManagerWindows::isMicValid()
{
    return micAudioEndpointVolume != nullptr;
}

void AudioManagerWindows::setMicDevice( const std::string& id, bool notify )
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    if ( !id.empty() )
    {
        auto dev = getDevice( audioDeviceEnumerator, id );
        if ( !dev )
        {
            qWarning() << "Could not find recording device \"" << id << "\".";
        }
        else
        {
            if ( micAudioEndpointVolume )
            {
                micAudioEndpointVolume->Release();
            }
            if ( micAudioDevice )
            {
                micAudioDevice->Release();
            }
            micAudioDevice = dev;
            micAudioEndpointVolume = getAudioEndpointVolume( micAudioDevice );
            if ( policyConfig )
            {
                LPWSTR devId = nullptr;
                if ( dev->GetId( &devId ) >= 0 )
                {
                    policyConfig->SetDefaultEndpoint( devId, eConsole );
                    CoTaskMemFree( devId );
                }
            }
        }
    }
    if ( notify )
    {
        controller->onNewRecordingDevice();
    }
}

std::string AudioManagerWindows::getMicDevName()
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    if ( micAudioDevice )
    {
        return getDeviceName( micAudioDevice );
    }
    return "";
}

std::string AudioManagerWindows::getMicDevId()
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    if ( micAudioDevice )
    {
        return getDeviceId( micAudioDevice );
    }
    return "";
}

float AudioManagerWindows::getMicVolume()
{
    float value;
    if ( micAudioEndpointVolume
         && micAudioEndpointVolume->GetMasterVolumeLevelScalar( &value ) >= 0 )
    {
        return value;
    }
    else
    {
        return 0.0;
    }
}

bool AudioManagerWindows::setMicVolume( float value )
{
    if ( micAudioEndpointVolume )
    {
        if ( micAudioEndpointVolume->SetMasterVolumeLevelScalar( value,
                                                                 nullptr )
             >= 0 )
        {
            return true;
        }
    }
    return false;
}

bool AudioManagerWindows::getMicMuted()
{
    BOOL value;
    if ( micAudioEndpointVolume
         && micAudioEndpointVolume->GetMute( &value ) >= 0 )
    {
        return value;
    }
    else
    {
        return false;
    }
}

bool AudioManagerWindows::setMicMuted( bool value )
{
    if ( micAudioEndpointVolume )
    {
        if ( micAudioEndpointVolume->SetMute( value, nullptr ) >= 0 )
        {
            return true;
        }
    }
    return false;
}

std::vector<AudioDevice> AudioManagerWindows::getRecordingDevices()
{
    return getDevices( audioDeviceEnumerator, eCapture );
}

std::vector<AudioDevice> AudioManagerWindows::getPlaybackDevices()
{
    return getDevices( audioDeviceEnumerator, eRender );
}

IMMDeviceEnumerator* AudioManagerWindows::getAudioDeviceEnumerator()
{
    IMMDeviceEnumerator* pEnumerator;
    if ( CoCreateInstance( __uuidof( MMDeviceEnumerator ),
                           nullptr,
                           CLSCTX_ALL,
                           __uuidof( IMMDeviceEnumerator ),
                           reinterpret_cast<void**>( &pEnumerator ) )
         < 0 )
    {
        return nullptr;
    }
    return pEnumerator;
}

IPolicyConfig* AudioManagerWindows::getPolicyConfig()
{
    IPolicyConfig* var_policyConfig = nullptr;
    // for Win 10
    auto hr
        = CoCreateInstance( __uuidof( CPolicyConfigClient ),
                            nullptr,
                            CLSCTX_INPROC,
                            IID_IPolicyConfig2,
                            reinterpret_cast<LPVOID*>( &var_policyConfig ) );
    if ( hr != S_OK )
    {
        hr = CoCreateInstance( __uuidof( CPolicyConfigClient ),
                               nullptr,
                               CLSCTX_INPROC,
                               IID_IPolicyConfig1,
                               reinterpret_cast<LPVOID*>( &var_policyConfig ) );
    }
    // for Win Vista, 7, 8, 8.1
    if ( hr != S_OK )
    {
        hr = CoCreateInstance( __uuidof( CPolicyConfigClient ),
                               nullptr,
                               CLSCTX_INPROC,
                               IID_IPolicyConfig0,
                               reinterpret_cast<LPVOID*>( &var_policyConfig ) );
    }
    if ( hr != S_OK )
    {
        return nullptr;
    }
    else
    {
        return var_policyConfig;
    }
}

IMMDevice* AudioManagerWindows::getDefaultRecordingDevice(
    IMMDeviceEnumerator* deviceEnumerator )
{
    IMMDevice* pDevice;
    if ( deviceEnumerator->GetDefaultAudioEndpoint(
             eCapture, eConsole, &pDevice )
         < 0 )
    {
        return nullptr;
    }
    return pDevice;
}

IMMDevice* AudioManagerWindows::getDefaultPlaybackDevice(
    IMMDeviceEnumerator* deviceEnumerator )
{
    IMMDevice* pDevice;
    if ( deviceEnumerator->GetDefaultAudioEndpoint(
             eRender, eConsole, &pDevice )
         < 0 )
    {
        return nullptr;
    }
    return pDevice;
}

IMMDevice*
    AudioManagerWindows::getDevice( IMMDeviceEnumerator* deviceEnumerator,
                                    const std::string& id )
{
    const std::wstring wid = utf8ToWide( id );
    return getDevice( deviceEnumerator, wid.c_str() );
}

IMMDevice*
    AudioManagerWindows::getDevice( IMMDeviceEnumerator* deviceEnumerator,
                                    LPCWSTR id )
{
    IMMDevice* pDevice;
    if ( !id || deviceEnumerator->GetDevice( id, &pDevice ) < 0 )
    {
        return nullptr;
    }
    return pDevice;
}

IAudioEndpointVolume*
    AudioManagerWindows::getAudioEndpointVolume( IMMDevice* device )
{
    IAudioEndpointVolume* pEndpointVolume;
    if ( device->Activate( __uuidof( IAudioEndpointVolume ),
                           CLSCTX_INPROC_SERVER,
                           nullptr,
                           reinterpret_cast<void**>( &pEndpointVolume ) )
         < 0 )
    {
        return nullptr;
    }
    return pEndpointVolume;
}

std::string AudioManagerWindows::getDeviceName( IMMDevice* device )
{
    IPropertyStore* pProps = nullptr;
    if ( device->OpenPropertyStore( STGM_READ, &pProps ) < 0 )
    {
        return "";
    }
    std::string name;
    PROPVARIANT varString;
    PropVariantInit( &varString );
    if ( pProps->GetValue( PKEY_Device_FriendlyName, &varString ) >= 0 )
    {
        if ( varString.vt != VT_LPWSTR || varString.pwszVal == nullptr )
        {
            name = "INVALID-NAME";
        }
        else
        {
            name = wideToUtf8( varString.pwszVal );
        }
        PropVariantClear( &varString );
    }
    pProps->Release();
    return name;
}

std::string AudioManagerWindows::getDeviceId( IMMDevice* device )
{
    LPWSTR ppstrId = nullptr;
    if ( device->GetId( &ppstrId ) >= 0 )
    {
        if ( ppstrId == nullptr )
        {
            return "INVALID-ID";
        }

        std::string id = wideToUtf8( ppstrId );
        CoTaskMemFree( ppstrId );
        return id;
    }
    return "";
}

std::vector<AudioDevice>
    AudioManagerWindows::getDevices( IMMDeviceEnumerator* deviceEnumerator,
                                     EDataFlow dataFlow )
{
    std::vector<AudioDevice> retval;
    IMMDeviceCollection* ppDevices = nullptr;
    if ( deviceEnumerator->EnumAudioEndpoints(
             dataFlow, DEVICE_STATE_ACTIVE, &ppDevices )
         >= 0 )
    {
        UINT count;
        ppDevices->GetCount( &count );
        for ( UINT i = 0; i < count; ++i )
        {
            IMMDevice* device = nullptr;
            ppDevices->Item( i, &device );
            if ( device )
            {
                retval.emplace_back( AudioDevice( getDeviceId( device ),
                                                  getDeviceName( device ) ) );
                device->Release();
            }
        }
        ppDevices->Release();
    }
    return retval;
}

HRESULT AudioManagerWindows::QueryInterface( REFIID riid, void** ppvObject )
{
    if ( IID_IUnknown == riid )
    {
        AddRef();
        *ppvObject = static_cast<IUnknown*>( this );
    }
    else if ( __uuidof( IMMNotificationClient ) == riid )
    {
        AddRef();
        *ppvObject = static_cast<IMMNotificationClient*>( this );
    }
    else
    {
        *ppvObject = nullptr;
        return E_NOINTERFACE;
    }
    return S_OK;
}

ULONG AudioManagerWindows::AddRef( void )
{
    return 1; // We don't need reference counting
}

ULONG AudioManagerWindows::Release( void )
{
    return 1; // We don't need reference counting
}

HRESULT AudioManagerWindows::OnDeviceStateChanged( LPCWSTR, DWORD )
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    // COM notifications arrive on a worker thread; marshal to the
    // controller's thread before touching Qt objects
    QMetaObject::invokeMethod(
        controller,
        [c = controller] { c->onDeviceStateChanged(); },
        Qt::QueuedConnection );
    return S_OK;
}

HRESULT AudioManagerWindows::OnDeviceAdded( LPCWSTR )
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    // COM notifications arrive on a worker thread; marshal to the
    // controller's thread before touching Qt objects
    QMetaObject::invokeMethod(
        controller,
        [c = controller] { c->onDeviceStateChanged(); },
        Qt::QueuedConnection );
    return S_OK;
}

HRESULT AudioManagerWindows::OnDeviceRemoved( LPCWSTR )
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    // COM notifications arrive on a worker thread; marshal to the
    // controller's thread before touching Qt objects
    QMetaObject::invokeMethod(
        controller,
        [c = controller] { c->onDeviceStateChanged(); },
        Qt::QueuedConnection );
    return S_OK;
}

HRESULT
AudioManagerWindows::OnDefaultDeviceChanged( EDataFlow flow,
                                             ERole role,
                                             LPCWSTR pwstrDefaultDeviceId )
{
    std::lock_guard<std::recursive_mutex> lock( _mutex );
    if ( flow == eCapture && role == eMultimedia )
    {
        if ( audioDeviceEnumerator )
        {
            auto device
                = getDevice( audioDeviceEnumerator, pwstrDefaultDeviceId );
            if ( device == micAudioDevice )
            {
                // Same object handed back with an extra reference
                if ( device )
                {
                    device->Release();
                }
            }
            else
            {
                if ( micAudioEndpointVolume )
                {
                    micAudioEndpointVolume->Release();
                    micAudioEndpointVolume = nullptr;
                }
                if ( micAudioDevice )
                {
                    micAudioDevice->Release();
                }
                micAudioDevice = device;
                if ( micAudioDevice )
                {
                    micAudioEndpointVolume
                        = getAudioEndpointVolume( micAudioDevice );
                }
                else if ( !pwstrDefaultDeviceId )
                {
                    qWarning() << "No recording device available.";
                }
                else
                {
                    const std::string name
                        = wideToUtf8( pwstrDefaultDeviceId );
                    qWarning() << "Could not find recording device \"" << name
                               << "\".";
                }
                // COM notifications arrive on a worker thread; marshal to the
                // controller's thread before touching Qt objects
                QMetaObject::invokeMethod(
                    controller,
                    [c = controller] { c->onNewRecordingDevice(); },
                    Qt::QueuedConnection );
            }
        }
    }
    else if ( flow == eRender && role == eMultimedia )
    {
        if ( audioDeviceEnumerator )
        {
            auto device
                = getDevice( audioDeviceEnumerator, pwstrDefaultDeviceId );
            if ( device == playbackAudioDevice )
            {
                // Same object handed back with an extra reference
                if ( device )
                {
                    device->Release();
                }
            }
            else
            {
                if ( playbackAudioDevice )
                {
                    playbackAudioDevice->Release();
                }
                playbackAudioDevice = device;
                if ( !pwstrDefaultDeviceId )
                {
                    qWarning() << "No playback device available.";
                }
                else if ( !playbackAudioDevice )
                {
                    const std::string name
                        = wideToUtf8( pwstrDefaultDeviceId );
                    qWarning()
                        << "Could not find playback device \"" << name << "\".";
                }
                // COM notifications arrive on a worker thread; marshal to the
                // controller's thread before touching Qt objects
                QMetaObject::invokeMethod(
                    controller,
                    [c = controller] { c->onNewPlaybackDevice(); },
                    Qt::QueuedConnection );
            }
        }
    }
    /*char* pszFlow = (char*)"?????";
    char* pszRole = (char*)"?????";

    switch (flow) {
    case eRender:
        pszFlow = (char*)"eRender";
        break;
    case eCapture:
        pszFlow = (char*)"eCapture";
        break;
    }

    switch (role) {
    case eConsole:
        pszRole = (char*)"eConsole";
        break;
    case eMultimedia:
        pszRole = (char*)"eMultimedia";
        break;
    case eCommunications:
        pszRole = (char*)"eCommunications";
        break;
    }

    std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> converter;
    std::string name = converter.to_bytes(pwstrDefaultDeviceId);
    printf(" %s -->New default device: flow = %s, role = %s\n", name.c_str(),
    pszFlow, pszRole); fflush(stdout);*/
    return S_OK;
}

HRESULT AudioManagerWindows::OnPropertyValueChanged( LPCWSTR,
                                                     const PROPERTYKEY )
{
    return S_OK;
}

} // namespace advsettings
