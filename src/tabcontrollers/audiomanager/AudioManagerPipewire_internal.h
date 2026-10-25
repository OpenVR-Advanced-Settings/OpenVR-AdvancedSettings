#pragma once
#include <pipewire/pipewire.h>
#include <pipewire/impl.h>
#include <pipewire/extensions/metadata.h>
#include <spa/param/audio/raw.h>
#include <spa/param/props.h>
#if __has_include( <spa/param/route.h>)
#    include <spa/param/route.h>
#endif
#include <spa/pod/builder.h>
#include <spa/pod/iter.h>
#include <cerrno>
#include <cstring>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <vector>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtLogging>
#include <QtDebug>
#include "AudioManager.h"

// Used to get the compiler to shut up about C4100: unreferenced formal
// parameter. The cast is to get GCC to shut up about it.
#define UNREFERENCED_PARAMETER( P ) static_cast<void>( ( P ) )

namespace advsettings
{
// Unlike PulseAudio there is no "default sink" on the server itself. The
// session manager (WirePlumber) publishes the current defaults in the
// "default" metadata object, and picks up user choices from the
// "default.configured.*" keys.
constexpr auto pipewireDefaultSinkKey = "default.audio.sink";
constexpr auto pipewireDefaultSourceKey = "default.audio.source";
constexpr auto pipewireConfiguredSinkKey = "default.configured.audio.sink";
constexpr auto pipewireConfiguredSourceKey = "default.configured.audio.source";

constexpr auto pipewireSyncTimeoutSeconds = 2;

// Our own mirror loopback streams, these must never be moved around.
constexpr auto pipewireMirrorNodePrefix = "ovras-mirror";

struct PipewireNode
{
    uint32_t id = SPA_ID_INVALID;
    std::string serial;
    std::string name;
    std::string description;
    std::string mediaClass;

    // Needed to set volume through the device route, which is what changes
    // the hardware volume (same thing pipewire-pulse does).
    uint32_t deviceId = SPA_ID_INVALID;
    int32_t profileDevice = -1;

    std::vector<float> channelVolumes;
    bool mute = false;

    pw_proxy* proxy = nullptr;
    spa_hook listener{};
};

struct PipewireRoute
{
    int32_t index;
    int32_t device;
};

struct PipewireDevice
{
    uint32_t id = SPA_ID_INVALID;
    // Active routes keyed by route device
    std::map<int32_t, PipewireRoute> routes;

    pw_proxy* proxy = nullptr;
    spa_hook listener{};
};

struct
{
    pw_thread_loop* loop = nullptr;
    pw_context* context = nullptr;
    pw_core* core = nullptr;
    pw_registry* registry = nullptr;
    pw_metadata* metadata = nullptr;
    uint32_t metadataId = SPA_ID_INVALID;

    spa_hook coreListener{};
    spa_hook registryListener{};
    spa_hook metadataListener{};

    // SteamVR doesn't mirror audio on Linux, so a loopback module copies the
    // playback device's monitor into the mirror device.
    pw_impl_module* mirrorModule = nullptr;

    bool connected = false;
    int pendingSeq = 0;
    bool syncDone = false;
} pipewirePointers;

struct
{
    std::string defaultSinkOutputDeviceId;
    std::string defaultSourceInputDeviceId;
    std::string mirrorDeviceId;

    std::string originalDefaultOutputDeviceId;
    std::string originalDefaultInputDeviceId;

    // Empty if the volume wasn't known, so we don't restore a bogus 0
    std::optional<float> originalDefaultOutputDeviceVolume;
    std::optional<float> originalDefaultInputDeviceVolume;

    // unique_ptr so the spa_hooks inside never move
    std::map<uint32_t, std::unique_ptr<PipewireNode>> nodes;
    std::map<uint32_t, std::unique_ptr<PipewireDevice>> devices;
} pipewireData;

// Keeps the thread loop locked for the scope. Every pipewire call outside of
// the loop's own callbacks has to hold this.
class PipewireLoopLock
{
public:
    PipewireLoopLock()
    {
        if ( pipewirePointers.loop )
        {
            pw_thread_loop_lock( pipewirePointers.loop );
        }
    }
    ~PipewireLoopLock()
    {
        if ( pipewirePointers.loop )
        {
            pw_thread_loop_unlock( pipewirePointers.loop );
        }
    }
    PipewireLoopLock( const PipewireLoopLock& ) = delete;
    PipewireLoopLock& operator=( const PipewireLoopLock& ) = delete;
};

bool isSinkClass( const std::string& mediaClass )
{
    return mediaClass == "Audio/Sink" || mediaClass == "Audio/Duplex";
}

bool isSourceClass( const std::string& mediaClass )
{
    return mediaClass == "Audio/Source" || mediaClass == "Audio/Source/Virtual"
           || mediaClass == "Audio/Duplex";
}

bool isInputStreamClass( const std::string& mediaClass )
{
    return mediaClass == "Stream/Input/Audio";
}

std::string dictString( const spa_dict* props, const char* key )
{
    if ( !props )
    {
        return "";
    }
    const auto value = spa_dict_lookup( props, key );
    return value ? value : "";
}

// Error function
void dumpPipewireState()
{
    qCritical() << "____";

    qCritical() << "Dumping PipeWire state: ";
    qCritical() << "loop: " << pipewirePointers.loop;
    qCritical() << "context: " << pipewirePointers.context;
    qCritical() << "core: " << pipewirePointers.core;
    qCritical() << "metadata: " << pipewirePointers.metadata;
    qCritical() << "connected: " << pipewirePointers.connected;

    qCritical() << "";

    qCritical() << "Data:";
    qCritical() << "\tdefaultSinkOutputDeviceId: "
                << pipewireData.defaultSinkOutputDeviceId;
    qCritical() << "\tdefaultSourceInputDeviceId: "
                << pipewireData.defaultSourceInputDeviceId;

    qCritical() << "";

    qCritical() << "nodes: ";
    if ( pipewireData.nodes.size() == 0 )
        qCritical() << "\tNodes size zero.";
    for ( const auto& [id, node] : pipewireData.nodes )
    {
        qCritical() << "\tNode Id: " << id << " class: " << node->mediaClass
                    << " name: " << node->name
                    << " description: " << node->description;
    }

    qCritical() << "____";
}

// Waits until the server has processed everything sent so far, and every
// event caused by it has been dispatched. Must hold PipewireLoopLock.
bool pipewireRoundtrip()
{
    if ( !pipewirePointers.core || !pipewirePointers.connected )
    {
        return false;
    }

    pipewirePointers.syncDone = false;
    pipewirePointers.pendingSeq = pw_core_sync(
        pipewirePointers.core, PW_ID_CORE, pipewirePointers.pendingSeq );

    while ( !pipewirePointers.syncDone )
    {
        if ( pw_thread_loop_timed_wait( pipewirePointers.loop,
                                        pipewireSyncTimeoutSeconds )
             != 0 )
        {
            qCritical() << "Timed out waiting for PipeWire sync.";
            return false;
        }
    }

    return pipewirePointers.connected;
}

// --- core ---

void onCoreDone( void* data, uint32_t id, int seq )
{
    UNREFERENCED_PARAMETER( data );

    if ( id == PW_ID_CORE && seq == pipewirePointers.pendingSeq )
    {
        pipewirePointers.syncDone = true;
        pw_thread_loop_signal( pipewirePointers.loop, false );
    }
}

void onCoreError( void* data,
                  uint32_t id,
                  int seq,
                  int res,
                  const char* message )
{
    UNREFERENCED_PARAMETER( data );
    UNREFERENCED_PARAMETER( seq );

    qCritical() << "PipeWire error on id " << id << ": " << res << " "
                << ( message ? message : "" );

    if ( id == PW_ID_CORE && res == -EPIPE )
    {
        qCritical() << "Lost connection to PipeWire.";
        pipewirePointers.connected = false;
        pipewirePointers.syncDone = true;
        pw_thread_loop_signal( pipewirePointers.loop, false );
    }
}

pw_core_events makeCoreEvents()
{
    pw_core_events events{};
    events.version = PW_VERSION_CORE_EVENTS;
    events.done = onCoreDone;
    events.error = onCoreError;
    return events;
}

const pw_core_events coreEvents = makeCoreEvents();

// --- nodes ---

void onNodeInfo( void* data, const pw_node_info* info )
{
    auto* node = static_cast<PipewireNode*>( data );

    if ( !info || !( info->change_mask & PW_NODE_CHANGE_MASK_PROPS ) )
    {
        return;
    }

    const auto deviceId = dictString( info->props, "device.id" );
    if ( !deviceId.empty() )
    {
        node->deviceId = static_cast<uint32_t>( std::stoul( deviceId ) );
    }

    const auto profileDevice = dictString( info->props, "card.profile.device" );
    if ( !profileDevice.empty() )
    {
        node->profileDevice = std::stoi( profileDevice );
    }

    const auto description = dictString( info->props, "node.description" );
    if ( !description.empty() )
    {
        node->description = description;
    }
}

void onNodeParam( void* data,
                  int seq,
                  uint32_t id,
                  uint32_t index,
                  uint32_t next,
                  const spa_pod* param )
{
    UNREFERENCED_PARAMETER( seq );
    UNREFERENCED_PARAMETER( index );
    UNREFERENCED_PARAMETER( next );

    auto* node = static_cast<PipewireNode*>( data );

    if ( id != SPA_PARAM_Props || !param
         || !spa_pod_is_object_type( param, SPA_TYPE_OBJECT_Props ) )
    {
        return;
    }

    const auto* object = reinterpret_cast<const spa_pod_object*>( param );

    const auto* volumesProp
        = spa_pod_object_find_prop( object, nullptr, SPA_PROP_channelVolumes );
    if ( volumesProp )
    {
        float volumes[SPA_AUDIO_MAX_CHANNELS];
        const auto count = spa_pod_copy_array( &volumesProp->value,
                                               SPA_TYPE_Float,
                                               volumes,
                                               SPA_AUDIO_MAX_CHANNELS );
        if ( count > 0 )
        {
            node->channelVolumes.assign( volumes, volumes + count );
        }
    }

    const auto* muteProp
        = spa_pod_object_find_prop( object, nullptr, SPA_PROP_mute );
    if ( muteProp )
    {
        bool mute = false;
        if ( spa_pod_get_bool( &muteProp->value, &mute ) == 0 )
        {
            node->mute = mute;
        }
    }
}

pw_node_events makeNodeEvents()
{
    pw_node_events events{};
    events.version = PW_VERSION_NODE_EVENTS;
    events.info = onNodeInfo;
    events.param = onNodeParam;
    return events;
}

const pw_node_events nodeEvents = makeNodeEvents();

// --- devices ---

void onDeviceParam( void* data,
                    int seq,
                    uint32_t id,
                    uint32_t index,
                    uint32_t next,
                    const spa_pod* param )
{
    UNREFERENCED_PARAMETER( seq );
    UNREFERENCED_PARAMETER( index );
    UNREFERENCED_PARAMETER( next );

    auto* device = static_cast<PipewireDevice*>( data );

    if ( id != SPA_PARAM_Route || !param
         || !spa_pod_is_object_type( param, SPA_TYPE_OBJECT_ParamRoute ) )
    {
        return;
    }

    const auto* object = reinterpret_cast<const spa_pod_object*>( param );
    const auto* indexProp
        = spa_pod_object_find_prop( object, nullptr, SPA_PARAM_ROUTE_index );
    const auto* deviceProp
        = spa_pod_object_find_prop( object, nullptr, SPA_PARAM_ROUTE_device );
    if ( !indexProp || !deviceProp )
    {
        return;
    }

    PipewireRoute route{};
    if ( spa_pod_get_int( &indexProp->value, &route.index ) != 0
         || spa_pod_get_int( &deviceProp->value, &route.device ) != 0 )
    {
        return;
    }

    device->routes[route.device] = route;
}

pw_device_events makeDeviceEvents()
{
    pw_device_events events{};
    events.version = PW_VERSION_DEVICE_EVENTS;
    events.param = onDeviceParam;
    return events;
}

const pw_device_events deviceEvents = makeDeviceEvents();

// --- metadata ---

std::string parseMetadataName( const char* value )
{
    if ( !value )
    {
        return "";
    }

    // Values look like { "name": "alsa_output.pci-0000_00_1f.3.analog-stereo" }
    const auto document = QJsonDocument::fromJson( QByteArray( value ) );
    return document.object().value( "name" ).toString().toStdString();
}

int onMetadataProperty( void* data,
                        uint32_t subject,
                        const char* key,
                        const char* type,
                        const char* value )
{
    UNREFERENCED_PARAMETER( data );
    UNREFERENCED_PARAMETER( type );

    if ( subject != PW_ID_CORE )
    {
        return 0;
    }

    // A null key means everything was cleared
    if ( !key )
    {
        pipewireData.defaultSinkOutputDeviceId.clear();
        pipewireData.defaultSourceInputDeviceId.clear();
        return 0;
    }

    if ( std::strcmp( key, pipewireDefaultSinkKey ) == 0 )
    {
        pipewireData.defaultSinkOutputDeviceId = parseMetadataName( value );
    }
    else if ( std::strcmp( key, pipewireDefaultSourceKey ) == 0 )
    {
        pipewireData.defaultSourceInputDeviceId = parseMetadataName( value );
    }

    return 0;
}

pw_metadata_events makeMetadataEvents()
{
    pw_metadata_events events{};
    events.version = PW_VERSION_METADATA_EVENTS;
    events.property = onMetadataProperty;
    return events;
}

const pw_metadata_events metadataEvents = makeMetadataEvents();

// --- registry ---

void bindNode( uint32_t id, const char* type, const spa_dict* props )
{
    const auto mediaClass = dictString( props, PW_KEY_MEDIA_CLASS );
    const auto isDevice
        = isSinkClass( mediaClass ) || isSourceClass( mediaClass );
    if ( !isDevice && !isInputStreamClass( mediaClass ) )
    {
        return;
    }

    auto node = std::make_unique<PipewireNode>();
    node->id = id;
    node->mediaClass = mediaClass;
    node->serial = dictString( props, "object.serial" );
    node->name = dictString( props, PW_KEY_NODE_NAME );
    node->description = dictString( props, PW_KEY_NODE_DESCRIPTION );
    if ( node->description.empty() )
    {
        node->description = dictString( props, PW_KEY_NODE_NICK );
    }
    if ( node->description.empty() )
    {
        node->description = node->name;
    }

    // Streams only need to be known about so they can be moved, no need to
    // listen to them.
    if ( isDevice )
    {
        auto* proxy = static_cast<pw_node*>( pw_registry_bind(
            pipewirePointers.registry, id, type, PW_VERSION_NODE, 0 ) );
        if ( !proxy )
        {
            qCritical() << "Failed to bind PipeWire node " << id;
            return;
        }
        node->proxy = reinterpret_cast<pw_proxy*>( proxy );
        pw_node_add_listener( proxy, &node->listener, &nodeEvents, node.get() );

        uint32_t params[] = { SPA_PARAM_Props };
        pw_node_subscribe_params( proxy, params, 1 );
    }

    pipewireData.nodes[id] = std::move( node );
}

void bindDevice( uint32_t id, const char* type, const spa_dict* props )
{
    if ( dictString( props, PW_KEY_MEDIA_CLASS ) != "Audio/Device" )
    {
        return;
    }

    auto device = std::make_unique<PipewireDevice>();
    device->id = id;

    auto* proxy = static_cast<pw_device*>( pw_registry_bind(
        pipewirePointers.registry, id, type, PW_VERSION_DEVICE, 0 ) );
    if ( !proxy )
    {
        qCritical() << "Failed to bind PipeWire device " << id;
        return;
    }
    device->proxy = reinterpret_cast<pw_proxy*>( proxy );
    pw_device_add_listener(
        proxy, &device->listener, &deviceEvents, device.get() );

    uint32_t params[] = { SPA_PARAM_Route };
    pw_device_subscribe_params( proxy, params, 1 );

    pipewireData.devices[id] = std::move( device );
}

void bindMetadata( uint32_t id, const char* type, const spa_dict* props )
{
    if ( pipewirePointers.metadata
         || dictString( props, PW_KEY_METADATA_NAME ) != "default" )
    {
        return;
    }

    pipewirePointers.metadata = static_cast<pw_metadata*>( pw_registry_bind(
        pipewirePointers.registry, id, type, PW_VERSION_METADATA, 0 ) );
    if ( !pipewirePointers.metadata )
    {
        qCritical() << "Failed to bind PipeWire default metadata.";
        return;
    }
    pipewirePointers.metadataId = id;
    pw_metadata_add_listener( pipewirePointers.metadata,
                              &pipewirePointers.metadataListener,
                              &metadataEvents,
                              nullptr );
}

void onRegistryGlobal( void* data,
                       uint32_t id,
                       uint32_t permissions,
                       const char* type,
                       uint32_t version,
                       const spa_dict* props )
{
    UNREFERENCED_PARAMETER( data );
    UNREFERENCED_PARAMETER( permissions );
    UNREFERENCED_PARAMETER( version );

    if ( std::strcmp( type, PW_TYPE_INTERFACE_Node ) == 0 )
    {
        bindNode( id, type, props );
    }
    else if ( std::strcmp( type, PW_TYPE_INTERFACE_Device ) == 0 )
    {
        bindDevice( id, type, props );
    }
    else if ( std::strcmp( type, PW_TYPE_INTERFACE_Metadata ) == 0 )
    {
        bindMetadata( id, type, props );
    }
}

template <class T> void destroyProxy( T& object )
{
    if ( object.proxy )
    {
        spa_hook_remove( &object.listener );
        pw_proxy_destroy( object.proxy );
        object.proxy = nullptr;
    }
}

void destroyMetadata()
{
    if ( pipewirePointers.metadata )
    {
        spa_hook_remove( &pipewirePointers.metadataListener );
        pw_proxy_destroy(
            reinterpret_cast<pw_proxy*>( pipewirePointers.metadata ) );
        pipewirePointers.metadata = nullptr;
        pipewirePointers.metadataId = SPA_ID_INVALID;
    }
}

void onRegistryGlobalRemove( void* data, uint32_t id )
{
    UNREFERENCED_PARAMETER( data );

    if ( auto node = pipewireData.nodes.find( id );
         node != pipewireData.nodes.end() )
    {
        destroyProxy( *node->second );
        pipewireData.nodes.erase( node );
    }
    else if ( auto device = pipewireData.devices.find( id );
              device != pipewireData.devices.end() )
    {
        destroyProxy( *device->second );
        pipewireData.devices.erase( device );
    }
    else if ( id == pipewirePointers.metadataId )
    {
        destroyMetadata();
    }
}

pw_registry_events makeRegistryEvents()
{
    pw_registry_events events{};
    events.version = PW_VERSION_REGISTRY_EVENTS;
    events.global = onRegistryGlobal;
    events.global_remove = onRegistryGlobalRemove;
    return events;
}

const pw_registry_events registryEvents = makeRegistryEvents();

// --- helpers used by the getters/setters ---

PipewireNode* findDeviceNode( const std::string& name, const bool sink )
{
    for ( auto& [id, node] : pipewireData.nodes )
    {
        const auto matchesClass = sink ? isSinkClass( node->mediaClass )
                                       : isSourceClass( node->mediaClass );
        if ( matchesClass && node->name == name )
        {
            return node.get();
        }
    }
    return nullptr;
}

PipewireNode* defaultSinkNode()
{
    return findDeviceNode( pipewireData.defaultSinkOutputDeviceId, true );
}

PipewireNode* defaultSourceNode()
{
    return findDeviceNode( pipewireData.defaultSourceInputDeviceId, false );
}

std::optional<float> averageVolume( const PipewireNode* node )
{
    if ( !node || node->channelVolumes.empty() )
    {
        return {};
    }

    const auto sum = std::accumulate(
        node->channelVolumes.begin(), node->channelVolumes.end(), 0.0f );
    return sum / static_cast<float>( node->channelVolumes.size() );
}

std::vector<AudioDevice> collectDevices( const bool sink )
{
    std::vector<AudioDevice> devices;
    for ( const auto& [id, node] : pipewireData.nodes )
    {
        const auto matchesClass = sink ? isSinkClass( node->mediaClass )
                                       : isSourceClass( node->mediaClass );
        if ( matchesClass )
        {
            devices.push_back( AudioDevice( node->name, node->description ) );
        }
    }
    return devices;
}

spa_pod* buildProps( spa_pod_builder* builder,
                     spa_pod_frame* frame,
                     const uint32_t id,
                     const std::vector<float>* volumes,
                     const std::optional<bool> mute )
{
    spa_pod_builder_push_object( builder, frame, SPA_TYPE_OBJECT_Props, id );
    if ( volumes )
    {
        spa_pod_builder_prop( builder, SPA_PROP_channelVolumes, 0 );
        spa_pod_builder_array( builder,
                               sizeof( float ),
                               SPA_TYPE_Float,
                               static_cast<uint32_t>( volumes->size() ),
                               volumes->data() );
    }
    if ( mute )
    {
        spa_pod_builder_prop( builder, SPA_PROP_mute, 0 );
        spa_pod_builder_bool( builder, *mute );
    }
    return static_cast<spa_pod*>( spa_pod_builder_pop( builder, frame ) );
}

// Hardware devices have their volume on the device route, everything else
// (virtual sinks etc.) on the node itself.
bool setNodeVolumeMute( PipewireNode* node,
                        const std::optional<float> volume,
                        const std::optional<bool> mute )
{
    if ( !node || !node->proxy )
    {
        qCritical() << "setNodeVolumeMute called without a valid node.";
        return false;
    }

    std::vector<float> volumes;
    if ( volume )
    {
        if ( node->channelVolumes.empty() )
        {
            qCritical() << "No channel volumes known for node '" << node->name
                        << "'.";
            return false;
        }
        volumes.assign( node->channelVolumes.size(), *volume );
    }
    const auto* volumesPtr = volume ? &volumes : nullptr;

    uint8_t buffer[1024];
    spa_pod_builder builder{};
    spa_pod_builder_init( &builder, buffer, sizeof( buffer ) );
    spa_pod_frame frames[2];

    PipewireDevice* device = nullptr;
    if ( auto found = pipewireData.devices.find( node->deviceId );
         found != pipewireData.devices.end() )
    {
        device = found->second.get();
    }

    if ( device && device->proxy && node->profileDevice >= 0
         && device->routes.count( node->profileDevice ) )
    {
        const auto& route = device->routes.at( node->profileDevice );

        spa_pod_builder_push_object(
            &builder, &frames[0], SPA_TYPE_OBJECT_ParamRoute, SPA_PARAM_Route );
        spa_pod_builder_prop( &builder, SPA_PARAM_ROUTE_index, 0 );
        spa_pod_builder_int( &builder, route.index );
        spa_pod_builder_prop( &builder, SPA_PARAM_ROUTE_device, 0 );
        spa_pod_builder_int( &builder, route.device );
        spa_pod_builder_prop( &builder, SPA_PARAM_ROUTE_props, 0 );
        buildProps( &builder, &frames[1], SPA_PARAM_Route, volumesPtr, mute );
        spa_pod_builder_prop( &builder, SPA_PARAM_ROUTE_save, 0 );
        spa_pod_builder_bool( &builder, true );
        const auto* param = static_cast<spa_pod*>(
            spa_pod_builder_pop( &builder, &frames[0] ) );

        pw_device_set_param( reinterpret_cast<pw_device*>( device->proxy ),
                             SPA_PARAM_Route,
                             0,
                             param );
    }
    else
    {
        const auto* param = buildProps(
            &builder, &frames[0], SPA_PARAM_Props, volumesPtr, mute );

        pw_node_set_param( reinterpret_cast<pw_node*>( node->proxy ),
                           SPA_PARAM_Props,
                           0,
                           param );
    }

    // The new params arrive asynchronously, assume they took so immediate
    // reads are consistent.
    if ( volume )
    {
        node->channelVolumes = volumes;
    }
    if ( mute )
    {
        node->mute = *mute;
    }

    return pipewireRoundtrip();
}

bool setConfiguredDefault( const char* key, const std::string& name )
{
    if ( !pipewirePointers.metadata )
    {
        qCritical() << "No PipeWire default metadata, is a session manager "
                       "running?";
        return false;
    }

    QJsonObject object;
    object.insert( "name", QString::fromStdString( name ) );
    const auto json = QJsonDocument( object ).toJson( QJsonDocument::Compact );

    pw_metadata_set_property( pipewirePointers.metadata,
                              PW_ID_CORE,
                              key,
                              "Spa:String:JSON",
                              json.constData() );

    return pipewireRoundtrip();
}

// SPA JSON string, quoted and escaped
std::string spaJsonString( const std::string& value )
{
    std::string result = "\"";
    for ( const auto c : value )
    {
        if ( c == '"' || c == '\\' )
        {
            result += '\\';
        }
        result += c;
    }
    return result + "\"";
}

void destroyMirrorLoopback()
{
    if ( pipewirePointers.mirrorModule )
    {
        pw_impl_module_destroy( pipewirePointers.mirrorModule );
        pipewirePointers.mirrorModule = nullptr;
    }
}

// Must hold PipewireLoopLock.
bool createMirrorLoopback( const std::string& playbackName,
                           const std::string& mirrorName )
{
    destroyMirrorLoopback();

    if ( playbackName.empty() || mirrorName.empty()
         || playbackName == mirrorName )
    {
        qWarning() << "Not mirroring '" << playbackName << "' to '"
                   << mirrorName << "'.";
        return false;
    }

    const auto playback = spaJsonString( playbackName );
    const auto mirror = spaJsonString( mirrorName );
    const std::string prefix = pipewireMirrorNodePrefix;

    // The capture side records the playback sink's monitor, the playback side
    // plays it on the mirror device. dont-fallback keeps either side from
    // landing on the default sink if its target goes away, which would loop
    // the audio back into itself.
    const auto args = "{ node.description = \"Advanced Settings Audio Mirror\""
                      " capture.props = {"
                      " node.name = \""
                      + prefix
                      + "-capture\""
                        " stream.capture.sink = true"
                        " node.passive = true"
                        " node.dont-fallback = true"
                        " target.object = "
                      + playback + " node.target = " + playback
                      + " }"
                        " playback.props = {"
                        " node.name = \""
                      + prefix
                      + "-playback\""
                        " node.dont-fallback = true"
                        " target.object = "
                      + mirror + " node.target = " + mirror + " } }";

    pipewirePointers.mirrorModule
        = pw_context_load_module( pipewirePointers.context,
                                  "libpipewire-module-loopback",
                                  args.c_str(),
                                  nullptr );
    if ( !pipewirePointers.mirrorModule )
    {
        qCritical() << "Failed to load PipeWire loopback module for mirroring: "
                    << std::strerror( errno );
        return false;
    }

    qDebug() << "Mirroring '" << playbackName << "' to '" << mirrorName
             << "'.";

    return pipewireRoundtrip();
}

// --- functions used by AudioManagerPipewire ---

void setPlaybackDeviceInternal( const std::string& id )
{
    PipewireLoopLock lock;

    if ( !setConfiguredDefault( pipewireConfiguredSinkKey, id ) )
    {
        qCritical() << "setPlaybackDeviceInternal failed to set default sink "
                       "for device '"
                    << id << "'.";
        return;
    }

    // The session manager updates the real default asynchronously
    pipewireData.defaultSinkOutputDeviceId = id;

    // The mirror follows the playback device
    if ( pipewirePointers.mirrorModule )
    {
        createMirrorLoopback( id, pipewireData.mirrorDeviceId );
    }

    qDebug() << "setPlaybackDeviceInternal done with id: " << id;
}

std::string getCurrentDefaultPlaybackDeviceName()
{
    PipewireLoopLock lock;
    pipewireRoundtrip();

    if ( const auto* node = defaultSinkNode() )
    {
        qDebug() << "getCurrentDefaultPlaybackDeviceName done with "
                 << node->description;
        return node->description;
    }
    qCritical() << "Unable to find default playback device.";

    return "ERROR";
}

std::string getCurrentDefaultPlaybackDeviceId()
{
    PipewireLoopLock lock;
    pipewireRoundtrip();

    qDebug() << "getCurrentDefaultPlaybackDeviceId done with "
             << pipewireData.defaultSinkOutputDeviceId;

    return pipewireData.defaultSinkOutputDeviceId;
}

std::string getCurrentDefaultRecordingDeviceName()
{
    PipewireLoopLock lock;
    pipewireRoundtrip();

    if ( const auto* node = defaultSourceNode() )
    {
        qDebug() << "getCurrentDefaultRecordingDeviceName done with: "
                 << node->description;
        return node->description;
    }
    qCritical() << "Unable to find default recording device.";

    return "ERROR";
}

std::string getCurrentDefaultRecordingDeviceId()
{
    PipewireLoopLock lock;
    pipewireRoundtrip();

    qDebug() << "getCurrentDefaultRecordingDeviceId done with "
             << pipewireData.defaultSourceInputDeviceId;

    return pipewireData.defaultSourceInputDeviceId;
}

std::vector<AudioDevice> returnRecordingDevices()
{
    PipewireLoopLock lock;
    pipewireRoundtrip();

    return collectDevices( false );
}

std::vector<AudioDevice> returnPlaybackDevices()
{
    PipewireLoopLock lock;
    pipewireRoundtrip();

    return collectDevices( true );
}

bool isMicrophoneValid()
{
    PipewireLoopLock lock;
    pipewireRoundtrip();

    return pipewireData.defaultSourceInputDeviceId != "";
}

float getMicrophoneVolume()
{
    PipewireLoopLock lock;
    pipewireRoundtrip();

    return averageVolume( defaultSourceNode() ).value_or( 0.0f );
}

bool getMicrophoneMuted()
{
    PipewireLoopLock lock;
    pipewireRoundtrip();

    const auto* node = defaultSourceNode();
    return node ? node->mute : false;
}

void setMicrophoneDevice( const std::string& id )
{
    qDebug() << "setMicrophoneDevice called with 'id': " << id;

    PipewireLoopLock lock;

    if ( !setConfiguredDefault( pipewireConfiguredSourceKey, id ) )
    {
        qCritical() << "Error setting microphone device for '" << id << "'.";
        return;
    }
    pipewireData.defaultSourceInputDeviceId = id;

    // Move existing recording streams over too, same as the PulseAudio
    // implementation did with its source outputs.
    const auto* source = findDeviceNode( id, false );
    if ( !source )
    {
        qCritical() << "Error in moving recording streams, no source '" << id
                    << "'.";
        return;
    }

    for ( const auto& [streamId, stream] : pipewireData.nodes )
    {
        if ( !isInputStreamClass( stream->mediaClass )
             || stream->name.rfind( pipewireMirrorNodePrefix, 0 ) == 0 )
        {
            continue;
        }

        qDebug() << "Attempting to move stream: '" << streamId
                 << "' to source '" << source->id << "' with stream name "
                 << stream->name << ".";

        const auto targetNode = std::to_string( source->id );
        pw_metadata_set_property( pipewirePointers.metadata,
                                  streamId,
                                  "target.node",
                                  "Spa:Id",
                                  targetNode.c_str() );
        if ( !source->serial.empty() )
        {
            pw_metadata_set_property( pipewirePointers.metadata,
                                      streamId,
                                      "target.object",
                                      "Spa:Id",
                                      source->serial.c_str() );
        }
    }

    if ( !pipewireRoundtrip() )
    {
        qCritical() << "Error in moving recording streams to new source.";
    }

    qDebug() << "setMicrophoneDevice done.";
}

bool setPlaybackVolume( const float volume )
{
    qDebug() << "setPlaybackVolume called with 'volume': " << volume;

    PipewireLoopLock lock;
    pipewireRoundtrip();

    const auto success = setNodeVolumeMute( defaultSinkNode(), volume, {} );

    if ( !success )
    {
        qCritical() << "setPlaybackVolume failed to set volume '" << volume
                    << "' for device '"
                    << pipewireData.defaultSinkOutputDeviceId << "'.";
    }

    qDebug() << "setPlaybackVolume done with 'success': " << success;

    return success;
}

bool setMicrophoneVolume( const float volume )
{
    qDebug() << "setMicrophoneVolume called with 'volume': " << volume;

    PipewireLoopLock lock;
    pipewireRoundtrip();

    const auto success = setNodeVolumeMute( defaultSourceNode(), volume, {} );

    if ( !success )
    {
        qCritical() << "setMicrophoneVolume failed to set volume '" << volume
                    << "' for device '"
                    << pipewireData.defaultSourceInputDeviceId << "'.";
    }

    qDebug() << "setMicrophoneVolume done with 'success': " << success;

    return success;
}

bool setMicMuteState( const bool muted )
{
    qDebug() << "setMicMuteState called with 'muted': " << muted;

    PipewireLoopLock lock;
    pipewireRoundtrip();

    const auto success = setNodeVolumeMute( defaultSourceNode(), {}, muted );

    if ( !success )
    {
        qCritical() << "setMicMuteState failed to set muted '" << muted
                    << "' for device '"
                    << pipewireData.defaultSourceInputDeviceId << "'.";
    }

    qDebug() << "setMicMuteState done with 'success': " << success;

    return success;
}

void setMirrorDeviceInternal( const std::string& id )
{
    qDebug() << "setMirrorDeviceInternal called with 'id': " << id;

    PipewireLoopLock lock;
    pipewireRoundtrip();

    if ( id.empty() )
    {
        destroyMirrorLoopback();
        pipewireData.mirrorDeviceId.clear();
        return;
    }

    if ( !findDeviceNode( id, true ) )
    {
        qWarning() << "Could not find mirror device '" << id << "'.";
        return;
    }

    if ( !createMirrorLoopback( pipewireData.defaultSinkOutputDeviceId, id ) )
    {
        qCritical() << "setMirrorDeviceInternal failed to mirror to '" << id
                    << "'.";
        pipewireData.mirrorDeviceId.clear();
        return;
    }
    pipewireData.mirrorDeviceId = id;

    qDebug() << "setMirrorDeviceInternal done.";
}

bool isMirrorDeviceValid()
{
    PipewireLoopLock lock;

    return pipewirePointers.mirrorModule
           && findDeviceNode( pipewireData.mirrorDeviceId, true );
}

std::string getMirrorDeviceName()
{
    PipewireLoopLock lock;

    const auto* node = findDeviceNode( pipewireData.mirrorDeviceId, true );
    return node ? node->description : "";
}

std::string getMirrorDeviceId()
{
    PipewireLoopLock lock;

    return pipewireData.mirrorDeviceId;
}

float getMirrorDeviceVolume()
{
    PipewireLoopLock lock;
    pipewireRoundtrip();

    return averageVolume( findDeviceNode( pipewireData.mirrorDeviceId, true ) )
        .value_or( 0.0f );
}

bool getMirrorDeviceMuted()
{
    PipewireLoopLock lock;
    pipewireRoundtrip();

    const auto* node = findDeviceNode( pipewireData.mirrorDeviceId, true );
    return node ? node->mute : false;
}

bool setMirrorDeviceVolumeMute( const std::optional<float> volume,
                                const std::optional<bool> mute )
{
    PipewireLoopLock lock;
    pipewireRoundtrip();

    const auto success = setNodeVolumeMute(
        findDeviceNode( pipewireData.mirrorDeviceId, true ), volume, mute );

    if ( !success )
    {
        qCritical() << "setMirrorDeviceVolumeMute failed for device '"
                    << pipewireData.mirrorDeviceId << "'.";
    }

    return success;
}

void restorePipewireState()
{
    qDebug() << "restorePipewireState called.";

    if ( !pipewirePointers.connected )
    {
        qCritical() << "restorePipewireState: not connected to PipeWire.";
        return;
    }

    if ( !pipewireData.originalDefaultOutputDeviceId.empty() )
    {
        setPlaybackDeviceInternal( pipewireData.originalDefaultOutputDeviceId );
    }
    if ( pipewireData.originalDefaultOutputDeviceVolume )
    {
        setPlaybackVolume( *pipewireData.originalDefaultOutputDeviceVolume );
    }

    if ( !pipewireData.originalDefaultInputDeviceId.empty() )
    {
        setMicrophoneDevice( pipewireData.originalDefaultInputDeviceId );
    }
    if ( pipewireData.originalDefaultInputDeviceVolume )
    {
        setMicrophoneVolume( *pipewireData.originalDefaultInputDeviceVolume );
    }

    qDebug() << "restorePipewireState done.";
}

void deinitializePipewire()
{
    if ( !pipewirePointers.loop )
    {
        return;
    }

    pw_thread_loop_lock( pipewirePointers.loop );

    destroyMirrorLoopback();

    for ( auto& [id, node] : pipewireData.nodes )
    {
        destroyProxy( *node );
    }
    pipewireData.nodes.clear();
    for ( auto& [id, device] : pipewireData.devices )
    {
        destroyProxy( *device );
    }
    pipewireData.devices.clear();
    destroyMetadata();

    if ( pipewirePointers.registry )
    {
        spa_hook_remove( &pipewirePointers.registryListener );
        pw_proxy_destroy(
            reinterpret_cast<pw_proxy*>( pipewirePointers.registry ) );
        pipewirePointers.registry = nullptr;
    }
    if ( pipewirePointers.core )
    {
        spa_hook_remove( &pipewirePointers.coreListener );
        pw_core_disconnect( pipewirePointers.core );
        pipewirePointers.core = nullptr;
    }
    pipewirePointers.connected = false;

    pw_thread_loop_unlock( pipewirePointers.loop );
    pw_thread_loop_stop( pipewirePointers.loop );

    if ( pipewirePointers.context )
    {
        pw_context_destroy( pipewirePointers.context );
        pipewirePointers.context = nullptr;
    }
    pw_thread_loop_destroy( pipewirePointers.loop );
    pipewirePointers.loop = nullptr;

    pw_deinit();
}

void initializePipewire()
{
    qDebug() << "initializePipewire called.";

    pw_init( nullptr, nullptr );

    pipewirePointers.loop
        = pw_thread_loop_new( "openvr-advanced-settings", nullptr );
    if ( !pipewirePointers.loop )
    {
        qCritical() << "Failed to create PipeWire thread loop.";
        return;
    }

    pipewirePointers.context = pw_context_new(
        pw_thread_loop_get_loop( pipewirePointers.loop ), nullptr, 0 );
    if ( !pipewirePointers.context )
    {
        qCritical() << "Failed to create PipeWire context.";
        return;
    }

    if ( pw_thread_loop_start( pipewirePointers.loop ) != 0 )
    {
        qCritical() << "Failed to start PipeWire thread loop.";
        return;
    }

    {
        PipewireLoopLock lock;

        pipewirePointers.core
            = pw_context_connect( pipewirePointers.context, nullptr, 0 );
        if ( !pipewirePointers.core )
        {
            qCritical() << "Failed to connect to PipeWire.";
            return;
        }
        pipewirePointers.connected = true;

        pw_core_add_listener( pipewirePointers.core,
                              &pipewirePointers.coreListener,
                              &coreEvents,
                              nullptr );

        pipewirePointers.registry = pw_core_get_registry(
            pipewirePointers.core, PW_VERSION_REGISTRY, 0 );
        pw_registry_add_listener( pipewirePointers.registry,
                                  &pipewirePointers.registryListener,
                                  &registryEvents,
                                  nullptr );

        // First roundtrip gets the globals, which binds the objects we care
        // about. The second gets their info, params and metadata.
        pipewireRoundtrip();
        pipewireRoundtrip();

        if ( !pipewirePointers.metadata )
        {
            qCritical() << "No PipeWire default metadata found, is a session "
                           "manager (WirePlumber) running?";
            dumpPipewireState();
        }

        pipewireData.originalDefaultInputDeviceId
            = pipewireData.defaultSourceInputDeviceId;
        pipewireData.originalDefaultInputDeviceVolume
            = averageVolume( defaultSourceNode() );

        pipewireData.originalDefaultOutputDeviceId
            = pipewireData.defaultSinkOutputDeviceId;
        pipewireData.originalDefaultOutputDeviceVolume
            = averageVolume( defaultSinkNode() );
    }

    qDebug() << "initializePipewire finished.";
}
} // namespace advsettings
