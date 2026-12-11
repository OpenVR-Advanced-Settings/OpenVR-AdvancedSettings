#include "AudioManagerPipewire.h"
#include "AudioManagerPipewire_internal.h"
#include "../AudioTabController.h"

// Used to get the compiler to shut up about C4100: unreferenced formal
// parameter. The cast is to get GCC to shut up about it.
#define UNREFERENCED_PARAMETER( P ) static_cast<void>( ( P ) )

// application namespace
namespace advsettings
{
AudioManagerPipewire::~AudioManagerPipewire()
{
    restorePipewireState();
    deinitializePipewire();
}

void AudioManagerPipewire::init( AudioTabController* controller )
{
    m_controller = controller;

    initializePipewire();
}

void AudioManagerPipewire::setPlaybackDevice( const std::string& id,
                                              bool notify )
{
    setPlaybackDeviceInternal( id );

    if ( notify )
    {
        m_controller->onNewPlaybackDevice();
    }
}

std::string AudioManagerPipewire::getPlaybackDevName()
{
    return getCurrentDefaultPlaybackDeviceName();
}

std::string AudioManagerPipewire::getPlaybackDevId()
{
    return getCurrentDefaultPlaybackDeviceId();
}

void AudioManagerPipewire::setMirrorDevice( const std::string& id, bool notify )
{
    setMirrorDeviceInternal( id );

    if ( notify )
    {
        m_controller->onNewMirrorDevice();
    }
}

bool AudioManagerPipewire::isMirrorValid()
{
    return isMirrorDeviceValid();
}

std::string AudioManagerPipewire::getMirrorDevName()
{
    return getMirrorDeviceName();
}

std::string AudioManagerPipewire::getMirrorDevId()
{
    return getMirrorDeviceId();
}

float AudioManagerPipewire::getMirrorVolume()
{
    return getMirrorDeviceVolume();
}

bool AudioManagerPipewire::setMirrorVolume( float value )
{
    if ( value > 1.0f )
    {
        value = 1.0f;
    }
    else if ( value < 0.0f )
    {
        value = 0.0f;
    }

    return setMirrorDeviceVolumeMute( value, {} );
}

bool AudioManagerPipewire::getMirrorMuted()
{
    return getMirrorDeviceMuted();
}

bool AudioManagerPipewire::setMirrorMuted( bool value )
{
    return setMirrorDeviceVolumeMute( {}, value );
}

bool AudioManagerPipewire::isMicValid()
{
    return isMicrophoneValid();
}

void AudioManagerPipewire::setMicDevice( const std::string& id, bool notify )
{
    setMicrophoneDevice( id );

    if ( notify )
    {
        m_controller->onNewRecordingDevice();
    }
}

std::string AudioManagerPipewire::getMicDevName()
{
    return getCurrentDefaultRecordingDeviceName();
}

std::string AudioManagerPipewire::getMicDevId()
{
    return getCurrentDefaultRecordingDeviceId();
}

float AudioManagerPipewire::getMicVolume()
{
    return getMicrophoneVolume();
}

bool AudioManagerPipewire::setMicVolume( float value )
{
    if ( value > 1.0f )
    {
        value = 1.0f;
    }
    else if ( value < 0.0f )
    {
        value = 0.0f;
    }

    return setMicrophoneVolume( value );
}

bool AudioManagerPipewire::getMicMuted()
{
    return getMicrophoneMuted();
}

bool AudioManagerPipewire::setMicMuted( bool value )
{
    return setMicMuteState( value );
}

std::vector<AudioDevice> AudioManagerPipewire::getRecordingDevices()
{
    return returnRecordingDevices();
}

std::vector<AudioDevice> AudioManagerPipewire::getPlaybackDevices()
{
    return returnPlaybackDevices();
}

} // namespace advsettings
