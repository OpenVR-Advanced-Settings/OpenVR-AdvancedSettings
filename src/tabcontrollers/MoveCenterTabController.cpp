#include "MoveCenterTabController.h"
#include <QQuickWindow>
#include <QtLogging>
#include <QtDebug>
#include "../overlaycontroller.h"
#include "../quaternion/quaternion.h"
#include "../settings/settings.h"
#include "../openvr/ovr_paths_wrapper.h"
#include "../openvr/ovr_system_wrapper.h"

void rotateCoordinates( double coordinates[3], double angle )
{
    if ( angle == 0 )
    {
        return;
    }
    double s = sin( angle );
    double c = cos( angle );
    double newX = coordinates[0] * c - coordinates[2] * s;
    double newZ = coordinates[0] * s + coordinates[2] * c;
    coordinates[0] = newX;
    coordinates[2] = newZ;
}

// Wraps an angle in degrees into the (-180, 180] range
float wrapDegrees( float degrees )
{
    float wrapped = std::fmod( degrees, 360.0f );
    if ( wrapped > 180.0f )
    {
        wrapped -= 360.0f;
    }
    else if ( wrapped <= -180.0f )
    {
        wrapped += 360.0f;
    }
    return wrapped;
}

// application namespace
namespace advsettings
{
void MoveCenterTabController::initStage1()
{
    reloadOffsetProfiles();
    m_lastDragUpdateTimePoint = std::chrono::steady_clock::now();
    m_lastGravityUpdateTimePoint = std::chrono::steady_clock::now();
}

void MoveCenterTabController::initStage2( OverlayController* var_parent )
{
    this->parent = var_parent;
    zeroOffsets();
}

void MoveCenterTabController::reloadOffsetProfiles()
{
    settings::loadAllObjects( m_offsetProfiles );
}

void MoveCenterTabController::saveOffsetProfiles()
{
    settings::saveAllObjects( m_offsetProfiles );
}

Q_INVOKABLE unsigned MoveCenterTabController::getOffsetProfileCount()
{
    return static_cast<unsigned int>( m_offsetProfiles.size() );
}

Q_INVOKABLE QString
    MoveCenterTabController::getOffsetProfileName( unsigned index )
{
    if ( index >= m_offsetProfiles.size() )
    {
        return QString();
    }
    else
    {
        return QString::fromStdString( m_offsetProfiles[index].profileName );
    }
}

std::string trackedDeviceSerial( int index )
{
    return ovr_system_wrapper::getStringTrackedProperty(
               index, vr::Prop_SerialNumber_String )
        .second;
}

// Display name used to pick a device in the override dialogs
QString trackedDeviceDisplayName( int index )
{
    auto name = ovr_system_wrapper::getDeviceName( index );
    // Serial keeps identical device models distinguishable.
    return QString::fromStdString( name + " (" + trackedDeviceSerial( index )
                                   + ")" );
}

// Index of the connected device with the given serial
vr::TrackedDeviceIndex_t findTrackedDeviceBySerial( const std::string& serial )
{
    if ( serial.empty() )
    {
        return vr::k_unTrackedDeviceIndexInvalid;
    }
    for ( auto index : ovr_system_wrapper::getAllConnectedDevices( true ) )
    {
        if ( trackedDeviceSerial( index ) == serial )
        {
            return static_cast<vr::TrackedDeviceIndex_t>( index );
        }
    }
    return vr::k_unTrackedDeviceIndexInvalid;
}

// Index of the connected device with the given display name
vr::TrackedDeviceIndex_t
    findTrackedDeviceByDisplayName( const QString& displayName )
{
    if ( displayName.isEmpty() )
    {
        return vr::k_unTrackedDeviceIndexInvalid;
    }
    for ( auto index : ovr_system_wrapper::getAllConnectedDevices( true ) )
    {
        if ( trackedDeviceDisplayName( index ) == displayName )
        {
            return static_cast<vr::TrackedDeviceIndex_t>( index );
        }
    }
    return vr::k_unTrackedDeviceIndexInvalid;
}

Q_INVOKABLE QStringList MoveCenterTabController::getTrackedDeviceList()
{
    QStringList devices;
    for ( auto index : ovr_system_wrapper::getAllConnectedDevices( true ) )
    {
        devices.append( trackedDeviceDisplayName( index ) );
    }
    return devices;
}

void MoveCenterTabController::addOffsetProfile( QString name )
{
    OffsetProfile* profile = nullptr;
    for ( auto& p : m_offsetProfiles )
    {
        if ( p.profileName.compare( name.toStdString() ) == 0 )
        {
            profile = &p;
            break;
        }
    }
    if ( !profile )
    {
        auto i = m_offsetProfiles.size();
        m_offsetProfiles.emplace_back();
        profile = &m_offsetProfiles[i];
    }
    profile->profileName = name.toStdString();
    profile->offsetX = m_offsetX;
    profile->offsetY = m_offsetY;
    profile->offsetZ = m_offsetZ;
    profile->rotation = m_rotation;
    saveOffsetProfiles();
    emit offsetProfilesUpdated();
}

void MoveCenterTabController::applyOffsetProfile( unsigned index )
{
    if ( index < m_offsetProfiles.size() )
    {
        auto& profile = m_offsetProfiles[index];
        m_rotation = profile.rotation;
        m_offsetX = profile.offsetX;
        m_offsetY = profile.offsetY;
        m_offsetZ = profile.offsetZ;
        emit rotationChanged( m_rotation );
        emit offsetXChanged( m_offsetX );
        emit offsetYChanged( m_offsetY );
        emit offsetZChanged( m_offsetZ );
        qInfo() << "Applying Offset Profile:" << profile.profileName
                << " X:" << m_offsetX << " Y:" << m_offsetY
                << " Z:" << m_offsetZ
                << " Rotation:" << ( static_cast<float>( m_rotation ) / 100 );
    }
}

void MoveCenterTabController::addOffset( float offset[] )
{
    m_universeCenterForReset.m[0][3] += offset[0];
    m_universeCenterForReset.m[1][3] += offset[1];
    m_universeCenterForReset.m[2][3] += offset[2];

    m_seatedCenterForReset.m[0][3] += offset[0];
    m_seatedCenterForReset.m[1][3] += offset[1];
    m_seatedCenterForReset.m[2][3] += offset[2];

    updateSpace( true );
}

void MoveCenterTabController::addCurOffsetAsCenter()
{
    float off[3] = { -m_offsetX, m_offsetY, -m_offsetZ };
    // zeroOffsets();
    resetOffsets( true );
    addOffset( off );
}

void MoveCenterTabController::deleteOffsetProfile( unsigned index )
{
    if ( index < m_offsetProfiles.size() )
    {
        auto pos = m_offsetProfiles.begin() + index;
        m_offsetProfiles.erase( pos );
        saveOffsetProfiles();
        emit offsetProfilesUpdated();
    }
}

void MoveCenterTabController::outputLogPoses()
{
    vr::TrackedDevicePose_t devicePosesStanding[vr::k_unMaxTrackedDeviceCount];

    vr::VRSystem()->GetDeviceToAbsoluteTrackingPose(
        vr::TrackingUniverseStanding,
        0.0f,
        devicePosesStanding,
        vr::k_unMaxTrackedDeviceCount );

    vr::HmdMatrix34_t hmdStanding
        = devicePosesStanding[0].mDeviceToAbsoluteTracking;

    qInfo() << "";
    qInfo() << " ____Begin Matrices Log Ouput__________";
    qInfo() << "|";
    qInfo() << "HMD POSE (standing universe)";
    outputLogHmdMatrix( hmdStanding );

    vr::TrackedDevicePose_t devicePosesSeated[vr::k_unMaxTrackedDeviceCount];

    vr::VRSystem()->GetDeviceToAbsoluteTrackingPose(
        vr::TrackingUniverseSeated,
        0.0f,
        devicePosesSeated,
        vr::k_unMaxTrackedDeviceCount );

    vr::HmdMatrix34_t hmdSeated
        = devicePosesSeated[0].mDeviceToAbsoluteTracking;

    qInfo() << "HMD POSE (seated universe)";
    outputLogHmdMatrix( hmdSeated );

    auto leftHand = vr::VRSystem()->GetTrackedDeviceIndexForControllerRole(
        vr::TrackedControllerRole_LeftHand );
    auto rightHand = vr::VRSystem()->GetTrackedDeviceIndexForControllerRole(
        vr::TrackedControllerRole_RightHand );

    vr::HmdMatrix34_t leftHandMatrix
        = devicePosesStanding[leftHand].mDeviceToAbsoluteTracking;
    vr::HmdMatrix34_t rightHandMatrix
        = devicePosesStanding[rightHand].mDeviceToAbsoluteTracking;

    qInfo() << "LEFT Hand Controller Pose (standing universe)";
    outputLogHmdMatrix( leftHandMatrix );

    qInfo() << "RIGHT Hand Controller Pose (standing universe)";
    outputLogHmdMatrix( rightHandMatrix );

    vr::HmdMatrix34_t standingZero;
    vr::VRChaperoneSetup()->GetWorkingStandingZeroPoseToRawTrackingPose(
        &standingZero );
    qInfo() << "GetWorkingStandingZeroPoseToRawTrackingPose";
    outputLogHmdMatrix( standingZero );

    vr::HmdMatrix34_t seatedZero;
    vr::VRChaperoneSetup()->GetWorkingSeatedZeroPoseToRawTrackingPose(
        &seatedZero );
    qInfo() << "GetWorkingSeatedZeroPoseToRawTrackingPose";
    outputLogHmdMatrix( seatedZero );

    vr::HmdMatrix34_t seatedZeroLive;
    vr::VRChaperoneSetup()->GetLiveSeatedZeroPoseToRawTrackingPose(
        &seatedZeroLive );
    qInfo() << "GetLiveSeatedZeroPoseToRawTrackingPose";
    outputLogHmdMatrix( seatedZeroLive );

    vr::HmdMatrix34_t seatedToStandingAbsolute
        = vr::VRSystem()->GetSeatedZeroPoseToStandingAbsoluteTrackingPose();
    qInfo() << "GetSeatedZeroPoseToStandingAbsoluteTrackingPose";
    outputLogHmdMatrix( seatedToStandingAbsolute );

    qInfo() << "m_universeCenterForReset";
    outputLogHmdMatrix( m_universeCenterForReset );

    qInfo() << "m_seatedCenterForReset";
    outputLogHmdMatrix( m_seatedCenterForReset );

    qInfo() << "|____End Matrices Log Ouput____________";
    qInfo() << "";
}

void MoveCenterTabController::outputLogHmdMatrix( vr::HmdMatrix34_t hmdMatrix )
{
    qInfo() << hmdMatrix.m[0][0] << "\t\t\t" << hmdMatrix.m[0][1] << "\t\t\t"
            << hmdMatrix.m[0][2] << "\t\t\t" << hmdMatrix.m[0][3];
    qInfo() << hmdMatrix.m[1][0] << "\t\t\t" << hmdMatrix.m[1][1] << "\t\t\t"
            << hmdMatrix.m[1][2] << "\t\t\t" << hmdMatrix.m[1][3];
    qInfo() << hmdMatrix.m[2][0] << "\t\t\t" << hmdMatrix.m[2][1] << "\t\t\t"
            << hmdMatrix.m[2][2] << "\t\t\t" << hmdMatrix.m[2][3];

    float atan2Yaw = std::atan2( hmdMatrix.m[0][2], hmdMatrix.m[2][2] );
    qInfo() << "atan2 Yaw Calculation:  " << atan2Yaw << "radians  "
            << ( ( static_cast<double>( atan2Yaw ) * k_radiansToCentidegrees )
                 / 100 )
            << "degrees";

    vr::HmdQuaternion_t hmdQuat = quaternion::fromHmdMatrix34( hmdMatrix );
    double hmdQuatYaw = quaternion::getYaw( hmdQuat );
    qInfo() << "Quaternion Yaw Calculation:  " << hmdQuatYaw << "radians  "
            << ( ( hmdQuatYaw * k_radiansToCentidegrees ) / 100 ) << "degrees";
    qInfo() << "";
}

int MoveCenterTabController::trackingUniverse() const
{
    return static_cast<int>( m_trackingUniverse );
}

void MoveCenterTabController::setTrackingUniverse( int value, bool notify )
{
    if ( m_trackingUniverse != value )
    {
        vr::VRChaperoneSetup()->HideWorkingSetPreview();
        //TODO verify
        // if ( !m_roomSetupModeDetected && value == vr::TrackingUniverseStanding )
        // {
        //     reset();
        // }

        m_trackingUniverse = value;
        if ( notify )
        {
            emit trackingUniverseChanged( m_trackingUniverse );
            qInfo() << "Tracking Universe: " << m_trackingUniverse;
        }
    }
}

float MoveCenterTabController::offsetX() const
{
    return m_offsetX;
}

void MoveCenterTabController::setOffsetX( float value, bool notify )
{
    if ( m_offsetX != value )
    {
        modOffsetX( value - m_offsetX, notify );
    }
}

float MoveCenterTabController::offsetY() const
{
    return m_offsetY;
}

void MoveCenterTabController::setOffsetY( float value, bool notify )
{
    if ( m_offsetY != value )
    {
        modOffsetY( value - m_offsetY, notify );
    }
}

float MoveCenterTabController::offsetZ() const
{
    return m_offsetZ;
}

void MoveCenterTabController::setOffsetZ( float value, bool notify )
{
    if ( m_offsetZ != value )
    {
        modOffsetZ( value - m_offsetZ, notify );
    }
}

float MoveCenterTabController::offsetRoll() const
{
    return m_roll;
}

void MoveCenterTabController::setOffsetRoll( float value, bool notify )
{
    if ( m_roll != value )
    {
        modOffsetRoll( value - m_roll, notify );
    }
}

float MoveCenterTabController::offsetPitch() const
{
    return m_pitch;
}

void MoveCenterTabController::setOffsetPitch( float value, bool notify )
{
    if ( m_pitch != value )
    {
        modOffsetPitch( value - m_pitch, notify );
    }
}

float MoveCenterTabController::offsetYaw() const
{
    return m_yaw;
}

void MoveCenterTabController::setOffsetYaw( float value, bool notify )
{
    if ( m_yaw != value )
    {
        modOffsetYaw( value - m_yaw, notify );
    }
}

int MoveCenterTabController::rotation() const
{
    return m_rotation;
}

int MoveCenterTabController::tempRotation() const
{
    return m_tempRotation;
}

void MoveCenterTabController::setRotation( int value, bool notify )
{
    if ( m_rotation != value )
    {
        if ( universeCenteredRotation() )
        {
            m_rotation = value;
            if ( notify )
            {
                emit rotationChanged( m_rotation );
            }
            return;
        }

        double angle = ( value - m_rotation ) * k_centidegreesToRadians;

        // Get hmd pose matrix. Raw poses don't include our rotation or
        // orientation, so the pivot stays right while the space is tilted.
        vr::TrackedDevicePose_t
            devicePosesForRot[vr::k_unMaxTrackedDeviceCount];
        vr::VRSystem()->GetDeviceToAbsoluteTrackingPose(
            vr::TrackingUniverseRawAndUncalibrated,
            0.0f,
            devicePosesForRot,
            vr::k_unMaxTrackedDeviceCount );

        vr::HmdMatrix34_t oldHmdPos
            = devicePosesForRot[0].mDeviceToAbsoluteTracking;

        // center must match the current universe
        const vr::HmdMatrix34_t& center
            = m_trackingUniverse == vr::TrackingUniverseSeated
                  ? m_seatedCenterForReset
                  : m_universeCenterForReset;

        // Get the hmd in un-rotated coordinates relative to the space
        // origin: along the center's axes, minus the offsets.
        vr::HmdVector3_t rawHmdXyz;
        for ( unsigned i = 0; i < 3; i++ )
        {
            rawHmdXyz.v[i] = oldHmdPos.m[i][3] - center.m[i][3];
        }
        vr::HmdVector3_t centerHmdXyz;
        utils::matMul33( centerHmdXyz, rawHmdXyz, center );
        double oldHmdXyz[3]
            = { static_cast<double>( centerHmdXyz.v[0] - m_offsetX ),
                static_cast<double>( centerHmdXyz.v[1] - m_offsetY ),
                static_cast<double>( centerHmdXyz.v[2] - m_offsetZ ) };
        double newHmdXyz[3] = { oldHmdXyz[0], oldHmdXyz[1], oldHmdXyz[2] };

        // Set newHmdXyz to have additional rotation from incoming angle change.
        rotateCoordinates( newHmdXyz, -angle );

        // find difference in x,z offset due to incoming angle change
        // (coordinates are in un-rotated axis).
        double hmdRotDiff[3]
            = { oldHmdXyz[0] - newHmdXyz[0], 0, oldHmdXyz[2] - newHmdXyz[2] };

        m_rotation = value;
        if ( notify )
        {
            emit rotationChanged( m_rotation );
        }

        // Update UI offsets.
        m_offsetX += static_cast<float>( hmdRotDiff[0] );
        m_offsetZ += static_cast<float>( hmdRotDiff[2] );
        if ( notify )
        {
            emit offsetXChanged( m_offsetX );
            emit offsetZChanged( m_offsetZ );
        }
    }
}

void MoveCenterTabController::setTempRotation( int value, bool notify )
{
    m_tempRotation = value;
    if ( notify )
    {
        emit tempRotationChanged( m_tempRotation );
    }
}

int MoveCenterTabController::snapTurnAngle() const
{
    return settings::getSetting(
        settings::IntSetting::PLAYSPACE_snapTurnAngle );
}

void MoveCenterTabController::setSnapTurnAngle( int value, bool notify )
{
    settings::setSetting( settings::IntSetting::PLAYSPACE_snapTurnAngle,
                          value );

    if ( notify )
    {
        emit snapTurnAngleChanged( value );
    }
}

int MoveCenterTabController::smoothTurnRate() const
{
    return settings::getSetting(
        settings::IntSetting::PLAYSPACE_smoothTurnRate );
}

int MoveCenterTabController::frictionPercent() const
{
    return settings::getSetting(
        settings::IntSetting::PLAYSPACE_frictionPercent );
}

void MoveCenterTabController::setSmoothTurnRate( int value, bool notify )
{
    settings::setSetting( settings::IntSetting::PLAYSPACE_smoothTurnRate,
                          value );

    if ( notify )
    {
        emit smoothTurnRateChanged( value );
    }
}

void MoveCenterTabController::setFrictionPercent( int value, bool notify )
{
    settings::setSetting( settings::IntSetting::PLAYSPACE_frictionPercent,
                          value );

    if ( notify )
    {
        emit frictionPercentChanged( value );
    }
}

bool MoveCenterTabController::moveShortcutRight() const
{
    return settings::getSetting(
        settings::BoolSetting::PLAYSPACE_moveShortcutRight );
}

void MoveCenterTabController::setMoveShortcutRight( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::PLAYSPACE_moveShortcutRight,
                          value );
    if ( notify )
    {
        emit moveShortcutRightChanged( value );
    }
}

bool MoveCenterTabController::moveShortcutLeft() const
{
    return settings::getSetting(
        settings::BoolSetting::PLAYSPACE_moveShortcutLeft );
}

void MoveCenterTabController::setMoveShortcutLeft( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::PLAYSPACE_moveShortcutLeft,
                          value );

    if ( notify )
    {
        emit moveShortcutLeftChanged( value );
    }
}

bool MoveCenterTabController::orientShortcutRight() const
{
    return settings::getSetting(
        settings::BoolSetting::PLAYSPACE_orientShortcutRight );
}

void MoveCenterTabController::setOrientShortcutRight( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::PLAYSPACE_orientShortcutRight,
                          value );

    if ( notify )
    {
        emit orientShortcutRightChanged( value );
    }
}

bool MoveCenterTabController::orientShortcutLeft() const
{
    return settings::getSetting(
        settings::BoolSetting::PLAYSPACE_orientShortcutLeft );
}

void MoveCenterTabController::setOrientShortcutLeft( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::PLAYSPACE_orientShortcutLeft,
                          value );

    if ( notify )
    {
        emit orientShortcutLeftChanged( value );
    }
}

bool MoveCenterTabController::orientShortcutCustom() const
{
    return settings::getSetting(
        settings::BoolSetting::PLAYSPACE_orientShortcutCustom );
}

void MoveCenterTabController::setOrientShortcutCustom( bool value,
                                                       bool notify )
{
    settings::setSetting( settings::BoolSetting::PLAYSPACE_orientShortcutCustom,
                          value );

    if ( notify )
    {
        emit orientShortcutCustomChanged( value );
    }
}

// Display name of a saved orient override device, only the serial is saved
QString orientDeviceDisplayName( settings::StringSetting setting )
{
    auto serial = settings::getSetting( setting );
    auto index = findTrackedDeviceBySerial( serial );
    if ( index == vr::k_unTrackedDeviceIndexInvalid )
    {
        // not connected, the name isn't known so show the serial alone
        return QString::fromStdString( serial );
    }
    return trackedDeviceDisplayName( static_cast<int>( index ) );
}

// Takes a display name from getTrackedDeviceList, empty clears the device.
// Returns false if the device isn't connected, the setting is left as is.
bool saveOrientDevice( settings::StringSetting setting,
                       const QString& displayName )
{
    std::string serial;
    if ( !displayName.isEmpty() )
    {
        auto index = findTrackedDeviceByDisplayName( displayName );
        if ( index == vr::k_unTrackedDeviceIndexInvalid )
        {
            qWarning() << "Orient override device not connected:"
                       << displayName;
            return false;
        }
        serial = trackedDeviceSerial( static_cast<int>( index ) );
    }
    settings::setSetting( setting, serial );
    return true;
}

QString MoveCenterTabController::leftOrientDevice() const
{
    return orientDeviceDisplayName(
        settings::StringSetting::PLAYSPACE_leftOrientDevice );
}

void MoveCenterTabController::setLeftOrientDevice( QString value, bool notify )
{
    if ( !saveOrientDevice( settings::StringSetting::PLAYSPACE_leftOrientDevice,
                            value ) )
    {
        return;
    }
    // follow the new device if the left orient is held
    if ( m_activeOrientSource == OrientSource::LeftHand )
    {
        setActiveOrientSource( OrientSource::LeftHand );
    }

    if ( notify )
    {
        emit leftOrientDeviceChanged( value );
    }
}

QString MoveCenterTabController::rightOrientDevice() const
{
    return orientDeviceDisplayName(
        settings::StringSetting::PLAYSPACE_rightOrientDevice );
}

void MoveCenterTabController::setRightOrientDevice( QString value,
                                                    bool notify )
{
    if ( !saveOrientDevice(
             settings::StringSetting::PLAYSPACE_rightOrientDevice, value ) )
    {
        return;
    }
    // follow the new device if the right orient is held
    if ( m_activeOrientSource == OrientSource::RightHand )
    {
        setActiveOrientSource( OrientSource::RightHand );
    }

    if ( notify )
    {
        emit rightOrientDeviceChanged( value );
    }
}

QString MoveCenterTabController::customOrientDevice() const
{
    return orientDeviceDisplayName(
        settings::StringSetting::PLAYSPACE_customOrientDevice );
}

void MoveCenterTabController::setCustomOrientDevice( QString value,
                                                     bool notify )
{
    if ( !saveOrientDevice(
             settings::StringSetting::PLAYSPACE_customOrientDevice, value ) )
    {
        return;
    }
    // follow the new device if the custom orient is held
    if ( m_activeOrientSource == OrientSource::Custom )
    {
        setActiveOrientSource( OrientSource::Custom );
    }

    if ( notify )
    {
        emit customOrientDeviceChanged( value );
    }
}

bool MoveCenterTabController::turnBindLeft() const
{
    return settings::getSetting(
        settings::BoolSetting::PLAYSPACE_turnBindLeft );
}

void MoveCenterTabController::setTurnBindLeft( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::PLAYSPACE_turnBindLeft,
                          value );

    if ( notify )
    {
        emit turnBindLeftChanged( value );
    }
}

bool MoveCenterTabController::turnBindRight() const
{
    return settings::getSetting(
        settings::BoolSetting::PLAYSPACE_turnBindRight );
}

void MoveCenterTabController::setTurnBindRight( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::PLAYSPACE_turnBindRight,
                          value );
    if ( notify )
    {
        emit turnBindRightChanged( value );
    }
}

bool MoveCenterTabController::dragBounds() const
{
    return settings::getSetting( settings::BoolSetting::PLAYSPACE_dragBounds );
}

void MoveCenterTabController::setDragBounds( bool value, bool notify )
{
    // detect deactivate
    if ( dragBounds() && !value )
    {
        // set force bounds back to default on deactivate
        vr::VRChaperone()->ForceBoundsVisible(
            parent->m_chaperoneTabController.forceBounds() );
    }

    settings::setSetting( settings::BoolSetting::PLAYSPACE_dragBounds, value );

    if ( notify )
    {
        emit dragBoundsChanged( value );
    }
}

bool MoveCenterTabController::turnBounds() const
{
    return settings::getSetting( settings::BoolSetting::PLAYSPACE_turnBounds );
}

void MoveCenterTabController::setTurnBounds( bool value, bool notify )
{
    // detect deactivate
    if ( turnBounds() && !value )
    {
        // set force bounds back to default on deactivate
        vr::VRChaperone()->ForceBoundsVisible(
            parent->m_chaperoneTabController.forceBounds() );
    }

    settings::setSetting( settings::BoolSetting::PLAYSPACE_turnBounds, value );

    if ( notify )
    {
        emit turnBoundsChanged( value );
    }
}

int MoveCenterTabController::dragComfortFactor() const
{
    return settings::getSetting(
        settings::IntSetting::PLAYSPACE_dragComfortFactor );
}

void MoveCenterTabController::setDragComfortFactor( int value, bool notify )
{
    settings::setSetting( settings::IntSetting::PLAYSPACE_dragComfortFactor,
                          value );

    if ( notify )
    {
        emit dragComfortFactorChanged( value );
    }
}

int MoveCenterTabController::turnComfortFactor() const
{
    return settings::getSetting(
        settings::IntSetting::PLAYSPACE_turnComfortFactor );
}

void MoveCenterTabController::setTurnComfortFactor( int value, bool notify )
{
    settings::setSetting( settings::IntSetting::PLAYSPACE_turnComfortFactor,
                          value );

    if ( notify )
    {
        emit turnComfortFactorChanged( value );
    }
}

bool MoveCenterTabController::heightToggle() const
{
    return m_heightToggle;
}

void MoveCenterTabController::setHeightToggle( bool value, bool notify )
{
    // detect new activate
    if ( !m_heightToggle && value )
    {
        // Don't move bump around on y axis if gravity is active
        if ( !m_gravityActive )
        {
            m_offsetY += heightToggleOffset();
            emit offsetYChanged( m_offsetY );
        }
        m_gravityFloor = heightToggleOffset();
    }
    // detect new deactivate
    else if ( m_heightToggle && !value )
    {
        // Don't move bump around on y axis if gravity is active
        if ( !m_gravityActive )
        {
            m_offsetY -= heightToggleOffset();
            emit offsetYChanged( m_offsetY );
        }
        m_gravityFloor = 0.0f;
    }

    m_heightToggle = value;
    if ( notify )
    {
        emit heightToggleChanged( m_heightToggle );
    }
}

float MoveCenterTabController::heightToggleOffset() const
{
    return static_cast<float>( settings::getSetting(
        settings::DoubleSetting::PLAYSPACE_heightToggleOffset ) );
}

void MoveCenterTabController::setHeightToggleOffset( float value, bool notify )
{
    settings::setSetting( settings::DoubleSetting::PLAYSPACE_heightToggleOffset,
                          static_cast<double>( value ) );

    if ( notify )
    {
        emit heightToggleOffsetChanged( value );
    }
}

float MoveCenterTabController::gravityStrength() const
{
    return static_cast<float>( settings::getSetting(
        settings::DoubleSetting::PLAYSPACE_gravityStrength ) );
}

void MoveCenterTabController::setGravityStrength( float value, bool notify )
{
    settings::setSetting( settings::DoubleSetting::PLAYSPACE_gravityStrength,
                          static_cast<double>( value ) );
    if ( notify )
    {
        emit gravityStrengthChanged( value );
    }
    m_lastGravityUpdateTimePoint = std::chrono::steady_clock::now();
}

float MoveCenterTabController::flingStrength() const
{
    return static_cast<float>( settings::getSetting(
        settings::DoubleSetting::PLAYSPACE_flingStrength ) );
}

void MoveCenterTabController::setFlingStrength( float value, bool notify )
{
    settings::setSetting( settings::DoubleSetting::PLAYSPACE_flingStrength,
                          static_cast<double>( value ) );

    if ( notify )
    {
        emit flingStrengthChanged( value );
    }
}

float MoveCenterTabController::dragMult() const
{
    return static_cast<float>(
        settings::getSetting( settings::DoubleSetting::PLAYSPACE_dragMult ) );
}

void MoveCenterTabController::setDragMult( float value, bool notify )
{
    double valuesubmit = static_cast<double>( value );
    if ( value > 20.0f )
    {
        valuesubmit = 20.0;
    }
    settings::setSetting( settings::DoubleSetting::PLAYSPACE_dragMult,
                          static_cast<double>( valuesubmit ) );

    if ( notify )
    {
        emit dragMultChanged( value );
    }
}

bool MoveCenterTabController::gravityActive() const
{
    return m_gravityActive;
}

void MoveCenterTabController::setGravityActive( bool value, bool notify )
{
    // skip if there's no change
    if ( m_gravityActive == value )
    {
        return;
    }

    // detect new activate
    if ( !m_gravityActive && value )
    {
        // zero out velocity if we aren't saving previous momentum
        if ( !momentumSave() )
        {
            m_velocity[0] = 0.0;
            m_velocity[1] = 0.0;
            m_velocity[2] = 0.0;
        }
        // make sure our time slice calculation doesn't use a slice from the
        // previous activation of gravity
        m_lastGravityUpdateTimePoint = std::chrono::steady_clock::now();
    }
    m_gravityActive = value;
    if ( notify )
    {
        emit gravityActiveChanged( m_gravityActive );
    }
}

bool MoveCenterTabController::momentumSave() const
{
    return settings::getSetting(
        settings::BoolSetting::PLAYSPACE_momentumSave );
}

void MoveCenterTabController::setMomentumSave( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::PLAYSPACE_momentumSave,
                          value );

    if ( notify )
    {
        emit momentumSaveChanged( value );
    }
}

bool MoveCenterTabController::lockXToggle() const
{
    return settings::getSetting( settings::BoolSetting::PLAYSPACE_lockXToggle );
}

void MoveCenterTabController::setLockX( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::PLAYSPACE_lockXToggle, value );

    if ( notify )
    {
        emit requireLockXChanged( value );
    }
}

bool MoveCenterTabController::lockYToggle() const
{
    return settings::getSetting( settings::BoolSetting::PLAYSPACE_lockYToggle );
}

void MoveCenterTabController::setLockY( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::PLAYSPACE_lockYToggle, value );
    if ( notify )
    {
        emit requireLockYChanged( value );
    }
}

bool MoveCenterTabController::lockZToggle() const
{
    return settings::getSetting( settings::BoolSetting::PLAYSPACE_lockZToggle );
}

void MoveCenterTabController::setLockZ( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::PLAYSPACE_lockZToggle, value );
    if ( notify )
    {
        emit requireLockZChanged( value );
    }
}

bool MoveCenterTabController::lockRollToggle() const
{
    return settings::getSetting(
        settings::BoolSetting::PLAYSPACE_lockRollToggle );
}

void MoveCenterTabController::setLockRoll( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::PLAYSPACE_lockRollToggle,
                          value );
    if ( notify )
    {
        emit requireLockRollChanged( value );
    }
}

bool MoveCenterTabController::lockPitchToggle() const
{
    return settings::getSetting(
        settings::BoolSetting::PLAYSPACE_lockPitchToggle );
}

void MoveCenterTabController::setLockPitch( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::PLAYSPACE_lockPitchToggle,
                          value );
    if ( notify )
    {
        emit requireLockPitchChanged( value );
    }
}

bool MoveCenterTabController::lockYawToggle() const
{
    return settings::getSetting(
        settings::BoolSetting::PLAYSPACE_lockYawToggle );
}

void MoveCenterTabController::setLockYaw( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::PLAYSPACE_lockYawToggle,
                          value );
    if ( notify )
    {
        emit requireLockYawChanged( value );
    }
}

bool MoveCenterTabController::showLogMatricesButton() const
{
    return settings::getSetting(
        settings::BoolSetting::PLAYSPACE_showLogMatricesButton );
}

void MoveCenterTabController::setShowLogMatricesButton( bool value,
                                                        bool notify )
{
    settings::setSetting(
        settings::BoolSetting::PLAYSPACE_showLogMatricesButton, value );
    if ( notify )
    {
        emit showLogMatricesButtonChanged( value );
    }
}

bool MoveCenterTabController::universeCenteredRotation() const
{
    return settings::getSetting(
        settings::BoolSetting::PLAYSPACE_universeCenteredRotation );
}

void MoveCenterTabController::setUniverseCenteredRotation( bool value,
                                                           bool notify )
{
    settings::setSetting(
        settings::BoolSetting::PLAYSPACE_universeCenteredRotation, value );

    if ( notify )
    {
        emit universeCenteredRotationChanged( value );
    }
}

bool MoveCenterTabController::isInitComplete() const
{
    return m_initComplete;
}

void MoveCenterTabController::modOffsetX( float value, bool notify )
{
    if ( !lockXToggle() )
    {
        m_offsetX += value;
        if ( notify )
        {
            emit offsetXChanged( m_offsetX );
        }
    }
}

void MoveCenterTabController::modOffsetY( float value, bool notify )
{
    if ( !lockYToggle() )
    {
        m_offsetY += value;
        if ( notify )
        {
            emit offsetYChanged( m_offsetY );
        }
    }
}

void MoveCenterTabController::modOffsetZ( float value, bool notify )
{
    if ( !lockZToggle() )
    {
        m_offsetZ += value;
        if ( notify )
        {
            emit offsetZChanged( m_offsetZ );
        }
    }
}

void MoveCenterTabController::modOffsetRoll( float value, bool notify )
{
    if ( !lockRollToggle() )
    {
        m_roll = wrapDegrees( m_roll + value );
        if ( notify )
        {
            emit offsetRollChanged( m_roll );
        }
    }
}

void MoveCenterTabController::modOffsetPitch( float value, bool notify )
{
    if ( !lockPitchToggle() )
    {
        m_pitch = wrapDegrees( m_pitch + value );
        if ( notify )
        {
            emit offsetPitchChanged( m_pitch );
        }
    }
}

void MoveCenterTabController::modOffsetYaw( float value, bool notify )
{
    if ( !lockYawToggle() )
    {
        m_yaw = wrapDegrees( m_yaw + value );
        if ( notify )
        {
            emit offsetYawChanged( m_yaw );
        }
    }
}

void MoveCenterTabController::shutdown()
{
    vr::VRChaperoneSetup()->RevertWorkingCopy();
}

void MoveCenterTabController::incomingZeroReset()
{
    // Calibration state is ultimately no longer a safety issue per discussions
    // with valve (the warnings/error's dont' mean anything for out context)
    // However It does appear to effect the recenter method (potentially other
    // aspects) IN mixed tracking environments I get this issue, the check if
    // there is an error and apply autosaved profile is hopefully a workaround

    //auto calState = vr::VRChaperone()->GetCalibrationState();
    //LOG( INFO ) << "Calibration State on Recenter is: " << calState;

    //TODO 8/3/2026 SteamFrame May Need special handling, will discuss With Valve currently
    //reset zero pose seems to move floor level as well as our changes, requiring 2 resets to set at correct level
    //or we could potentially not apply our offset during this process
    float offset[3] = { 0, 0, 0 };
    offset[1] = -m_offsetY;
    //TODO set universe center and seated recenter as 0 for this part
    vr::VRChaperoneSetup()->RevertWorkingCopy();
    vr::VRChaperoneSetup()->GetWorkingStandingZeroPoseToRawTrackingPose(
        &m_universeCenterForReset );
    vr::VRChaperoneSetup()->GetWorkingSeatedZeroPoseToRawTrackingPose(
        &m_seatedCenterForReset );
    addOffset(offset);
    resetOffsets(true);
    //reset();
    return;
}

//TODO 9/4/26 This needs to be looked at This moves the chaperone, and seems to do same thing as
//zerooffsets....
void MoveCenterTabController::reset()
{
    // DO NOT attempt to apply autosaved profile on reset, as it is triggered by
    // the apply chaperone profile Side effects are bad!
    //auto calState = vr::VRChaperone()->GetCalibrationState();
    //LOG( INFO ) << "Calibration State on Reset is: " << calState;

    if ( !m_chaperoneBasisAcquired )
    {
        qWarning() << "WARNING: Attempted reset offsets before chaperone "
                      "basis is acquired!";
        return;
    }
    m_heightToggle = false;
    emit heightToggleChanged( m_heightToggle );
    m_oldOffsetX = 0.0f;
    m_oldOffsetY = 0.0f;
    m_oldOffsetZ = 0.0f;
    m_oldRoll = 0.0f;
    m_oldPitch = 0.0f;
    m_oldYaw = 0.0f;
    m_oldRotation = 0;
    m_offsetX = 0.0f;
    m_offsetY = 0.0f;
    m_offsetZ = 0.0f;
    m_roll = 0.0f;
    m_pitch = 0.0f;
    m_yaw = 0.0f;
    m_rotation = 0;
    m_lastControllerPosition[0] = 0.0f;
    m_lastControllerPosition[1] = 0.0f;
    m_lastControllerPosition[2] = 0.0f;
    m_lastMoveHand = vr::TrackedControllerRole_Invalid;
    m_lastRotateHand = vr::TrackedControllerRole_Invalid;

    // Option 1: Does not save
    updateSpace( true );
    updateChaperoneResetData();

    // Option 2: on reset will recenter play area
    // applyChaperoneResetData();

    // For Center Marker
    // Needs to happen after apply chaperone
    if ( parent->m_chaperoneTabController.m_centerMarkerOverlayNeedsUpdate )
    {
        m_offsetmatrix = utils::k_forwardUpMatrix;
        if ( m_trackingUniverse == vr::TrackingUniverseSeated )
        {
            vr::HmdMatrix34_t temp;
            // This is not the floor it should be ~ chair height... this
            // seems to be intended behaviour from openvr
            vr::VRChaperoneSetup()->GetWorkingSeatedZeroPoseToRawTrackingPose(
                &temp );
            m_offsetmatrix.m[1][3] = temp.m[1][3];
            // TODO check orientation
        }
        else
        {
            m_offsetmatrix.m[1][3] = 0;
        }
        parent->m_chaperoneTabController.updateCenterMarkerOverlay(
            &m_offsetmatrix );
    }

    emit offsetXChanged( m_offsetX );
    emit offsetYChanged( m_offsetY );
    emit offsetZChanged( m_offsetZ );
    emit offsetRollChanged( m_roll );
    emit offsetPitchChanged( m_pitch );
    emit offsetYawChanged( m_yaw );
    emit rotationChanged( m_rotation );
}

//TODO This needs to be renamed, it's mainly for initilization reasons
void MoveCenterTabController::zeroOffsets()
{
    // first we'll check if we're outside the max commit distance

    vr::HmdMatrix34_t currentCenter;
    vr::VRChaperoneSetup()->GetWorkingStandingZeroPoseToRawTrackingPose(
        &currentCenter );
    double currentCenterYaw = static_cast<double>(
        std::atan2( currentCenter.m[0][2], currentCenter.m[2][2] ) );
    double currentCenterXyz[3]
        = { static_cast<double>( currentCenter.m[0][3] ),
            static_cast<double>( currentCenter.m[1][3] ),
            static_cast<double>( currentCenter.m[2][3] ) };
    // unrotate to get raw values of xyz
    rotateCoordinates( currentCenterXyz,
                       currentCenterYaw
                           - ( m_rotation * k_centidegreesToRadians ) );
    if ( abs( currentCenterXyz[0] ) > k_maxOpenvrCommitOffset )
    {
        qInfo() << "Attempted Zero Offsets out of commit bounds ( X: "
                << currentCenterXyz[0] << " )";
        qInfo() << "GetWorkingStandingZeroPoseToRawTrackingPose";
        outputLogHmdMatrix( currentCenter );
        // if reset happens before init is complete we set the universe
        // center to the raw tracking zero point
        reset();
        if ( !m_chaperoneBasisAcquired )
        {
            qWarning() << "<[!]><[!]>EXECUTED RESET BEFORE BASIS "
                          "ACQUIRED<[!]><[!]> "
                          "Setting universe center to raw tracking zero point.";
        }
        else
        {
            qInfo() << "-Resetting offsets-";
        }
    }
    else if ( abs( currentCenterXyz[1] ) > k_maxOpenvrCommitOffset )
    {
        qInfo() << "Attempted Zero Offsets out of commit bounds ( Y: "
                << currentCenterXyz[1] << " )";
        qInfo() << "GetWorkingStandingZeroPoseToRawTrackingPose";
        outputLogHmdMatrix( currentCenter );
        // if reset happens before init is complete we set the universe
        // center to the raw tracking zero point
        reset();
        if ( !m_chaperoneBasisAcquired )
        {
            qWarning() << "<[!]><[!]>EXECUTED RESET BEFORE BASIS "
                          "ACQUIRED<[!]><[!]> "
                          "Setting universe center to raw tracking zero point.";
        }
        else
        {
            qInfo() << "-Resetting offsets-";
        }
    }
    else if ( abs( currentCenterXyz[2] ) > k_maxOpenvrCommitOffset )
    {
        qInfo() << "Attempted Zero Offsets out of commit bounds ( Z: "
                << currentCenterXyz[2] << " )";
        qInfo() << "GetWorkingStandingZeroPoseToRawTrackingPose";
        outputLogHmdMatrix( currentCenter );
        // if reset happens before init is complete we set the universe
        // center to the raw tracking zero point
        reset();
        if ( !m_chaperoneBasisAcquired )
        {
            qWarning() << "<[!]><[!]>EXECUTED RESET BEFORE BASIS "
                          "ACQUIRED<[!]><[!]> "
                          "Setting universe center to raw tracking zero point.";
        }
        else
        {
            qInfo() << "-Resetting offsets-";
        }
    }
    m_oldOffsetX = 0.0f;
    m_oldOffsetY = 0.0f;
    m_oldOffsetZ = 0.0f;
    m_oldRoll = 0.0f;
    m_oldPitch = 0.0f;
    m_oldYaw = 0.0f;
    m_oldRotation = 0;
    m_offsetX = 0.0f;
    m_offsetY = 0.0f;
    m_offsetZ = 0.0f;
    m_roll = 0.0f;
    m_pitch = 0.0f;
    m_yaw = 0.0f;
    m_rotation = 0;
    emit offsetXChanged( m_offsetX );
    emit offsetYChanged( m_offsetY );
    emit offsetZChanged( m_offsetZ );
    emit offsetRollChanged( m_roll );
    emit offsetPitchChanged( m_pitch );
    emit offsetYawChanged( m_yaw );
    emit rotationChanged( m_rotation );
    updateChaperoneResetData();
    m_pendingZeroOffsets = false;
    if ( !m_chaperoneBasisAcquired )
    {
        //TODO 8/3/2026, leaving this as is currently, Due to unreliable chaperone state information in current SteamVR versions
        //this initilization can cause issues.
        //m_initComplete = true;
        //parent->m_chaperoneTabController.createNewAutosaveProfile();
        if ( !m_initComplete )
        {
            setTrackingUniverse( vr::VRCompositor()->GetTrackingSpace() );
            //if ( parent->isPreviousShutdownSafe() )
            //{
                auto calState = vr::VRChaperone()->GetCalibrationState();
                if ( calState != 200 )
                {
                    // all init complete, safe to autosave chaperone profile
                    parent->m_chaperoneTabController.createNewAutosaveProfile();
                    m_initComplete = true;
                    m_chaperoneBasisAcquired = true;
                    qInfo() << "Chaperone Initilization Complete, Space Drag Now Enabled";
                }
            //}
            // else
            // {
            //     // shutdown was unsafe last session!
            //     LOG( WARNING ) << "DETECTED UNSAFE SHUTDOWN FROM LAST SESSION";
            //     m_initComplete = false;
            //     if ( !parent->crashRecoveryDisabled() )
            //     {
            //         parent->m_chaperoneTabController.applyAutosavedProfile();
            //         LOG( INFO ) << "Applying last good chaperone "
            //                        "profile autosave";
            //     }
            // }
            // // Now mark previous shutdown as unsafe in case we crash
            // // some time during this session. Previous shutdown will be
            // // marked as being safe once more just before our app shuts
            // // down properly.
            // parent->setPreviousShutdownSafe( false );
        }
        m_pendingZeroOffsets = true;
    }
    if ( m_roomSetupModeDetected )
    {
        qInfo() << "room setup EXIT detected";
        m_roomSetupModeDetected = false;
    }

    //LOG( INFO ) << "SUCCESS: Chaperone Data Updated and Offsets zeroed out";
}

void MoveCenterTabController::sendSeatedRecenter()
{
    vr::VRChaperone()->ResetZeroPose( vr::TrackingUniverseSeated );
    vr::VRChaperone()->ResetZeroPose( vr::TrackingUniverseStanding );
}

double MoveCenterTabController::getHmdYawTotal()
{
    return m_hmdYawTotal;
}

void MoveCenterTabController::resetHmdYawTotal()
{
    m_hmdYawTotal = 0.0;
    m_hmdYawOld = 0.0;
    m_hmdYawTurnCount = 0;
}

void MoveCenterTabController::clampVelocity( double* velocity )
{
    for ( int i = 0; i < 3; i++ )
    {
        // too fast! clamp to terminal velocity while preserving +/- sign
        if ( std::abs( velocity[i] ) >= k_terminalVelocity_mps )
        {
            velocity[i] = copysign( k_terminalVelocity_mps, velocity[i] );
        }
    }
}

void MoveCenterTabController::updateChaperoneResetData()
{
    //auto cstate = vr::VRChaperone()->GetCalibrationState();
    //TODO 8/3/26 calibration state is unreliable at best.
    // if ( false)//cstate > 199 )
    // {
    //     LOG( WARNING ) << "Chaperone Calibration State is error: " << cstate
    //                    << " While Trying to Update Reset Data";
    // }
    // else
    //{
        vr::VRChaperoneSetup()->CommitWorkingCopy(
            vr::EChaperoneConfigFile_Live );
        vr::VRChaperoneSetup()->RevertWorkingCopy();
    //}
    unsigned currentQuadCount = 0;
    vr::VRChaperoneSetup()->GetWorkingCollisionBoundsInfo( nullptr,
                                                           &currentQuadCount );
    m_collisionBoundsForReset = new vr::HmdQuad_t[currentQuadCount];
    // m_collisionBoundsForOffset = new vr::HmdQuad_t[currentQuadCount];
    m_collisionBoundsCountForReset = currentQuadCount;
    vr::VRChaperoneSetup()->GetWorkingCollisionBoundsInfo(
        m_collisionBoundsForReset, &currentQuadCount );

    vr::VRChaperoneSetup()->GetWorkingStandingZeroPoseToRawTrackingPose(
        &m_universeCenterForReset );
    vr::VRChaperoneSetup()->GetWorkingSeatedZeroPoseToRawTrackingPose(
        &m_seatedCenterForReset );

    // updateCollisionBoundsForOffset();
    parent->m_chaperoneTabController.updateHeight( getBoundsBasisMaxY() );

    //    unsigned checkQuadCount = 0;
    //    vr::VRChaperoneSetup()->GetWorkingCollisionBoundsInfo( nullptr,
    //                                                           &checkQuadCount
    //                                                           );
    if ( currentQuadCount > 0 )
    {
        parent->chaperoneUtils().loadChaperoneData( false );
    }
}

void MoveCenterTabController::applyChaperoneResetData()
{
    if ( m_collisionBoundsCountForReset > 0 )
    {
        vr::VRChaperoneSetup()->SetWorkingCollisionBoundsInfo(
            m_collisionBoundsForReset, m_collisionBoundsCountForReset );
    }
    // zeroOffsets();
    // These commands set play area as centered which is un-desirable
    //  vr::VRChaperoneSetup()->SetWorkingStandingZeroPoseToRawTrackingPose(
    //      &m_universeCenterForReset );
    //  vr::VRChaperoneSetup()->SetWorkingSeatedZeroPoseToRawTrackingPose(
    //     &m_seatedCenterForReset );

    vr::VRChaperoneSetup()->CommitWorkingCopy( vr::EChaperoneConfigFile_Live );

    unsigned checkQuadCount = 0;
    vr::VRChaperoneSetup()->GetWorkingCollisionBoundsInfo( nullptr,
                                                           &checkQuadCount );
    if ( checkQuadCount > 0 )
    {
        parent->chaperoneUtils().loadChaperoneData( false );
    }
}

void MoveCenterTabController::setBoundsBasisHeight( float newHeight )
{
    if ( m_collisionBoundsCountForReset > 0 )
    {
        for ( unsigned b = 0; b < m_collisionBoundsCountForReset; b++ )
        {
            m_collisionBoundsForReset[b].vCorners[0].v[1] = 0.0;
            m_collisionBoundsForReset[b].vCorners[1].v[1] = newHeight;
            m_collisionBoundsForReset[b].vCorners[2].v[1] = newHeight;
            m_collisionBoundsForReset[b].vCorners[3].v[1] = 0.0;
        }

        // updateCollisionBoundsForOffset();
        updateSpace( true );
    }
}

float MoveCenterTabController::getBoundsBasisMaxY()
{
    float result = FP_NAN;
    if ( m_collisionBoundsCountForReset > 0 )
    {
        for ( unsigned b = 0; b < m_collisionBoundsCountForReset; b++ )
        {
            int ci;
            if ( m_collisionBoundsForReset[b].vCorners[1].v[1]
                 >= m_collisionBoundsForReset[b].vCorners[2].v[1] )
            {
                ci = 1;
            }
            else
            {
                ci = 2;
            }
            if ( std::isnan( result )
                 || result < m_collisionBoundsForReset[b].vCorners[ci].v[1] )
            {
                result = m_collisionBoundsForReset[b].vCorners[ci].v[1];
            }
        }
    }
    return result;
}

// START of drag bindings:

void MoveCenterTabController::leftHandSpaceDrag( bool leftHandDragActive )
{
    if ( !moveShortcutLeft() )
    {
        return;
    }
    // cancel if other hand is active in override
    if ( !m_overrideRightHandDragPressed )
    {
        // detect new press
        if ( leftHandDragActive && !m_leftHandDragPressed )
        {
            m_activeDragHand = vr::TrackedControllerRole_LeftHand;
        }
        // detect new release
        else if ( !leftHandDragActive && m_leftHandDragPressed )
        {
            // check overrides
            // pass back to right hand?
            if ( m_overrideRightHandDragPressed )
            {
                m_activeDragHand = vr::TrackedControllerRole_RightHand;
            }
            // otherwise check right hand for activated swap drag
            if ( m_swapDragToRightHandActivated )
            {
                m_activeDragHand = vr::TrackedControllerRole_RightHand;
            }
            // override of left hand still active?
            else if ( m_overrideLeftHandDragPressed )
            {
                m_activeDragHand = vr::TrackedControllerRole_LeftHand;
            }
            // swap activation of left hand still active?
            else if ( m_swapDragToLeftHandActivated )
            {
                m_activeDragHand = vr::TrackedControllerRole_LeftHand;
            }
            // check non-override right hand action
            if ( m_rightHandDragPressed )
            {
                m_activeDragHand = vr::TrackedControllerRole_RightHand;
            }
            // nothing else is pressed, deactivate drag
            else
            {
                m_activeDragHand = vr::TrackedControllerRole_Invalid;
            }
        }
    }
    m_leftHandDragPressed = leftHandDragActive;
}

void MoveCenterTabController::rightHandSpaceDrag( bool rightHandDragActive )
{
    if ( !moveShortcutRight() )
    {
        return;
    }
    // cancel if other hand is active in override
    if ( !m_overrideLeftHandDragPressed )
    {
        // detect new press
        if ( rightHandDragActive && !m_rightHandDragPressed )
        {
            m_activeDragHand = vr::TrackedControllerRole_RightHand;
        }
        // detect new release
        else if ( !rightHandDragActive && m_rightHandDragPressed )
        {
            // check overrides
            // pass back to left hand?
            if ( m_overrideLeftHandDragPressed )
            {
                m_activeDragHand = vr::TrackedControllerRole_LeftHand;
            }
            // otherwise check left hand for activated swap drag
            if ( m_swapDragToLeftHandActivated )
            {
                m_activeDragHand = vr::TrackedControllerRole_LeftHand;
            }
            // override of right hand still active?
            else if ( m_overrideRightHandDragPressed )
            {
                m_activeDragHand = vr::TrackedControllerRole_RightHand;
            }
            // swap activation of right hand still active?
            else if ( m_swapDragToRightHandActivated )
            {
                m_activeDragHand = vr::TrackedControllerRole_RightHand;
            }
            // check non-override left hand action
            if ( m_leftHandDragPressed )
            {
                m_activeDragHand = vr::TrackedControllerRole_LeftHand;
            }
            // nothing else is pressed, deactivate drag
            else
            {
                m_activeDragHand = vr::TrackedControllerRole_Invalid;
            }
        }
    }
    m_rightHandDragPressed = rightHandDragActive;
}

void MoveCenterTabController::optionalOverrideLeftHandSpaceDrag(
    bool overrideLeftHandDragActive )
{
    if ( !moveShortcutLeft() )
    {
        return;
    }
    // detect new press
    if ( overrideLeftHandDragActive && !m_overrideLeftHandDragPressed )
    {
        m_activeDragHand = vr::TrackedControllerRole_LeftHand;
        // stop any active rotate because we're in override mode
        m_activeTurnHand = vr::TrackedControllerRole_Invalid;
    }
    // detect new release
    else if ( !overrideLeftHandDragActive && m_overrideLeftHandDragPressed )
    {
        // check if we should pass back to other hand
        // give priority to override action
        if ( m_overrideRightHandDragPressed )
        {
            m_activeDragHand = vr::TrackedControllerRole_RightHand;
        }
        // otherwise check right hand for activated swap drag
        if ( m_swapDragToRightHandActivated )
        {
            m_activeDragHand = vr::TrackedControllerRole_RightHand;
        }
        // otherwise check normal action
        else if ( m_rightHandDragPressed )
        {
            m_activeDragHand = vr::TrackedControllerRole_RightHand;
        }
        // swap activation of left hand still active?
        else if ( m_swapDragToLeftHandActivated )
        {
            m_activeDragHand = vr::TrackedControllerRole_LeftHand;
        }
        // check if we should fall back to non-override left hand
        else if ( m_leftHandDragPressed )
        {
            m_activeDragHand = vr::TrackedControllerRole_LeftHand;
        }
        // nothing else is pressed, deactivate drag
        else
        {
            m_activeDragHand = vr::TrackedControllerRole_Invalid;
        }
    }
    m_overrideLeftHandDragPressed = overrideLeftHandDragActive;
}

void MoveCenterTabController::optionalOverrideRightHandSpaceDrag(
    bool overrideRightHandDragActive )
{
    if ( !moveShortcutRight() )
    {
        return;
    }
    // detect new press
    if ( overrideRightHandDragActive && !m_overrideRightHandDragPressed )
    {
        m_activeDragHand = vr::TrackedControllerRole_RightHand;
        // stop any active rotate because we're in override mode
        m_activeTurnHand = vr::TrackedControllerRole_Invalid;
    }
    // detect new release
    else if ( !overrideRightHandDragActive && m_overrideRightHandDragPressed )
    {
        // check if we should pass back to other hand
        // give priority to override action
        if ( m_overrideLeftHandDragPressed )
        {
            m_activeDragHand = vr::TrackedControllerRole_LeftHand;
        }
        // otherwise check left hand for activated swap drag
        if ( m_swapDragToLeftHandActivated )
        {
            m_activeDragHand = vr::TrackedControllerRole_LeftHand;
        }
        // otherwise check normal action
        else if ( m_leftHandDragPressed )
        {
            m_activeDragHand = vr::TrackedControllerRole_LeftHand;
        }
        // swap activation of right hand still active?
        else if ( m_swapDragToRightHandActivated )
        {
            m_activeDragHand = vr::TrackedControllerRole_RightHand;
        }
        // check if we should fall back to non-override right hand
        else if ( m_rightHandDragPressed )
        {
            m_activeDragHand = vr::TrackedControllerRole_RightHand;
        }
        // nothing else is pressed, deactivate drag
        else
        {
            m_activeDragHand = vr::TrackedControllerRole_Invalid;
        }
    }
    m_overrideRightHandDragPressed = overrideRightHandDragActive;
}

void MoveCenterTabController::swapSpaceDragToLeftHandOverride(
    bool swapDragToLeftHand )
{
    if ( !moveShortcutLeft() )
    {
        return;
    }
    // detect new press
    if ( swapDragToLeftHand && !m_swapDragToLeftHandPressed )
    {
        // check for active right hand drag to swap from
        if ( m_activeDragHand == vr::TrackedControllerRole_RightHand )
        {
            m_activeDragHand = vr::TrackedControllerRole_LeftHand;
            // stop any active rotate because we're in override mode
            m_activeTurnHand = vr::TrackedControllerRole_Invalid;
            // set this hand's swap action to successfully activated for
            // tracking if we should pass the drag back if another hand is
            // released
            m_swapDragToLeftHandActivated = true;
        }
    }
    // detect new release
    else if ( !swapDragToLeftHand && m_swapDragToLeftHandPressed )
    {
        // check if the left hand swap had even activated
        if ( m_swapDragToLeftHandActivated
             && m_activeDragHand == vr::TrackedControllerRole_LeftHand )
        {
            // check if we should pass back to other hand
            // give priority to override action
            if ( m_overrideRightHandDragPressed )
            {
                m_activeDragHand = vr::TrackedControllerRole_RightHand;
            }
            // otherwise check if other hand's swap drag was active
            else if ( m_swapDragToRightHandActivated )
            {
                m_activeDragHand = vr::TrackedControllerRole_RightHand;
            }
            // otherwise check if we retain left hand via its override
            // action
            else if ( m_overrideLeftHandDragPressed )
            {
                m_activeDragHand = vr::TrackedControllerRole_LeftHand;
            }
            // otherwise check normal action on right hand
            else if ( m_rightHandDragPressed )
            {
                m_activeDragHand = vr::TrackedControllerRole_RightHand;
            }
            // otherwise check if we retain left hand via its normal action
            else if ( m_leftHandDragPressed )
            {
                m_activeDragHand = vr::TrackedControllerRole_LeftHand;
            }
            // nothing else is pressed, deactivate drag.
            else
            {
                m_activeDragHand = vr::TrackedControllerRole_Invalid;
            }
        }
    }
    m_swapDragToLeftHandPressed = swapDragToLeftHand;
    // we only set activated flag when the swap was successfull, but we
    // always deactivate when swap action isn't pressed.
    if ( !swapDragToLeftHand )
    {
        m_swapDragToLeftHandActivated = false;
    }
    // deactivate turning even when not detecting a new press as long as a
    // swap is successfully activated now
    if ( m_swapDragToLeftHandActivated )
    {
        m_activeTurnHand = vr::TrackedControllerRole_Invalid;
    }
}

void MoveCenterTabController::swapSpaceDragToRightHandOverride(
    bool swapDragToRightHand )
{
    if ( !moveShortcutRight() )
    {
        return;
    }
    // detect new press
    if ( swapDragToRightHand && !m_swapDragToRightHandPressed )
    {
        // check for active left hand drag to swap from
        if ( m_activeDragHand == vr::TrackedControllerRole_LeftHand )
        {
            m_activeDragHand = vr::TrackedControllerRole_RightHand;
            // stop any active rotate because we're in override mode
            m_activeTurnHand = vr::TrackedControllerRole_Invalid;
            // set this hand's swap action to successfully activated for
            // tracking if we should pass the drag back if another hand is
            // released
            m_swapDragToRightHandActivated = true;
        }
    }
    // detect new release
    else if ( !swapDragToRightHand && m_swapDragToRightHandPressed )
    {
        // check if the right hand swap had even activated
        if ( m_swapDragToRightHandActivated
             && m_activeDragHand == vr::TrackedControllerRole_RightHand )
        {
            // check if we should pass back to other hand
            // give priority to override action
            if ( m_overrideLeftHandDragPressed )
            {
                m_activeDragHand = vr::TrackedControllerRole_LeftHand;
            }
            // otherwise check if other hand's swap drag was active
            else if ( m_swapDragToLeftHandActivated )
            {
                m_activeDragHand = vr::TrackedControllerRole_LeftHand;
            }
            // otherwise check if we retain right hand via its override
            // action
            else if ( m_overrideRightHandDragPressed )
            {
                m_activeDragHand = vr::TrackedControllerRole_RightHand;
            }
            // otherwise check normal action on left hand
            else if ( m_leftHandDragPressed )
            {
                m_activeDragHand = vr::TrackedControllerRole_LeftHand;
            }
            // otherwise check if we retain right hand via its normal action
            else if ( m_rightHandDragPressed )
            {
                m_activeDragHand = vr::TrackedControllerRole_RightHand;
            }
            // nothing else is pressed, deactivate drag.
            else
            {
                m_activeDragHand = vr::TrackedControllerRole_Invalid;
            }
        }
    }

    m_swapDragToRightHandPressed = swapDragToRightHand;

    // we only set activated flag when the swap was successfull, but we
    // always deactivate when swap action isn't pressed.
    if ( !swapDragToRightHand )
    {
        m_swapDragToRightHandActivated = false;
    }
    // deactivate turning even when not detecting a new press as long as a
    // swap is successfully activated now
    if ( m_swapDragToRightHandActivated )
    {
        m_activeTurnHand = vr::TrackedControllerRole_Invalid;
    }
}

// END of drag bindings

// START of orient bindings

void MoveCenterTabController::setActiveOrientSource( OrientSource source )
{
    m_activeOrientSource = source;
    m_orientOverrideActive = false;
    m_orientOverrideDeviceIndex = vr::k_unTrackedDeviceIndexInvalid;
    // the device may change, don't diff against the old one's pose
    m_lastOrientHandValid = false;

    std::string serial;
    switch ( source )
    {
    case OrientSource::LeftHand:
        serial = settings::getSetting(
            settings::StringSetting::PLAYSPACE_leftOrientDevice );
        break;
    case OrientSource::RightHand:
        serial = settings::getSetting(
            settings::StringSetting::PLAYSPACE_rightOrientDevice );
        break;
    case OrientSource::Custom:
        serial = settings::getSetting(
            settings::StringSetting::PLAYSPACE_customOrientDevice );
        // custom has no hand to fall back to
        m_orientOverrideActive = true;
        break;
    case OrientSource::None:
        return;
    }
    // hands use their controller unless an override is set
    if ( !serial.empty() )
    {
        m_orientOverrideActive = true;
        m_orientOverrideDeviceIndex = findTrackedDeviceBySerial( serial );
    }
}

void MoveCenterTabController::releaseOrientSource( OrientSource source )
{
    // only hand the orient back if this bind had it
    if ( m_activeOrientSource != source )
    {
        return;
    }
    // check if we should pass back to another held bind
    if ( m_rightHandOrientPressed && source != OrientSource::RightHand )
    {
        setActiveOrientSource( OrientSource::RightHand );
        return;
    }
    if ( m_leftHandOrientPressed && source != OrientSource::LeftHand )
    {
        setActiveOrientSource( OrientSource::LeftHand );
        return;
    }
    if ( m_customOrientPressed && source != OrientSource::Custom )
    {
        setActiveOrientSource( OrientSource::Custom );
        return;
    }
    // nothing else is pressed, deactivate space orient
    setActiveOrientSource( OrientSource::None );
    return;
}

void MoveCenterTabController::leftHandSpaceOrient( bool leftHandOrientActive )
{
    if ( !orientShortcutLeft() )
    {
        return;
    }
    // detect new press
    if ( leftHandOrientActive && !m_leftHandOrientPressed )
    {
        setActiveOrientSource( OrientSource::LeftHand );
        // stop any active rotate, turning moves the frame orient works in
        m_activeTurnHand = vr::TrackedControllerRole_Invalid;
    }
    m_leftHandOrientPressed = leftHandOrientActive;
    // detect release
    if ( !leftHandOrientActive )
    {
        releaseOrientSource( OrientSource::LeftHand );
    }
}

void MoveCenterTabController::rightHandSpaceOrient( bool rightHandOrientActive )
{
    if ( !orientShortcutRight() )
    {
        return;
    }
    // detect new press
    if ( rightHandOrientActive && !m_rightHandOrientPressed )
    {
        setActiveOrientSource( OrientSource::RightHand );
        // stop any active rotate, turning moves the frame orient works in
        m_activeTurnHand = vr::TrackedControllerRole_Invalid;
    }
    m_rightHandOrientPressed = rightHandOrientActive;
    // detect release
    if ( !rightHandOrientActive )
    {
        releaseOrientSource( OrientSource::RightHand );
    }
}

void MoveCenterTabController::customSpaceOrient( bool customOrientActive )
{
    if ( !orientShortcutCustom() )
    {
        return;
    }
    // detect new press
    if ( customOrientActive && !m_customOrientPressed )
    {
        setActiveOrientSource( OrientSource::Custom );
        // stop any active rotate, turning moves the frame orient works in
        m_activeTurnHand = vr::TrackedControllerRole_Invalid;
    }
    m_customOrientPressed = customOrientActive;
    // detect release
    if ( !customOrientActive )
    {
        releaseOrientSource( OrientSource::Custom );
    }
}

// END of orient bindings

// START of turn bindings

void MoveCenterTabController::leftHandSpaceTurn( bool leftHandTurnActive )
{
    if ( !turnBindLeft() )
    {
        return;
    }
    // cancel if other hand is active in override
    if ( !m_overrideRightHandTurnPressed )
    {
        // detect new press
        if ( leftHandTurnActive && !m_leftHandTurnPressed )
        {
            m_activeTurnHand = vr::TrackedControllerRole_LeftHand;
        }
        // detect new release
        else if ( !leftHandTurnActive && m_leftHandTurnPressed )
        {
            // check overrides
            // pass back to right hand?
            if ( m_overrideRightHandTurnPressed )
            {
                m_activeTurnHand = vr::TrackedControllerRole_RightHand;
            }
            // override of left hand still active?
            else if ( m_overrideLeftHandTurnPressed )
            {
                m_activeTurnHand = vr::TrackedControllerRole_LeftHand;
            }
            // check non-override right hand action
            if ( m_rightHandTurnPressed )
            {
                m_activeTurnHand = vr::TrackedControllerRole_RightHand;
            }
            // nothing else is pressed, deactivate rotate
            else
            {
                m_activeTurnHand = vr::TrackedControllerRole_Invalid;
            }
        }
    }
    m_leftHandTurnPressed = leftHandTurnActive;
}

void MoveCenterTabController::rightHandSpaceTurn( bool rightHandTurnActive )
{
    if ( !turnBindRight() )
    {
        return;
    }
    // cancel if other hand is active in override
    if ( !m_overrideLeftHandTurnPressed )
    {
        // detect new press
        if ( rightHandTurnActive && !m_rightHandTurnPressed )
        {
            m_activeTurnHand = vr::TrackedControllerRole_RightHand;
        }
        // detect new release
        else if ( !rightHandTurnActive && m_rightHandTurnPressed )
        {
            // check overrides
            // pass back to left hand?
            if ( m_overrideLeftHandTurnPressed )
            {
                m_activeTurnHand = vr::TrackedControllerRole_LeftHand;
            }
            // override of right hand still active?
            else if ( m_overrideRightHandTurnPressed )
            {
                m_activeTurnHand = vr::TrackedControllerRole_RightHand;
            }
            // check non-override left hand action
            if ( m_leftHandTurnPressed )
            {
                m_activeTurnHand = vr::TrackedControllerRole_LeftHand;
            }
            // nothing else is pressed, deactivate rotate
            else
            {
                m_activeTurnHand = vr::TrackedControllerRole_Invalid;
            }
        }
    }
    m_rightHandTurnPressed = rightHandTurnActive;
}

void MoveCenterTabController::optionalOverrideLeftHandSpaceTurn(
    bool overrideLeftHandTurnActive )
{
    if ( !turnBindLeft() )
    {
        return;
    }
    // detect new press
    if ( overrideLeftHandTurnActive && !m_overrideLeftHandTurnPressed )
    {
        m_activeTurnHand = vr::TrackedControllerRole_LeftHand;
        // stop any active move because we're in override mode
        m_activeDragHand = vr::TrackedControllerRole_Invalid;
    }
    // detect new release
    else if ( !overrideLeftHandTurnActive && m_overrideLeftHandTurnPressed )
    {
        // check if we should pass back to other hand
        // give priority to override action
        if ( m_overrideRightHandTurnPressed )
        {
            m_activeTurnHand = vr::TrackedControllerRole_RightHand;
        }
        // otherwise check normal action
        else if ( m_rightHandTurnPressed )
        {
            m_activeTurnHand = vr::TrackedControllerRole_RightHand;
        }
        // check if we should fall back to non-override left hand
        else if ( m_leftHandTurnPressed )
        {
            m_activeTurnHand = vr::TrackedControllerRole_LeftHand;
        }
        // nothing else is pressed, deactivate rotate
        else
        {
            m_activeTurnHand = vr::TrackedControllerRole_Invalid;
        }
    }
    m_overrideLeftHandTurnPressed = overrideLeftHandTurnActive;
}

void MoveCenterTabController::optionalOverrideRightHandSpaceTurn(
    bool overrideRightHandTurnActive )
{
    if ( !turnBindRight() )
    {
        return;
    }
    // detect new press
    if ( overrideRightHandTurnActive && !m_overrideRightHandTurnPressed )
    {
        m_activeTurnHand = vr::TrackedControllerRole_RightHand;
        // stop any active move because we're in override mode
        m_activeDragHand = vr::TrackedControllerRole_Invalid;
    }
    // detect new release
    else if ( !overrideRightHandTurnActive && m_overrideRightHandTurnPressed )
    {
        // check if we should pass back to other hand
        // give priority to override action
        if ( m_overrideLeftHandTurnPressed )
        {
            m_activeTurnHand = vr::TrackedControllerRole_LeftHand;
        }
        // otherwise check normal action
        else if ( m_leftHandTurnPressed )
        {
            m_activeTurnHand = vr::TrackedControllerRole_LeftHand;
        }
        // check if we should fall back to non-override right hand
        else if ( m_rightHandTurnPressed )
        {
            m_activeTurnHand = vr::TrackedControllerRole_RightHand;
        }
        // nothing else is pressed, deactivate rotate
        else
        {
            m_activeTurnHand = vr::TrackedControllerRole_Invalid;
        }
    }
    m_overrideRightHandTurnPressed = overrideRightHandTurnActive;
}

// END of turn bindings.

// START of other bindings.

void MoveCenterTabController::gravityToggleAction(
    bool gravityToggleJustPressed )
{
    if ( !gravityToggleJustPressed )
    {
        return;
    }

    if ( !m_gravityActive )
    {
        setGravityActive( true );
    }
    else
    {
        setGravityActive( false );
    }
}

void MoveCenterTabController::gravityReverseAction( bool gravityReverseHeld )
{
    m_gravityReversed = gravityReverseHeld;
}

void MoveCenterTabController::heightToggleAction( bool heightToggleJustPressed )
{
    if ( !heightToggleJustPressed )
    {
        return;
    }

    if ( !m_heightToggle )
    {
        setHeightToggle( true );
    }
    else
    {
        setHeightToggle( false );
    }
}

void MoveCenterTabController::resetOffsets( bool resetOffsetsJustPressed )
{
    // The fn is ran if bool is true, this function is called every pass because
    // of keyboard input.
    if ( resetOffsetsJustPressed )
    {
        m_offsetX = 0.0f;
        m_offsetY = 0.0f;
        m_offsetZ = 0.0f;
        m_roll = 0.0f;
        m_pitch = 0.0f;
        m_yaw = 0.0f;
        m_rotation = 0;
        emit offsetXChanged( m_offsetX );
        emit offsetYChanged( m_offsetY );
        emit offsetZChanged( m_offsetZ );
        emit offsetRollChanged( m_roll );
        emit offsetPitchChanged( m_pitch );
        emit offsetYawChanged( m_yaw );
        emit rotationChanged( m_rotation );
        updateSpace( true );

        //auto calState = vr::VRChaperone()->GetCalibrationState();
        //LOG( INFO ) << "Calibration State on Reset Offsets is: " << calState;

        //        if ( calState > 199 && m_initComplete )
        //        {
        //            qInfo() << "Chaperone calibration state is error,
        //            attempting "
        //                           "to apply autosaved profile to fix issue";
        //            parent->m_chaperoneTabController.applyAutosavedProfile();
        //        }
        // reset();
    }
}

void MoveCenterTabController::applyOffsets( bool applyOffsetsJustPressed )
{
    if ( applyOffsetsJustPressed )
    {
        zeroOffsets();
    }
}

void MoveCenterTabController::snapTurnLeft( bool snapTurnLeftJustPressed )
{
    if ( !snapTurnLeftJustPressed )
    {
        return;
    }

    int newRotationAngleDeg = m_rotation - snapTurnAngle();
    // Keep angle within -18000 ~ 18000 centidegrees
    if ( newRotationAngleDeg > 18000 )
    {
        newRotationAngleDeg -= 36000;
    }
    else if ( newRotationAngleDeg < -18000 )
    {
        newRotationAngleDeg += 36000;
    }

    setRotation( newRotationAngleDeg );
}

void MoveCenterTabController::snapTurnRight( bool snapTurnRightJustPressed )
{
    if ( !snapTurnRightJustPressed )
    {
        return;
    }

    int newRotationAngleDeg = m_rotation + snapTurnAngle();
    // Keep angle within -18000 ~ 18000 centidegrees
    if ( newRotationAngleDeg > 18000 )
    {
        newRotationAngleDeg -= 36000;
    }
    else if ( newRotationAngleDeg < -18000 )
    {
        newRotationAngleDeg += 36000;
    }

    setRotation( newRotationAngleDeg );
}

void MoveCenterTabController::smoothTurnLeft( bool smoothTurnLeftActive )
{
    if ( !smoothTurnLeftActive )
    {
        return;
    }

    // Activates every tick. smoothTurnRate() effectively becomes a
    // percentage of a degree per tick. A setting of 100 would equal 90
    // degrees/sec or 15 RPM with a framerate of 90fps
    int newRotationAngleDeg = m_rotation - smoothTurnRate();
    // Keep angle within -18000 ~ 18000 centidegrees
    if ( newRotationAngleDeg > 18000 )
    {
        newRotationAngleDeg -= 36000;
    }
    else if ( newRotationAngleDeg < -18000 )
    {
        newRotationAngleDeg += 36000;
    }

    setRotation( newRotationAngleDeg );
}

void MoveCenterTabController::smoothTurnRight( bool smoothTurnRightActive )
{
    if ( !smoothTurnRightActive )
    {
        return;
    }

    // Activates every tick. smoothTurnRate() effectively becomes a
    // percentage of a degree per tick. A setting of 100 would equal 90
    // degrees/sec or 15 RPM with a framerate of 90fps
    int newRotationAngleDeg = m_rotation + smoothTurnRate();
    // Keep angle within -18000 ~ 18000 centidegrees
    if ( newRotationAngleDeg > 18000 )
    {
        newRotationAngleDeg -= 36000;
    }
    else if ( newRotationAngleDeg < -18000 )
    {
        newRotationAngleDeg += 36000;
    }

    setRotation( newRotationAngleDeg );
}

void MoveCenterTabController::xAxisLockToggle( bool xAxisLockToggleJustPressed )
{
    if ( !xAxisLockToggleJustPressed )
    {
        return;
    }

    if ( !lockXToggle() )
    {
        setLockX( true );
    }
    else
    {
        setLockX( false );
    }
}

void MoveCenterTabController::yAxisLockToggle( bool yAxisLockToggleJustPressed )
{
    if ( !yAxisLockToggleJustPressed )
    {
        return;
    }

    if ( !lockYToggle() )
    {
        setLockY( true );
    }
    else
    {
        setLockY( false );
    }
}

void MoveCenterTabController::zAxisLockToggle( bool zAxisLockToggleJustPressed )
{
    if ( !zAxisLockToggleJustPressed )
    {
        return;
    }

    if ( !lockZToggle() )
    {
        setLockZ( true );
    }
    else
    {
        setLockZ( false );
    }
}

// END of other bindings

// NOTE this function will create bad output if User Rotates 180 Degrees in
// 1/7* frame-rate. (Worst Case 30 fps = ~770 deg/s)
void MoveCenterTabController::updateHmdRotationCounter(
    vr::TrackedDevicePose_t hmdPose,
    double angle )
{
    // If hmd tracking is bad, set m_lastHmdQuaternion invalid
    if ( !hmdPose.bPoseIsValid
         || hmdPose.eTrackingResult != vr::TrackingResult_Running_OK )
    {
        m_lastHmdQuaternion.w = k_quaternionInvalidValue;
        return;
    }

    // Get hmd pose matrix (in rotated coordinates)
    vr::HmdMatrix34_t hmdMatrix = hmdPose.mDeviceToAbsoluteTracking;

    // Set up (un)rotation matrix
    vr::HmdMatrix34_t hmdMatrixRotMat;
    vr::HmdMatrix34_t hmdMatrixAbsolute;
    utils::initRotationMatrix(
        hmdMatrixRotMat, 1, static_cast<float>( angle ) );

    // Get hmdMatrixAbsolute in un-rotated coordinates.
    utils::matMul33( hmdMatrixAbsolute, hmdMatrixRotMat, hmdMatrix );

    // Convert pose matrix to quaternion
    m_hmdQuaternion = quaternion::fromHmdMatrix34( hmdMatrixAbsolute );

    // Get rotation change of hmd
    // Checking for invalid quaternion using < because == isn't guaranteed
    // for doubles comparison.
    if ( m_lastHmdQuaternion.w < k_quaternionUnderIsInvalidValueThreshold )
    {
        m_lastHmdQuaternion = m_hmdQuaternion;
        return;
    }

    double hmdYawCurrent = quaternion::getYaw( m_hmdQuaternion );
    // double hmdPitchCurrent = quaternion::getPitch( m_hmdQuaternion );
    // double hmdRollCurrent = quaternion::getRoll( m_hmdQuaternion );

    // checks to see if hmd is in exact same position
    if ( m_hmdYawOld == hmdYawCurrent )
    {
        return;
    }
    // Checks if The points defined by Yaw old and current form an arc of no
    // more than 180 degrees, that MUST intersect With 180 degrees.

    // NOTE: This fails if there is > 180 degrees between the update Rate
    // Worst Case Scenario this should be ~770 deg/s turning speed. (30 fps)

    if ( std::abs( m_hmdYawOld - hmdYawCurrent ) > M_PI )
    {
        // Checks if the HMD is inverted, and skips if it is
        bool isInverted = ( hmdMatrixAbsolute.m[1][1] < 0 );
        if ( !isInverted )
        {
            if ( m_hmdYawOld >= 0 )
            {
                m_hmdYawTurnCount += 1;
            }
            else if ( m_hmdYawOld < 0 )
            {
                m_hmdYawTurnCount -= 1;
            }
        }
        else
        {
            qWarning() << "HMD Was Inverted during a Turn Count, Turn "
                          "counter may be in-accurate";
        }
    }

    // Sets total rotation based on current orientation + Turn Count
    if ( m_hmdYawTurnCount == 0 )
    {
        m_hmdYawTotal = hmdYawCurrent;
    }
    else
    {
        m_hmdYawTotal = hmdYawCurrent + ( m_hmdYawTurnCount * 2 * M_PI );
    }
    m_hmdYawOld = hmdYawCurrent;
    m_lastHmdQuaternion = m_hmdQuaternion;
}

void MoveCenterTabController::updateHandDrag()
{
    auto moveHandId = vr::VRSystem()->GetTrackedDeviceIndexForControllerRole(
        m_activeDragHand );

    if ( m_activeDragHand == vr::TrackedControllerRole_Invalid
         || moveHandId == vr::k_unTrackedDeviceIndexInvalid
         || moveHandId >= vr::k_unMaxTrackedDeviceCount )
    {
        // detect new release of drag bind
        if ( m_lastMoveHand != vr::TrackedControllerRole_Invalid )
        {
            emit offsetXChanged( m_offsetX );
            emit offsetYChanged( m_offsetY );
            emit offsetZChanged( m_offsetZ );

            // reset gravity update timepoint whenever a space drag was just
            // released
            m_lastGravityUpdateTimePoint = std::chrono::steady_clock::now();
        }
        m_lastMoveHand = m_activeDragHand;
        return;
    }

    // Raw poses don't include our offsets or orientation, so a drag can't
    // feed back into itself while the space is tilted.
    vr::TrackedDevicePose_t rawDevicePoses[vr::k_unMaxTrackedDeviceCount];
    vr::VRSystem()->GetDeviceToAbsoluteTrackingPose(
        vr::TrackingUniverseRawAndUncalibrated,
        0.0f,
        rawDevicePoses,
        vr::k_unMaxTrackedDeviceCount );
    vr::TrackedDevicePose_t* movePose = rawDevicePoses + moveHandId;

    if ( !movePose->bPoseIsValid || !movePose->bDeviceIsConnected
         || movePose->eTrackingResult != vr::TrackingResult_Running_OK )
    {
        m_lastMoveHand = m_activeDragHand;
        return;
    }

    // offsets are along the center's axes, so express the raw position in
    // those axes
    const vr::HmdMatrix34_t& center = m_seatedModeDetected
                                          ? m_seatedCenterForReset
                                          : m_universeCenterForReset;
    vr::HmdVector3_t rawControllerPosition;
    for ( unsigned i = 0; i < 3; i++ )
    {
        rawControllerPosition.v[i]
            = movePose->mDeviceToAbsoluteTracking.m[i][3] - center.m[i][3];
    }
    vr::HmdVector3_t centerControllerPosition;
    utils::matMul33( centerControllerPosition, rawControllerPosition, center );
    float absoluteControllerPosition[] = {
        centerControllerPosition.v[0],
        centerControllerPosition.v[1],
        centerControllerPosition.v[2],
    };

    if ( m_lastMoveHand == m_activeDragHand )
    {
        double diff[3] = {
            static_cast<double>( absoluteControllerPosition[0]
                                 - m_lastControllerPosition[0] ),
            static_cast<double>( absoluteControllerPosition[1]
                                 - m_lastControllerPosition[1] ),
            static_cast<double>( absoluteControllerPosition[2]
                                 - m_lastControllerPosition[2] ),
        };

        // offset is un-rotated coordinates

        diff[0] = diff[0] * static_cast<double>( dragMult() );
        diff[1] = diff[1] * static_cast<double>( dragMult() );
        diff[2] = diff[2] * static_cast<double>( dragMult() );

        // prevent positional glitches from exceeding max openvr offset
        // clamps. We do this by detecting a drag larger than 100m in a
        // single frame.
        if ( abs( diff[0] ) > 100.0 || abs( diff[1] ) > 100.0
             || abs( diff[2] ) > 100.0 )
        {
            reset();
        }

        // prevents updating if axis movement is locked
        if ( !lockXToggle() )
        {
            m_offsetX += static_cast<float>( diff[0] );
        }
        if ( !lockYToggle() )
        {
            m_offsetY += static_cast<float>( diff[1] );
        }
        if ( !lockZToggle() )
        {
            m_offsetZ += static_cast<float>( diff[2] );
        }

        double secondsSinceLastDragUpdate
            = std::chrono::duration<double>( std::chrono::steady_clock::now()
                                             - m_lastDragUpdateTimePoint )
                  .count();

        m_velocity[0] = ( diff[0] / secondsSinceLastDragUpdate )
                        * static_cast<double>( flingStrength() );
        m_velocity[1] = ( diff[1] / secondsSinceLastDragUpdate )
                        * static_cast<double>( flingStrength() );
        m_velocity[2] = ( diff[2] / secondsSinceLastDragUpdate )
                        * static_cast<double>( flingStrength() );
    }
    m_lastControllerPosition[0] = absoluteControllerPosition[0];
    m_lastControllerPosition[1] = absoluteControllerPosition[1];
    m_lastControllerPosition[2] = absoluteControllerPosition[2];
    m_lastMoveHand = m_activeDragHand;
}

void MoveCenterTabController::updateHandTurn()
{
    auto rotateHandId = vr::VRSystem()->GetTrackedDeviceIndexForControllerRole(
        m_activeTurnHand );

    if ( m_activeTurnHand == vr::TrackedControllerRole_Invalid
         || rotateHandId == vr::k_unTrackedDeviceIndexInvalid
         || rotateHandId >= vr::k_unMaxTrackedDeviceCount )
    {
        if ( m_lastRotateHand != vr::TrackedControllerRole_Invalid )
        {
            m_lastHandQuaternion.w = k_quaternionInvalidValue;
        }
        m_lastRotateHand = m_activeTurnHand;
        return;
    }
    // Raw poses don't include our rotation or orientation, so a turn can't
    // feed back into itself while the space is tilted.
    vr::TrackedDevicePose_t rawDevicePoses[vr::k_unMaxTrackedDeviceCount];
    vr::VRSystem()->GetDeviceToAbsoluteTrackingPose(
        vr::TrackingUniverseRawAndUncalibrated,
        0.0f,
        rawDevicePoses,
        vr::k_unMaxTrackedDeviceCount );
    vr::TrackedDevicePose_t* rotatePose = rawDevicePoses + rotateHandId;
    if ( !rotatePose->bPoseIsValid || !rotatePose->bDeviceIsConnected
         || rotatePose->eTrackingResult != vr::TrackingResult_Running_OK )
    {
        m_lastRotateHand = m_activeTurnHand;
        return;
    }
    // Get hand's rotation in raw coordinates.
    vr::HmdMatrix34_t handMatrix = rotatePose->mDeviceToAbsoluteTracking;

    // Express it in the center's axes, the same un-rotated coordinates the
    // universe poses gave once un-rotated.
    const vr::HmdMatrix34_t& center = m_seatedModeDetected
                                          ? m_seatedCenterForReset
                                          : m_universeCenterForReset;
    vr::HmdMatrix34_t handMatrixAbsolute;
    utils::matMul33(
        handMatrixAbsolute, quaternion::invertRigid( center ), handMatrix );

    // Convert pose matrix to quaternion
    m_handQuaternion = quaternion::fromHmdMatrix34( handMatrixAbsolute );

    if ( m_lastRotateHand == m_activeTurnHand )
    {
        // Get rotation change of hand.
        // Checking for invalid quaternion using < because == isn't
        // guaranteed for doubles comparison.
        if ( m_lastHandQuaternion.w < k_quaternionUnderIsInvalidValueThreshold )
        {
            m_lastHandQuaternion = m_handQuaternion;
        }

        else
        {
            // Construct a quaternion representing difference
            // between old hand and new hand.
            vr::HmdQuaternion_t handDiffQuaternion = quaternion::multiply(
                m_handQuaternion,
                quaternion::conjugate( m_lastHandQuaternion ) );

            // Calculate yaw from quaternion.
            double handYawDiff = quaternion::getYaw( handDiffQuaternion );

            int newRotationAngleDeg = static_cast<int>(
                round( handYawDiff * k_radiansToCentidegrees ) + m_rotation );

            // Keep angle within -18000 ~ 18000 centidegrees
            if ( newRotationAngleDeg > 18000 )
            {
                newRotationAngleDeg -= 36000;
            }
            else if ( newRotationAngleDeg < -18000 )
            {
                newRotationAngleDeg += 36000;
            }

            setRotation( newRotationAngleDeg );
        }
    }
    m_lastHandQuaternion = m_handQuaternion;
    m_lastRotateHand = m_activeTurnHand;
}

vr::TrackedDeviceIndex_t
    MoveCenterTabController::orientSourceDeviceIndex() const
{
    if ( m_orientOverrideActive )
    {
        return m_orientOverrideDeviceIndex;
    }
    switch ( m_activeOrientSource )
    {
    case OrientSource::LeftHand:
        return vr::VRSystem()->GetTrackedDeviceIndexForControllerRole(
            vr::TrackedControllerRole_LeftHand );
    case OrientSource::RightHand:
        return vr::VRSystem()->GetTrackedDeviceIndexForControllerRole(
            vr::TrackedControllerRole_RightHand );
    case OrientSource::Custom:
    case OrientSource::None:
        break;
    }
    return vr::k_unTrackedDeviceIndexInvalid;
}

void MoveCenterTabController::updateHandOrient()
{
    auto orientHandId = orientSourceDeviceIndex();

    if ( m_activeOrientSource == OrientSource::None
         || orientHandId == vr::k_unTrackedDeviceIndexInvalid
         || orientHandId >= vr::k_unMaxTrackedDeviceCount )
    {
        // detect new release of orient bind
        if ( m_lastOrientSource != OrientSource::None )
        {
            emit offsetXChanged( m_offsetX );
            emit offsetYChanged( m_offsetY );
            emit offsetZChanged( m_offsetZ );
            emit offsetRollChanged( m_roll );
            emit offsetPitchChanged( m_pitch );
            emit offsetYawChanged( m_yaw );
        }
        m_lastOrientHandValid = false;
        m_lastOrientSource = m_activeOrientSource;
        return;
    }

    // Raw poses don't include our offsets, so the hand's rotation change
    // doesn't depend on when the runtime picks up the new orientation.
    vr::TrackedDevicePose_t rawDevicePoses[vr::k_unMaxTrackedDeviceCount];
    vr::VRSystem()->GetDeviceToAbsoluteTrackingPose(
        vr::TrackingUniverseRawAndUncalibrated,
        0.0f,
        rawDevicePoses,
        vr::k_unMaxTrackedDeviceCount );
    vr::TrackedDevicePose_t* orientPose = rawDevicePoses + orientHandId;
    vr::TrackedDevicePose_t* hmdPose
        = rawDevicePoses + vr::k_unTrackedDeviceIndex_Hmd;

    if ( !orientPose->bPoseIsValid || !orientPose->bDeviceIsConnected
         || orientPose->eTrackingResult != vr::TrackingResult_Running_OK )
    {
        m_lastOrientHandValid = false;
        m_lastOrientSource = m_activeOrientSource;
        return;
    }
    vr::HmdMatrix34_t handMatrix = orientPose->mDeviceToAbsoluteTracking;

    if ( m_lastOrientSource == m_activeOrientSource && m_lastOrientHandValid )
    {
        // rotation of the hand since last update, in raw axes
        vr::HmdMatrix34_t handDiff;
        utils::matMul33( handDiff,
                         handMatrix,
                         quaternion::invertRigid( m_lastOrientHandMatrix ) );

        // updateSpace builds the space as rotation * center * orientation,
        // with the offsets along the center's axes
        const vr::HmdMatrix34_t& center = m_seatedModeDetected
                                              ? m_seatedCenterForReset
                                              : m_universeCenterForReset;
        vr::HmdMatrix34_t rotationMatrix;
        utils::initRotationMatrix(
            rotationMatrix,
            1,
            static_cast<float>( m_rotation * k_centidegreesToRadians ) );
        vr::HmdMatrix34_t basis;
        utils::matMul33( basis, rotationMatrix, center );
        vr::HmdMatrix34_t basisInverse = quaternion::invertRigid( basis );

        // rotate the space with the hand:
        // basis * newOrientation = handDiff * basis * oldOrientation
        vr::HmdMatrix34_t oldOrientation = orientationOffsetMatrix();
        vr::HmdMatrix34_t handDiffInBasis;
        vr::HmdMatrix34_t temp;
        utils::matMul33( temp, handDiff, basis );
        utils::matMul33( handDiffInBasis, basisInverse, temp );
        vr::HmdMatrix34_t newOrientation;
        utils::matMul33( newOrientation, handDiffInBasis, oldOrientation );

        double roll = 0.0;
        double pitch = 0.0;
        double yaw = 0.0;
        quaternion::toEulerAngles( newOrientation, roll, pitch, yaw );

        // set functions respect the axis locks, pitch and roll can't be
        // applied without the chaperone transforms
        if ( chaperoneTransformsValid() )
        {
            setOffsetRoll( static_cast<float>( roll * 180.0 / M_PI ), false );
            setOffsetPitch( static_cast<float>( pitch * 180.0 / M_PI ),
                            false );
        }
        setOffsetYaw( static_cast<float>( yaw * 180.0 / M_PI ), false );

        // keep the hmd in place, the same way setRotation does for turns
        if ( !universeCenteredRotation() && hmdPose->bPoseIsValid )
        {
            // rotation the space actually got after locks, in raw axes
            vr::HmdMatrix34_t appliedOrientation = orientationOffsetMatrix();
            vr::HmdMatrix34_t appliedDiffInBasis;
            utils::matMul33( appliedDiffInBasis,
                             appliedOrientation,
                             quaternion::invertRigid( oldOrientation ) );
            vr::HmdMatrix34_t appliedDiff;
            utils::matMul33( temp, appliedDiffInBasis, basisInverse );
            utils::matMul33( appliedDiff, basis, temp );

            // space origin in raw coordinates
            vr::HmdVector3_t origin;
            for ( unsigned i = 0; i < 3; i++ )
            {
                origin.v[i] = center.m[i][3] + center.m[i][0] * m_offsetX
                              + center.m[i][1] * m_offsetY
                              + center.m[i][2] * m_offsetZ;
            }

            // rotating the space about the hmd moves the origin to
            // hmd + appliedDiff * ( origin - hmd )
            vr::HmdVector3_t hmdToOrigin;
            for ( unsigned i = 0; i < 3; i++ )
            {
                hmdToOrigin.v[i]
                    = origin.v[i] - hmdPose->mDeviceToAbsoluteTracking.m[i][3];
            }
            vr::HmdVector3_t rotatedHmdToOrigin;
            utils::matMul33( rotatedHmdToOrigin, appliedDiff, hmdToOrigin );
            vr::HmdVector3_t originDiff;
            for ( unsigned i = 0; i < 3; i++ )
            {
                originDiff.v[i] = rotatedHmdToOrigin.v[i] - hmdToOrigin.v[i];
            }

            // offsets are along the center's axes
            vr::HmdVector3_t offsetDiff;
            utils::matMul33( offsetDiff, originDiff, center );
            modOffsetX( offsetDiff.v[0], false );
            modOffsetY( offsetDiff.v[1], false );
            modOffsetZ( offsetDiff.v[2], false );
        }
    }
    m_lastOrientHandMatrix = handMatrix;
    m_lastOrientHandValid = true;
    m_lastOrientSource = m_activeOrientSource;
}

void MoveCenterTabController::updateGravity()
{
    float currentGravity = gravityStrength();
    if ( m_gravityReversed )
    {
        currentGravity *= -1.0f;
    }
    double secondsSinceLastGravityUpdate
        = std::chrono::duration<double>( std::chrono::steady_clock::now()
                                         - m_lastGravityUpdateTimePoint )
              .count();

    // apply friction
    if ( frictionPercent() > 0 )
    {
        // if we have friction and all velocity components are less than
        // halt speed, we stop.
        if ( abs( m_velocity[0] ) < k_frictionHalt_mps
             && abs( m_velocity[1] ) < k_frictionHalt_mps
             && abs( m_velocity[2] ) < k_frictionHalt_mps )
        {
            m_velocity[0] = 0.0;
            m_velocity[1] = 0.0;
            m_velocity[2] = 0.0;
        }
        else
        {
            // frictionPercent() * 10 is scaler such that at 90fps we
            // reduce from terminal velocity (50m/s) to about 1mm/s in 1
            // second using 100% friction. This is an arbitrary scaler,
            // but doing a more accurate job would require a performance
            // hit of the math pow() function to an arbitrary exponent.
            double frictionVelocityMultiplier
                = ( 100.0
                    - ( static_cast<double>( frictionPercent() * 10 )
                        * secondsSinceLastGravityUpdate ) )
                  / 100.0;
            frictionVelocityMultiplier
                = std::clamp( frictionVelocityMultiplier, 0.0, 1.0 );

            m_velocity[0] *= frictionVelocityMultiplier;
            m_velocity[1] *= frictionVelocityMultiplier;
            m_velocity[2] *= frictionVelocityMultiplier;
        }
    }

    // prevent velocity underflow
    if ( std::isnan( m_velocity[0] ) )
    {
        m_velocity[0] = 0.0;
    }
    if ( std::isnan( m_velocity[1] ) )
    {
        m_velocity[1] = 0.0;
    }
    if ( std::isnan( m_velocity[2] ) )
    {
        m_velocity[2] = 0.0;
    }

    // clamp to terminal velocity
    clampVelocity( m_velocity );

    // make axis lock checkboxes lock velocity on that axis
    if ( lockXToggle() )
    {
        m_velocity[0] = 0.0;
    }
    if ( lockYToggle() )
    {
        m_velocity[1] = 0.0;
    }
    if ( lockZToggle() )
    {
        m_velocity[2] = 0.0;
    }

    // are we falling?
    // note: up is negative y
    // note: set to always fall if gravity reversed (currentGravity < 0)
    if ( ( m_offsetY < m_gravityFloor ) || ( currentGravity < 0 ) )
    {
        // check if we're about to land
        // note: we don't land if gravity is reversed (currentGravity < 0)
        if ( ( m_offsetY
                   + static_cast<float>( m_velocity[1]
                                         * secondsSinceLastGravityUpdate )
               >= m_gravityFloor )
             && currentGravity >= 0 )
        {
            // get ratio of how much from y velocity applied to overcome y
            // offset and get down to ground.
            double ratioVelocityScaledByTouchdown
                = 1
                  - ( ( static_cast<double>( m_offsetY - m_gravityFloor )
                        + ( m_velocity[1] * secondsSinceLastGravityUpdate ) )
                      / ( m_velocity[1] * secondsSinceLastGravityUpdate ) );
            // apply that ratio to X and Z velocties
            m_velocity[0] *= ratioVelocityScaledByTouchdown;
            m_velocity[2] *= ratioVelocityScaledByTouchdown;

            // update offsets
            m_offsetX += static_cast<float>( m_velocity[0]
                                             * secondsSinceLastGravityUpdate );
            m_offsetY = m_gravityFloor;
            m_offsetZ += static_cast<float>( m_velocity[2]
                                             * secondsSinceLastGravityUpdate );
            emit offsetXChanged( m_offsetX );
            emit offsetYChanged( m_offsetY );
            emit offsetZChanged( m_offsetZ );
        }

        // otherwise we're still falling
        else
        {
            // apply offset from velocity
            m_offsetX += static_cast<float>( m_velocity[0]
                                             * secondsSinceLastGravityUpdate );
            m_offsetY += static_cast<float>( m_velocity[1]
                                             * secondsSinceLastGravityUpdate );
            m_offsetZ += static_cast<float>( m_velocity[2]
                                             * secondsSinceLastGravityUpdate );
            emit offsetXChanged( m_offsetX );
            emit offsetYChanged( m_offsetY );
            emit offsetZChanged( m_offsetZ );

            // accelerate downward velocity for the next update
            // note: downward is positive y
            m_velocity[1] = m_velocity[1]
                            + ( static_cast<double>( currentGravity )
                                * secondsSinceLastGravityUpdate );
            return;
        }
    }
    // check if we're underground and force us to ground level.
    // note: downward is positive y
    if ( m_offsetY > m_gravityFloor )
    {
        m_offsetY = m_gravityFloor;
        emit offsetYChanged( m_offsetY );
    }
    // Touchdown! We've landed, velocity set to 0.
    m_velocity[0] = 0.0;
    m_velocity[1] = 0.0;
    m_velocity[2] = 0.0;
}

vr::HmdMatrix34_t MoveCenterTabController::orientationOffsetMatrix() const
{
    // Angles -> quaternion -> rotation matrix
    vr::HmdQuaternion_t orientation = quaternion::fromEulerAngles(
        static_cast<double>( m_roll ) * M_PI / 180.0,
        static_cast<double>( m_pitch ) * M_PI / 180.0,
        static_cast<double>( m_yaw ) * M_PI / 180.0 );
    return quaternion::toHmdMatrix34( orientation );
}

bool MoveCenterTabController::hasTiltOffset() const
{
    return m_roll != 0.0f || m_pitch != 0.0f;
}

bool MoveCenterTabController::chaperoneTransformsValid()
{
    if ( m_chaperoneTransformsState != ChaperoneTransformsState::Unchecked )
    {
        return m_chaperoneTransformsState == ChaperoneTransformsState::Valid;
    }
    if ( !vr::VRSystem() )
    {
        // Not initialized yet, check again later
        return false;
    }

    // The runtime answers this from the same path, so a mismatch means the
    // path no longer holds what the runtime uses
    vr::HmdMatrix34_t standingTransform;
    if ( ovr_paths_wrapper::readStandingTransform( standingTransform )
             != ovr_paths_wrapper::PathsError::NoError
         || !quaternion::nearlyEqual(
             standingTransform,
             vr::VRSystem()->GetRawZeroPoseToStandingAbsoluteTrackingPose(),
             k_chaperoneTransformTolerance ) )
    {
        m_chaperoneTransformsState = ChaperoneTransformsState::Invalid;
        qWarning() << "Chaperone orientation transforms unavailable, pitch "
                      "and roll will not be applied";
        return false;
    }

    m_chaperoneTransformsState = ChaperoneTransformsState::Valid;
    qInfo() << "Chaperone orientation transforms available";
    return true;
}

void MoveCenterTabController::applyOrientationTransforms()
{
    // yaw-only orientations are fully handled by the working copy
    if ( !hasTiltOffset() || !chaperoneTransformsValid() )
    {
        return;
    }
    // The paths hold the raw-to-universe transform, the inverse of the zero
    // pose
    ovr_paths_wrapper::writeStandingTransform(
        quaternion::invertRigid( m_orientedStandingZeroPose ) );
    if ( m_orientedSeatedActive )
    {
        ovr_paths_wrapper::writeSeatedTransform(
            quaternion::invertRigid( m_orientedSeatedZeroPose ) );
    }
}

void MoveCenterTabController::updateSpace( bool forceUpdate )
{
    // Do nothing if all offsets and rotation are still the same...
    if ( ( abs( m_offsetX - m_oldOffsetX ) + abs( m_offsetY - m_oldOffsetY )
           + abs( m_offsetZ - m_oldOffsetZ ) + abs( m_roll - m_oldRoll )
           + abs( m_pitch - m_oldPitch ) + abs( m_yaw - m_oldYaw ) )
             == 0
         && m_rotation == m_oldRotation && !forceUpdate )
    {
        // the server rebuilds the transforms on chaperone changes, so keep
        // re-applying pitch and roll
        applyOrientationTransforms();
        return;
    }
    if ( ( abs( m_offsetX ) + abs( m_offsetY ) + abs( m_offsetZ )
           + abs( m_roll ) + abs( m_pitch ) + abs( m_yaw )
           + abs( static_cast<float>( m_rotation ) ) )
             == 0
         && !forceUpdate )
    {
        if ( m_chaperoneHasCommit )
        {
            m_chaperoneHasCommit = true;
            updateChaperoneResetData();
        }
    }
    m_chaperoneHasCommit = false;

    vr::HmdMatrix34_t offsetUniverseCenter;

    // set offsetUniverseCenter to the current angle
    vr::HmdMatrix34_t rotationMatrix;
    utils::initRotationMatrix(
        rotationMatrix,
        1,
        static_cast<float>( m_rotation * k_centidegreesToRadians ) );
    // apply the orientation offset in the universe's local axes
    vr::HmdMatrix34_t orientationMatrix = orientationOffsetMatrix();
    vr::HmdMatrix34_t rotatedUniverseCenter;
    utils::matMul33(
        rotatedUniverseCenter, rotationMatrix, m_universeCenterForReset );
    utils::matMul33(
        offsetUniverseCenter, rotatedUniverseCenter, orientationMatrix );
    // fill in matrix coordinates for basis universe zero point
    offsetUniverseCenter.m[0][3] = m_universeCenterForReset.m[0][3];
    offsetUniverseCenter.m[1][3] = m_universeCenterForReset.m[1][3];
    offsetUniverseCenter.m[2][3] = m_universeCenterForReset.m[2][3];

    // move offsetUniverseCenter to the current offsets
    offsetUniverseCenter.m[0][3]
        += m_universeCenterForReset.m[0][0] * m_offsetX;
    offsetUniverseCenter.m[1][3]
        += m_universeCenterForReset.m[1][0] * m_offsetX;
    offsetUniverseCenter.m[2][3]
        += m_universeCenterForReset.m[2][0] * m_offsetX;

    offsetUniverseCenter.m[0][3]
        += m_universeCenterForReset.m[0][1] * m_offsetY;
    offsetUniverseCenter.m[1][3]
        += m_universeCenterForReset.m[1][1] * m_offsetY;
    offsetUniverseCenter.m[2][3]
        += m_universeCenterForReset.m[2][1] * m_offsetY;

    offsetUniverseCenter.m[0][3]
        += m_universeCenterForReset.m[0][2] * m_offsetZ;
    offsetUniverseCenter.m[1][3]
        += m_universeCenterForReset.m[1][2] * m_offsetZ;
    offsetUniverseCenter.m[2][3]
        += m_universeCenterForReset.m[2][2] * m_offsetZ;

    // check if we just pushed offsetUniverseCenter out of bounds (40km)
    // (we reuse offsetUniverseCenterYaw to rotate the chaperone also)
    double offsetUniverseCenterYaw = static_cast<double>( std::atan2(
        offsetUniverseCenter.m[0][2], offsetUniverseCenter.m[2][2] ) );

    double offsetUniverseCenterXyz[3]
        = { static_cast<double>( offsetUniverseCenter.m[0][3] ),
            static_cast<double>( offsetUniverseCenter.m[1][3] ),
            static_cast<double>( offsetUniverseCenter.m[2][3] ) };
    // unrotate to get raw values of xyz

    rotateCoordinates( offsetUniverseCenterXyz,
                       offsetUniverseCenterYaw
                           - ( m_rotation * k_centidegreesToRadians ) );

    if ( abs( offsetUniverseCenterXyz[0] ) > k_maxOpenvrWorkingSetOffest
         || ( abs( offsetUniverseCenterXyz[0] )
                  > k_maxOvrasUniverseCenteredTurningOffset
              && universeCenteredRotation() ) )
    {
        qInfo() << "Raw universe center out of bounds ( X: "
                << offsetUniverseCenterXyz[0] << " )";
        vr::HmdMatrix34_t standingZero;
        vr::VRChaperoneSetup()->GetWorkingStandingZeroPoseToRawTrackingPose(
            &standingZero );
        qInfo() << "GetWorkingStandingZeroPoseToRawTrackingPose";
        outputLogHmdMatrix( standingZero );
        reset();
        parent->m_chaperoneTabController.applyAutosavedProfile();
        qInfo() << "-Resetting to autosaved chaperone profile-";
        return;
    }
    if ( abs( offsetUniverseCenterXyz[1] ) > k_maxOpenvrWorkingSetOffest
         || ( abs( offsetUniverseCenterXyz[1] )
                  > k_maxOvrasUniverseCenteredTurningOffset
              && universeCenteredRotation() ) )
    {
        qInfo() << "Raw universe center out of bounds ( Y: "
                << offsetUniverseCenterXyz[1] << " )";
        vr::HmdMatrix34_t standingZero;
        vr::VRChaperoneSetup()->GetWorkingStandingZeroPoseToRawTrackingPose(
            &standingZero );
        qInfo() << "GetWorkingStandingZeroPoseToRawTrackingPose";
        outputLogHmdMatrix( standingZero );
        reset();
        parent->m_chaperoneTabController.applyAutosavedProfile();
        qInfo() << "-Resetting to autosaved chaperone profile-";
        return;
    }
    if ( abs( offsetUniverseCenterXyz[2] ) > k_maxOpenvrWorkingSetOffest
         || ( abs( offsetUniverseCenterXyz[2] )
                  > k_maxOvrasUniverseCenteredTurningOffset
              && universeCenteredRotation() ) )
    {
        qInfo() << "Raw universe center out of bounds ( Z: "
                << offsetUniverseCenterXyz[2] << " )";
        vr::HmdMatrix34_t standingZero;
        vr::VRChaperoneSetup()->GetWorkingStandingZeroPoseToRawTrackingPose(
            &standingZero );
        qInfo() << "GetWorkingStandingZeroPoseToRawTrackingPose";
        outputLogHmdMatrix( standingZero );
        reset();
        parent->m_chaperoneTabController.applyAutosavedProfile();
        qInfo() << "-Resetting to autosaved chaperone profile-";
        return;
    }

    // keep the seated origin synced with offsets if in seated mode
    m_orientedSeatedActive = false;
    if ( m_trackingUniverse == vr::TrackingUniverseSeated || m_trackingUniverse == vr::TrackingUniverseRawAndUncalibrated )
    {
        vr::HmdMatrix34_t offsetSeatedCenter;

        // set offsetSeatedCenter to the current angle
        vr::HmdMatrix34_t rotatedSeatedCenter;
        utils::matMul33(
            rotatedSeatedCenter, rotationMatrix, m_seatedCenterForReset );
        utils::matMul33(
            offsetSeatedCenter, rotatedSeatedCenter, orientationMatrix );
        // fill in matrix coordinates for basis universe zero point
        offsetSeatedCenter.m[0][3] = m_seatedCenterForReset.m[0][3];
        offsetSeatedCenter.m[1][3] = m_seatedCenterForReset.m[1][3];
        offsetSeatedCenter.m[2][3] = m_seatedCenterForReset.m[2][3];

        // move offsetSeatedCenter to the current offsets
        offsetSeatedCenter.m[0][3]
            += m_seatedCenterForReset.m[0][0] * m_offsetX;
        offsetSeatedCenter.m[1][3]
            += m_seatedCenterForReset.m[1][0] * m_offsetX;
        offsetSeatedCenter.m[2][3]
            += m_seatedCenterForReset.m[2][0] * m_offsetX;

        offsetSeatedCenter.m[0][3]
            += m_seatedCenterForReset.m[0][1] * m_offsetY;
        offsetSeatedCenter.m[1][3]
            += m_seatedCenterForReset.m[1][1] * m_offsetY;
        offsetSeatedCenter.m[2][3]
            += m_seatedCenterForReset.m[2][1] * m_offsetY;

        offsetSeatedCenter.m[0][3]
            += m_seatedCenterForReset.m[0][2] * m_offsetZ;
        offsetSeatedCenter.m[1][3]
            += m_seatedCenterForReset.m[1][2] * m_offsetZ;
        offsetSeatedCenter.m[2][3]
            += m_seatedCenterForReset.m[2][2] * m_offsetZ;

        vr::HmdMatrix34_t seatedYawOnly
            = quaternion::yawOnly( offsetSeatedCenter );
        vr::VRChaperoneSetup()->SetWorkingSeatedZeroPoseToRawTrackingPose(
            &seatedYawOnly );
        m_orientedSeatedZeroPose = offsetSeatedCenter;
        m_orientedSeatedActive = true;
    }

    // Center Marker for playspace.
    if ( parent->m_chaperoneTabController.m_centerMarkerOverlayNeedsUpdate )
    {
        // The marker sits at the raw play center, so its pose in the space
        // is the inverse of the space center applied to the reset center.
        // Pitch and roll only reach the runtime through the transforms.
        vr::HmdMatrix34_t appliedUniverseCenter
            = hasTiltOffset() && chaperoneTransformsValid()
                  ? offsetUniverseCenter
                  : quaternion::yawOnly( offsetUniverseCenter );
        vr::HmdMatrix34_t universeCenterInverse
            = quaternion::invertRigid( appliedUniverseCenter );

        // Set Up orientation properly away from raw center
        utils::matMul33( m_offsetmatrix,
                         m_universeCenterForReset,
                         utils::k_forwardUpMatrix );

        vr::HmdMatrix34_t finalmatrix;
        utils::matMul33( finalmatrix, universeCenterInverse, m_offsetmatrix );
        for ( unsigned i = 0; i < 3; i++ )
        {
            finalmatrix.m[i][3] = universeCenterInverse.m[i][3];
            for ( unsigned j = 0; j < 3; j++ )
            {
                finalmatrix.m[i][3] += universeCenterInverse.m[i][j]
                                       * m_universeCenterForReset.m[j][3];
            }
        }
        if ( m_trackingUniverse == vr::TrackingUniverseSeated )
        {
            vr::HmdMatrix34_t temp;
            vr::VRChaperoneSetup()->GetWorkingSeatedZeroPoseToRawTrackingPose(
                &temp );
            finalmatrix.m[1][3] += temp.m[1][3];
        }

        parent->m_chaperoneTabController.updateCenterMarkerOverlay(
            &finalmatrix );
    }

    // The universe only stores yaw, pitch and roll are applied on top
    // through the runtime's transforms once the preview is showing
    vr::HmdMatrix34_t standingYawOnly
        = quaternion::yawOnly( offsetUniverseCenter );
    vr::VRChaperoneSetup()->SetWorkingStandingZeroPoseToRawTrackingPose(
        &standingYawOnly );

    vr::VRChaperoneSetup()->ShowWorkingSetPreview();

    m_orientedStandingZeroPose = offsetUniverseCenter;
    applyOrientationTransforms();

    if ( m_collisionBoundsCountForReset > 0 )
    {
        parent->chaperoneUtils().loadChaperoneData( false );
    }

    m_oldOffsetX = m_offsetX;
    m_oldOffsetY = m_offsetY;
    m_oldOffsetZ = m_offsetZ;
    m_oldRoll = m_roll;
    m_oldPitch = m_pitch;
    m_oldYaw = m_yaw;
    m_oldRotation = m_rotation;
}

void MoveCenterTabController::eventLoopTick(
    vr::ETrackingUniverseOrigin universe,
    vr::TrackedDevicePose_t* devicePoses )

{
    // detect if room setup is running
    if ( universe == vr::TrackingUniverseRawAndUncalibrated
         && vr::VRApplications()->GetApplicationProcessId(
                "openvr.tool.steamvr_room_setup" )
                != 0 )
    {
        if ( !m_roomSetupModeDetected )
        {
            m_roomSetupModeDetected = true;

            // give up on any pending zero offsets so they aren't applied in
            // the middle of room setup.
            m_pendingZeroOffsets = false;

            qInfo() << "room setup ENTRY detected";
            vr::VRChaperoneSetup()->HideWorkingSetPreview();
            reset();
            vr::VRChaperoneSetup()->RevertWorkingCopy();
        }
        setTrackingUniverse( int( universe ) );
        return;
    }

    // detect entering seated mode
    if ( universe == vr::TrackingUniverseSeated && !m_seatedModeDetected )
    {
        m_seatedModeDetected = true;
        qInfo() << "seated mode ENTRY detected";
    }

    // detect exiting seated mode
    if ( universe == vr::TrackingUniverseStanding && m_seatedModeDetected )
    {
        m_seatedModeDetected = false;
        reset();
        qInfo() << "seated mode EXIT detected";
    }

    // If we're trying to redifine the origin point, but can't becaues of
    // bad chaperone calibration, we keep trying and hold off on motion
    // features until we get ChaperoneCalibrationState_OK

    // if we were in room setup, but got this far in the loop, universe is
    // no longer raw mode and we detect room setup exit and zeroOffsets() to
    // apply new setup.

    if ( m_pendingZeroOffsets || ( m_roomSetupModeDetected ) )
    {
        zeroOffsets();
        // m_roomSetupModeDetected is set to false in zeroOffsets() if it's
        // successful.
        return;
    }
    setTrackingUniverse( int( universe ) );

    // get current space rotation in radians
    double angle = m_rotation * k_centidegreesToRadians;

    // hmd rotations stats counting doesn't need to be smooth, so we
    // skip some frames for performance
    if ( m_hmdRotationStatsUpdateCounter >= k_hmdRotationCounterUpdateRate )
    {
        // device pose index 0 is always the hmd
        updateHmdRotationCounter( devicePoses[0], angle );
        m_hmdRotationStatsUpdateCounter = 0;
    }
    else
    {
        m_hmdRotationStatsUpdateCounter++;
    }

    // only update dynamic motion if the dash is closed
    if ( !parent->isDashboardVisible() )
    {
        // detect new dash closed
        if ( m_dashWasOpenPreviousFrame )
        {
            // reset velocity time points on dash closed so we don't
            // factor in the time motion was paused during the open dash
            m_lastDragUpdateTimePoint = std::chrono::steady_clock::now();
            m_lastGravityUpdateTimePoint = std::chrono::steady_clock::now();
        }

        // force chaperone bounds visible if turn or drag settings
        // require
        if ( dragBounds()
             && m_activeDragHand != vr::TrackedControllerRole_Invalid )
        {
            vr::VRChaperone()->ForceBoundsVisible( true );
        }
        else if ( turnBounds()
                  && m_activeTurnHand != vr::TrackedControllerRole_Invalid )
        {
            vr::VRChaperone()->ForceBoundsVisible( true );
        }
        // only set back to default every frame if setting is enabled
        else if ( turnBounds() || dragBounds() )
        {
            vr::VRChaperone()->ForceBoundsVisible(
                parent->m_chaperoneTabController.forceBounds() );
        }

        // Smooth turn motion can cause sim-sickness so we check if the
        // user wants to skip frames to reduce vection. We use the
        // factor squared because of logarithmic human perception.
        if ( m_turnComfortFrameSkipCounter >= static_cast<unsigned>(
                 ( turnComfortFactor() * turnComfortFactor() ) ) )
        {
            updateHandTurn();
            m_turnComfortFrameSkipCounter = 0;
        }
        else
        {
            m_turnComfortFrameSkipCounter++;
        }

        // Smooth drag motion can cause sim-sickness so we check if the
        // user wants to skip frames to reduce vection. We use the
        // factor squared because of logarithmic human perception.
        if ( m_dragComfortFrameSkipCounter >= static_cast<unsigned>(
                 ( dragComfortFactor() * dragComfortFactor() ) ) )
        {
            updateHandDrag();
            m_lastDragUpdateTimePoint = std::chrono::steady_clock::now();
            m_dragComfortFrameSkipCounter = 0;
        }
        else
        {
            m_dragComfortFrameSkipCounter++;
        }

        updateHandOrient();

        if ( m_gravityActive
             && m_activeDragHand == vr::TrackedControllerRole_Invalid )
        {
            updateGravity();
            m_lastGravityUpdateTimePoint = std::chrono::steady_clock::now();
        }
        m_dashWasOpenPreviousFrame = false;
    }
    else
    {
        // dash is open this frame
        m_dashWasOpenPreviousFrame = true;
    }
    updateSpace();
}

} // namespace advsettings
