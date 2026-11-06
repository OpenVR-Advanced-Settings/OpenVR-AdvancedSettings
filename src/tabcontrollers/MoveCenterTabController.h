
#pragma once

#include <QObject>
#include <QStringList>
#include <QTimer>
#include <openvr.h>
#include <chrono>
#include <vector>
#include <qmath.h>
#include "../utils/Matrix.h"
#include "../utils/FrameRateUtils.h"
#include "../settings/settings_object.h"

class QQuickWindow;
// application namespace
namespace advsettings
{
// forward declaration
constexpr double k_centidegreesToRadians = M_PI / 18000.0;
constexpr double k_radiansToCentidegrees = 18000.0 / M_PI;
constexpr double k_quaternionInvalidValue = -1000.0;
constexpr double k_quaternionUnderIsInvalidValueThreshold = -900.0;
constexpr double k_terminalVelocity_mps = 50.0;
// k_frictionHalt_mps must be sufficiently small to allow a single tick of
// gravity through
constexpr double k_frictionHalt_mps = 0.0000001;
// give the max offset a buffer to avoid crossing when traveling at astronomical
// velocities
constexpr double k_maxOpenvrWorkingSetOffest = 39900.0;
constexpr double k_maxOpenvrCommitOffset = 990.0;
constexpr double k_maxOvrasUniverseCenteredTurningOffset = 25000.0;
//Based on Some RE this is the fallback universe for IMU only tracking universe, it should be constant
constexpr uint64_t k_vrlinkFallbackUniverse = 424242;

class OverlayController;

struct OffsetProfile : settings::ISettingsObject
{
    std::string profileName;
    float offsetX = 0.0f;
    float offsetY = 0.0f;
    float offsetZ = 0.0f;
    int rotation = 0;

    virtual std::string settingsName() const override
    {
        return "MoveCenterTabController::OffsetProfile";
    }

    virtual settings::SettingsObjectData saveSettings() const override
    {
        settings::SettingsObjectData o;

        o.addValue( profileName );
        o.addValue( static_cast<double>( offsetX ) );
        o.addValue( static_cast<double>( offsetY ) );
        o.addValue( static_cast<double>( offsetZ ) );

        o.addValue( rotation );

        return o;
    }

    virtual void loadSettings( settings::SettingsObjectData& obj ) override
    {
        profileName = ( obj.getNextValueOrDefault( "" ) );
        offsetX = static_cast<float>( obj.getNextValueOrDefault( 0.0 ) );
        offsetY = static_cast<float>( obj.getNextValueOrDefault( 0.0 ) );
        offsetZ = static_cast<float>( obj.getNextValueOrDefault( 0.0 ) );

        rotation = obj.getNextValueOrDefault( 0 );
    }
};

// Chaperone state as it was when OVRAS launched, before we change anything
struct InitialPose
{
    bool valid = false;
    uint64_t universeId = 0;
    vr::ETrackingUniverseOrigin trackingSpace = vr::TrackingUniverseStanding;
    vr::ChaperoneCalibrationState calibrationState
        = vr::ChaperoneCalibrationState_OK;
    vr::HmdMatrix34_t standingZeroPose = { { { 1.0f, 0.0f, 0.0f, 0.0f },
                                             { 0.0f, 1.0f, 0.0f, 0.0f },
                                             { 0.0f, 0.0f, 1.0f, 0.0f } } };
    vr::HmdMatrix34_t seatedZeroPose = { { { 1.0f, 0.0f, 0.0f, 0.0f },
                                           { 0.0f, 1.0f, 0.0f, 0.0f },
                                           { 0.0f, 0.0f, 1.0f, 0.0f } } };
    std::vector<vr::HmdQuad_t> collisionBounds;
    float playAreaSizeX = 0.0f;
    float playAreaSizeZ = 0.0f;
};

class MoveCenterTabController : public QObject
{
    Q_OBJECT
    Q_PROPERTY( int trackingUniverse READ trackingUniverse WRITE
                    setTrackingUniverse NOTIFY trackingUniverseChanged )
    Q_PROPERTY(
        float offsetX READ offsetX WRITE setOffsetX NOTIFY offsetXChanged )
    Q_PROPERTY(
        float offsetY READ offsetY WRITE setOffsetY NOTIFY offsetYChanged )
    Q_PROPERTY(
        float offsetZ READ offsetZ WRITE setOffsetZ NOTIFY offsetZChanged )
    Q_PROPERTY( float offsetRoll READ offsetRoll WRITE setOffsetRoll NOTIFY
                    offsetRollChanged )
    Q_PROPERTY( float offsetPitch READ offsetPitch WRITE setOffsetPitch NOTIFY
                    offsetPitchChanged )
    Q_PROPERTY( float offsetYaw READ offsetYaw WRITE setOffsetYaw NOTIFY
                    offsetYawChanged )
    Q_PROPERTY(
        int rotation READ rotation WRITE setRotation NOTIFY rotationChanged )
    Q_PROPERTY( int tempRotation READ tempRotation WRITE setTempRotation NOTIFY
                    tempRotationChanged )
    Q_PROPERTY( int snapTurnAngle READ snapTurnAngle WRITE setSnapTurnAngle
                    NOTIFY snapTurnAngleChanged )
    Q_PROPERTY( int smoothTurnRate READ smoothTurnRate WRITE setSmoothTurnRate
                    NOTIFY smoothTurnRateChanged )
    Q_PROPERTY( int frictionPercent READ frictionPercent WRITE
                    setFrictionPercent NOTIFY frictionPercentChanged )
    Q_PROPERTY( bool moveShortcutRight READ moveShortcutRight WRITE
                    setMoveShortcutRight NOTIFY moveShortcutRightChanged )
    Q_PROPERTY( bool moveShortcutLeft READ moveShortcutLeft WRITE
                    setMoveShortcutLeft NOTIFY moveShortcutLeftChanged )
    Q_PROPERTY( bool moveShortcutCustom READ moveShortcutCustom WRITE
                    setMoveShortcutCustom NOTIFY moveShortcutCustomChanged )
    Q_PROPERTY( QString leftDragDevice READ leftDragDevice WRITE
                    setLeftDragDevice NOTIFY leftDragDeviceChanged )
    Q_PROPERTY( QString rightDragDevice READ rightDragDevice WRITE
                    setRightDragDevice NOTIFY rightDragDeviceChanged )
    Q_PROPERTY( QString customDragDevice READ customDragDevice WRITE
                    setCustomDragDevice NOTIFY customDragDeviceChanged )
    Q_PROPERTY( bool orientShortcutRight READ orientShortcutRight WRITE
                    setOrientShortcutRight NOTIFY orientShortcutRightChanged )
    Q_PROPERTY( bool orientShortcutLeft READ orientShortcutLeft WRITE
                    setOrientShortcutLeft NOTIFY orientShortcutLeftChanged )
    Q_PROPERTY( bool orientShortcutCustom READ orientShortcutCustom WRITE
                    setOrientShortcutCustom NOTIFY orientShortcutCustomChanged )
    Q_PROPERTY( QString leftOrientDevice READ leftOrientDevice WRITE
                    setLeftOrientDevice NOTIFY leftOrientDeviceChanged )
    Q_PROPERTY( QString rightOrientDevice READ rightOrientDevice WRITE
                    setRightOrientDevice NOTIFY rightOrientDeviceChanged )
    Q_PROPERTY( QString customOrientDevice READ customOrientDevice WRITE
                    setCustomOrientDevice NOTIFY customOrientDeviceChanged )
    Q_PROPERTY( bool turnBindLeft READ turnBindLeft WRITE setTurnBindLeft NOTIFY
                    turnBindLeftChanged )
    Q_PROPERTY( bool turnBindRight READ turnBindRight WRITE setTurnBindRight
                    NOTIFY turnBindRightChanged )
    Q_PROPERTY( bool dragBounds READ dragBounds WRITE setDragBounds NOTIFY
                    dragBoundsChanged )
    Q_PROPERTY( bool turnBounds READ turnBounds WRITE setTurnBounds NOTIFY
                    turnBoundsChanged )
    Q_PROPERTY( bool frameDashboardFix READ frameDashboardFix WRITE
                    setFrameDashboardFix NOTIFY frameDashboardFixChanged )
    Q_PROPERTY( unsigned dragComfortFactor READ dragComfortFactor WRITE
                    setDragComfortFactor NOTIFY dragComfortFactorChanged )
    Q_PROPERTY( unsigned turnComfortFactor READ turnComfortFactor WRITE
                    setTurnComfortFactor NOTIFY turnComfortFactorChanged )
    Q_PROPERTY( bool heightToggle READ heightToggle WRITE setHeightToggle NOTIFY
                    heightToggleChanged )
    Q_PROPERTY( float heightToggleOffset READ heightToggleOffset WRITE
                    setHeightToggleOffset NOTIFY heightToggleOffsetChanged )
    Q_PROPERTY( float gravityStrength READ gravityStrength WRITE
                    setGravityStrength NOTIFY gravityStrengthChanged )
    Q_PROPERTY( float flingStrength READ flingStrength WRITE setFlingStrength
                    NOTIFY flingStrengthChanged )
    Q_PROPERTY( bool gravityActive READ gravityActive WRITE setGravityActive
                    NOTIFY gravityActiveChanged )
    Q_PROPERTY( bool momentumSave READ momentumSave WRITE setMomentumSave NOTIFY
                    momentumSaveChanged )
    Q_PROPERTY( bool lockXToggle READ lockXToggle WRITE setLockX NOTIFY
                    requireLockXChanged )
    Q_PROPERTY( bool lockYToggle READ lockYToggle WRITE setLockY NOTIFY
                    requireLockYChanged )
    Q_PROPERTY( bool lockZToggle READ lockZToggle WRITE setLockZ NOTIFY
                    requireLockZChanged )
    Q_PROPERTY( bool lockRollToggle READ lockRollToggle WRITE setLockRoll NOTIFY
                    requireLockRollChanged )
    Q_PROPERTY( bool lockPitchToggle READ lockPitchToggle WRITE setLockPitch
                    NOTIFY requireLockPitchChanged )
    Q_PROPERTY( bool lockYawToggle READ lockYawToggle WRITE setLockYaw NOTIFY
                    requireLockYawChanged )
    Q_PROPERTY(
        bool showLogMatricesButton READ showLogMatricesButton WRITE
            setShowLogMatricesButton NOTIFY showLogMatricesButtonChanged )
    Q_PROPERTY(
        bool universeCenteredRotation READ universeCenteredRotation WRITE
            setUniverseCenteredRotation NOTIFY universeCenteredRotationChanged )
    Q_PROPERTY(
        float dragMult READ dragMult WRITE setDragMult NOTIFY dragMultChanged )

private:
    OverlayController* parent;

    int m_trackingUniverse = static_cast<int>( vr::TrackingUniverseStanding );
    bool m_chaperoneBasisAcquired = false;
    bool m_initComplete = false;
    float m_offsetX = 0.0f;
    float m_offsetY = 0.0f;
    float m_offsetZ = 0.0f;
    float m_oldOffsetX = 0.0f;
    float m_oldOffsetY = 0.0f;
    float m_oldOffsetZ = 0.0f;
    float m_roll = 0.0f;
    float m_pitch = 0.0f;
    float m_yaw = 0.0f;
    float m_oldRoll = 0.0f;
    float m_oldPitch = 0.0f;
    float m_oldYaw = 0.0f;
    int m_rotation = 0;
    int m_oldRotation = 0;
    int m_tempRotation = 0;
    bool m_moveShortcutRightPressed = false;
    bool m_moveShortcutLeftPressed = false;
    vr::TrackedDeviceIndex_t m_activeMoveController;
    float m_lastControllerPosition[3];
    bool m_heightToggle = false;
    float m_gravityFloor = 0.0f;
    bool m_ignoreChaperoneState = false;
    // Set lastHandQuaternion.w to -1000.0 when last hand is invalid.
    vr::HmdQuaternion_t m_lastHandQuaternion
        = { k_quaternionInvalidValue, 0.0, 0.0, 0.0 };
    vr::HmdQuaternion_t m_handQuaternion;
    // Set lastHmdQuaternion.w to -1000.0 when last hmd pose is invalid.
    vr::HmdQuaternion_t m_lastHmdQuaternion
        = { k_quaternionInvalidValue, 0.0, 0.0, 0.0 };
    vr::HmdQuaternion_t m_hmdQuaternion;
    double m_hmdYawTotal = 0.0;
    double m_hmdYawOld = 0.0;
    int m_hmdYawTurnCount = 0;
    // Which drag source currently drives the space. Every bind of a hand
    // drives that hand's source.
    enum class DragSource
    {
        None,
        LeftHand,
        RightHand,
        Custom,
    };
    DragSource m_activeDragSource = DragSource::None;
    DragSource m_lastDragSource = DragSource::None;
    // When each source was last pressed, a release falls back to the most
    // recently pressed source that is still held
    unsigned m_dragPressCounter = 0;
    unsigned m_leftDragPressOrder = 0;
    unsigned m_rightDragPressOrder = 0;
    unsigned m_customDragPressOrder = 0;
    // Override device of the active drag bind, looked up when it changes
    bool m_dragOverrideActive = false;
    bool m_dragOverrideDirty = false;
    vr::TrackedDeviceIndex_t m_dragOverrideDeviceIndex
        = vr::k_unTrackedDeviceIndexInvalid;
    vr::ETrackedControllerRole m_activeTurnHand
        = vr::TrackedControllerRole_Invalid;
    vr::ETrackedControllerRole m_lastRotateHand
        = vr::TrackedControllerRole_Invalid;
    // Which orient bind currently drives the space
    enum class OrientSource
    {
        None,
        LeftHand,
        RightHand,
        Custom,
    };
    OrientSource m_activeOrientSource = OrientSource::None;
    OrientSource m_lastOrientSource = OrientSource::None;
    // Override device of the active orient bind, looked up when it activates
    bool m_orientOverrideActive = false;
    vr::TrackedDeviceIndex_t m_orientOverrideDeviceIndex
        = vr::k_unTrackedDeviceIndexInvalid;
    // Orient hand raw pose from the last update
    vr::HmdMatrix34_t m_lastOrientHandMatrix
        = { { { 1.0f, 0.0f, 0.0f, 0.0f },
              { 0.0f, 1.0f, 0.0f, 0.0f },
              { 0.0f, 0.0f, 1.0f, 0.0f } } };
    bool m_lastOrientHandValid = false;
    bool m_leftHandDragPressed = false;
    bool m_rightHandDragPressed = false;
    bool m_overrideLeftHandDragPressed = false;
    bool m_overrideRightHandDragPressed = false;
    bool m_customDragPressed = false;
    bool m_leftHandTurnPressed = false;
    bool m_rightHandTurnPressed = false;
    bool m_overrideLeftHandTurnPressed = false;
    bool m_overrideRightHandTurnPressed = false;
    bool m_swapDragToLeftHandPressed = false;
    bool m_swapDragToRightHandPressed = false;
    bool m_swapDragToLeftHandActivated = false;
    bool m_swapDragToRightHandActivated = false;
    bool m_leftHandOrientPressed = false;
    bool m_rightHandOrientPressed = false;
    bool m_customOrientPressed = false;
    bool m_gravityActive = false;
    bool m_gravityReversed = false;
    bool m_pendingZeroOffsets = true;
    bool m_dashWasOpenPreviousFrame = false;
    // Space is parked at the universe center while the dashboard is open
    bool m_atDashboardOrigin = false;
    bool m_roomSetupModeDetected = false;
    bool m_seatedModeDetected = false;
    unsigned settingsUpdateCounter = 0;
    int m_hmdRotationStatsUpdateCounter = 0;
    unsigned m_dragComfortFrameSkipCounter = 0;
    unsigned m_turnComfortFrameSkipCounter = 0;
    int m_recenterStages = 0;
    int m_chaperoneHasCommit = false;
    int m_openXRSkip = 0;

    // Matrix used For Center Marker
    vr::HmdMatrix34_t m_offsetmatrix = utils::k_forwardUpMatrix;

    // Full zero poses including pitch and roll, re-applied through
    // ovr_paths_wrapper since the chaperone universe only stores yaw
    vr::HmdMatrix34_t m_orientedStandingZeroPose
        = { { { 1.0f, 0.0f, 0.0f, 0.0f },
              { 0.0f, 1.0f, 0.0f, 0.0f },
              { 0.0f, 0.0f, 1.0f, 0.0f } } };
    vr::HmdMatrix34_t m_orientedSeatedZeroPose
        = { { { 1.0f, 0.0f, 0.0f, 0.0f },
              { 0.0f, 1.0f, 0.0f, 0.0f },
              { 0.0f, 0.0f, 1.0f, 0.0f } } };
    bool m_orientedSeatedActive = false;

    // Whether the transforms ovr_paths_wrapper writes match what the runtime
    // uses, checked once
    enum class ChaperoneTransformsState
    {
        Unchecked,
        Valid,
        Invalid,
    };
    ChaperoneTransformsState m_chaperoneTransformsState
        = ChaperoneTransformsState::Unchecked;
    // Generous, the values should match exactly
    static constexpr float k_chaperoneTransformTolerance = 1e-3f;

    double m_velocity[3] = { 0.0, 0.0, 0.0 };
    std::chrono::steady_clock::time_point m_lastGravityUpdateTimePoint;
    std::chrono::steady_clock::time_point m_lastDragUpdateTimePoint;
    std::vector<vr::HmdQuad_t> m_collisionBoundsForReset;
    uint32_t m_collisionBoundsCountForReset = 0;
    vr::HmdMatrix34_t m_universeCenterForReset
        = { { { 1.0f, 0.0f, 0.0f, 0.0f },
              { 0.0f, 1.0f, 0.0f, 0.0f },
              { 0.0f, 0.0f, 1.0f, 0.0f } } };
    vr::HmdMatrix34_t m_seatedCenterForReset
        = { { { 1.0f, 0.0f, 0.0f, 0.0f },
              { 0.0f, 1.0f, 0.0f, 0.0f },
              { 0.0f, 0.0f, 1.0f, 0.0f } } };
    // vr::HmdQuad_t* m_collisionBoundsForOffset;
    // void updateCollisionBoundsForOffset();

    InitialPose m_initialPose;
    void captureInitialPose();

    void applyZeroResetRecenter();
    bool frameDashboardFixApplies() const;

    void updateHmdRotationCounter( vr::TrackedDevicePose_t hmdPose,
                                   double angle );
    void updateHandDrag();
    bool dragActive() const;
    bool dragSourceHeld( DragSource source ) const;
    void updateDragBind( bool& pressed, bool active, DragSource source );
    void pressDragSource( DragSource source );
    void releaseDragSource();
    void resolveDragDevice( DragSource source );
    void updateHandTurn();
    void updateHandOrient();
    void setActiveOrientSource( OrientSource source );
    void releaseOrientSource( OrientSource source );
    vr::TrackedDeviceIndex_t orientSourceDeviceIndex() const;
    void updateGravity();
    void updateSpace( bool forceUpdate = false );
    vr::HmdMatrix34_t orientationOffsetMatrix() const;
    bool hasTiltOffset() const;
    bool chaperoneTransformsValid();
    void applyOrientationTransforms();
    void clampVelocity( double* velocity );
    void applyChaperoneResetData();
    // void saveUncommittedChaperone();
    void outputLogHmdMatrix( vr::HmdMatrix34_t hmdMatrix );

    std::vector<OffsetProfile> m_offsetProfiles;

public:
    void initStage1();
    void initStage2( OverlayController* parent );

    bool isFrameHmd() const;

    const InitialPose& initialPose() const
    {
        return m_initialPose;
    }

    void eventLoopTick( vr::ETrackingUniverseOrigin universe,
                        vr::TrackedDevicePose_t* devicePoses );
    //Frame specific fn's
    void moveToOrigin();
    void returnFromOrigin();

    float offsetX() const;
    float offsetY() const;
    float offsetZ() const;
    float offsetRoll() const;
    float offsetPitch() const;
    float offsetYaw() const;
    int rotation() const;
    int tempRotation() const;
    int snapTurnAngle() const;
    int smoothTurnRate() const;
    int frictionPercent() const;
    bool moveShortcutRight() const;
    bool moveShortcutLeft() const;
    bool moveShortcutCustom() const;
    QString leftDragDevice() const;
    QString rightDragDevice() const;
    QString customDragDevice() const;
    bool orientShortcutRight() const;
    bool orientShortcutLeft() const;
    bool orientShortcutCustom() const;
    QString leftOrientDevice() const;
    QString rightOrientDevice() const;
    QString customOrientDevice() const;
    bool turnBindRight() const;
    bool turnBindLeft() const;
    bool dragBounds() const;
    bool turnBounds() const;
    bool frameDashboardFix() const;
    int dragComfortFactor() const;
    int turnComfortFactor() const;
    bool heightToggle() const;
    float heightToggleOffset() const;
    float gravityStrength() const;
    float flingStrength() const;
    float dragMult() const;
    bool gravityActive() const;
    bool momentumSave() const;
    bool lockXToggle() const;
    bool lockYToggle() const;
    bool lockZToggle() const;
    bool lockRollToggle() const;
    bool lockPitchToggle() const;
    bool lockYawToggle() const;
    bool showLogMatricesButton() const;
    // bool allowExternalEdits() const;
    bool universeCenteredRotation() const;
    bool isInitComplete() const;
    double getHmdYawTotal();
    void resetHmdYawTotal();
    void incomingZeroReset();
    uint64_t m_previousUniverseId = 0;
    void setBoundsBasisHeight( float newHeight );
    float getBoundsBasisMaxY();

    void updateChaperoneResetData();

    void reloadOffsetProfiles();
    void saveOffsetProfiles();
    Q_INVOKABLE unsigned getOffsetProfileCount();
    Q_INVOKABLE QString getOffsetProfileName( unsigned index );

    // Display names of the currently connected wearable tracked devices.
    Q_INVOKABLE QStringList getTrackedDeviceList();

    void addOffset( float offset[3] );

    // actions:
    void leftHandSpaceDrag( bool leftHandDragActive );
    void rightHandSpaceDrag( bool rightHandDragActive );
    void optionalOverrideLeftHandSpaceDrag( bool overrideLeftHandDragActive );
    void optionalOverrideRightHandSpaceDrag( bool overrideRightHandDragActive );
    void leftHandSpaceTurn( bool leftHandTurnActive );
    void rightHandSpaceTurn( bool rightHandTurnActive );
    void optionalOverrideLeftHandSpaceTurn( bool overrideLeftHandTurnActive );
    void optionalOverrideRightHandSpaceTurn( bool overrideRightHandTurnActive );
    void swapSpaceDragToLeftHandOverride( bool swapDragToLeftHandActive );
    void swapSpaceDragToRightHandOverride( bool swapDragToRightHandActive );
    void customSpaceDrag( bool customDragActive );
    void leftHandSpaceOrient( bool leftHandOrientActive );
    void rightHandSpaceOrient( bool rightHandOrientActive );
    void customSpaceOrient( bool customOrientActive );
    void gravityToggleAction( bool gravityToggleJustPressed );
    void gravityReverseAction( bool gravityReverseHeld );
    void heightToggleAction( bool heightToggleJustPressed );
    void resetOffsets( bool resetOffsetsJustPressed );
    void applyOffsets( bool applyOffsetsJustPressed );
    void snapTurnLeft( bool snapTurnLeftJustPressed );
    void snapTurnRight( bool snapTurnRightJustPressed );
    void smoothTurnLeft( bool smoothTurnLeftActive );
    void smoothTurnRight( bool smoothTurnRightActive );
    void xAxisLockToggle( bool xAxisLockToggleJustPressed );
    void yAxisLockToggle( bool yAxisLockToggleJustPressed );
    void zAxisLockToggle( bool zAxisLockToggleJustPressed );

public slots:
    int trackingUniverse() const;
    void setTrackingUniverse( int value, bool notify = true );

    void setOffsetX( float value, bool notify = true );
    void setOffsetY( float value, bool notify = true );
    void setOffsetZ( float value, bool notify = true );

    void setOffsetRoll( float value, bool notify = true );
    void setOffsetPitch( float value, bool notify = true );
    void setOffsetYaw( float value, bool notify = true );

    void setRotation( int value, bool notify = true );
    void setTempRotation( int value, bool notify = true );
    void setSnapTurnAngle( int value, bool notify = true );
    void setSmoothTurnRate( int value, bool notify = true );
    void setFrictionPercent( int value, bool notify = true );

    void setMoveShortcutRight( bool value, bool notify = true );
    void setMoveShortcutLeft( bool value, bool notify = true );
    void setMoveShortcutCustom( bool value, bool notify = true );
    void setLeftDragDevice( QString value, bool notify = true );
    void setRightDragDevice( QString value, bool notify = true );
    void setCustomDragDevice( QString value, bool notify = true );
    void setOrientShortcutRight( bool value, bool notify = true );
    void setOrientShortcutLeft( bool value, bool notify = true );
    void setOrientShortcutCustom( bool value, bool notify = true );
    void setLeftOrientDevice( QString value, bool notify = true );
    void setRightOrientDevice( QString value, bool notify = true );
    void setCustomOrientDevice( QString value, bool notify = true );
    void setTurnBindRight( bool value, bool notify = true );
    void setTurnBindLeft( bool value, bool notify = true );
    void setDragComfortFactor( int value, bool notify = true );
    void setTurnComfortFactor( int value, bool notify = true );
    void setDragBounds( bool value, bool notify = true );
    void setTurnBounds( bool value, bool notify = true );
    void setFrameDashboardFix( bool value, bool notify = true );
    void setHeightToggle( bool value, bool notify = true );
    void setHeightToggleOffset( float value, bool notify = true );
    void setGravityStrength( float value, bool notify = true );
    void setFlingStrength( float value, bool notify = true );
    void setDragMult( float value, bool notify = true );
    void setGravityActive( bool value, bool notify = true );
    void setMomentumSave( bool value, bool notify = true );

    void modOffsetX( float value, bool notify = true );
    void modOffsetY( float value, bool notify = true );
    void modOffsetZ( float value, bool notify = true );

    void modOffsetRoll( float value, bool notify = true );
    void modOffsetPitch( float value, bool notify = true );
    void modOffsetYaw( float value, bool notify = true );

    void setLockX( bool value, bool notify = true );
    void setLockY( bool value, bool notify = true );
    void setLockZ( bool value, bool notify = true );
    void setLockRoll( bool value, bool notify = true );
    void setLockPitch( bool value, bool notify = true );
    void setLockYaw( bool value, bool notify = true );
    void setShowLogMatricesButton( bool value, bool notify = true );
    // void setAllowExternalEdits( bool value, bool notify = true );
    void setUniverseCenteredRotation( bool value, bool notify = true );

    void shutdown();
    void reset();
    void outputLogPoses();
    void zeroOffsets();
    void sendSeatedRecenter();

    void addOffsetProfile( QString name );
    void applyOffsetProfile( unsigned index );
    void deleteOffsetProfile( unsigned index );
    void addCurOffsetAsCenter();

signals:
    void trackingUniverseChanged( int value );
    void offsetXChanged( float value );
    void offsetYChanged( float value );
    void offsetZChanged( float value );
    void offsetRollChanged( float value );
    void offsetPitchChanged( float value );
    void offsetYawChanged( float value );
    void rotationChanged( int value );
    void tempRotationChanged( int value );
    void snapTurnAngleChanged( int value );
    void smoothTurnRateChanged( int value );
    void frictionPercentChanged( int value );
    void moveShortcutRightChanged( bool value );
    void moveShortcutLeftChanged( bool value );
    void moveShortcutCustomChanged( bool value );
    void leftDragDeviceChanged( QString value );
    void rightDragDeviceChanged( QString value );
    void customDragDeviceChanged( QString value );
    void orientShortcutRightChanged( bool value );
    void orientShortcutLeftChanged( bool value );
    void orientShortcutCustomChanged( bool value );
    void leftOrientDeviceChanged( QString value );
    void rightOrientDeviceChanged( QString value );
    void customOrientDeviceChanged( QString value );
    void turnBindRightChanged( bool value );
    void turnBindLeftChanged( bool value );
    void dragBoundsChanged( bool value );
    void turnBoundsChanged( bool value );
    void frameDashboardFixChanged( bool value );
    void dragComfortFactorChanged( int value );
    void turnComfortFactorChanged( int value );
    void heightToggleChanged( bool value );
    void heightToggleOffsetChanged( float value );
    void gravityStrengthChanged( float value );
    void flingStrengthChanged( float value );
    void dragMultChanged( float value );
    void gravityActiveChanged( bool value );
    void momentumSaveChanged( bool value );
    void requireLockXChanged( bool value );
    void requireLockYChanged( bool value );
    void requireLockZChanged( bool value );
    void requireLockRollChanged( bool value );
    void requireLockPitchChanged( bool value );
    void requireLockYawChanged( bool value );
    void showLogMatricesButtonChanged( bool value );
    void universeCenteredRotationChanged( bool value );
    void offsetProfilesUpdated();
};

} // namespace advsettings
