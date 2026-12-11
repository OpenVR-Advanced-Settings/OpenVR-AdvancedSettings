#include "FixFloorTabController.h"
#include <QQuickWindow>
#include <QtLogging>
#include <QtDebug>
#include "../openvr/ivr_chaperone_internal.h"
#include "../openvr/ivr_mailbox.h"
#include "../overlaycontroller.h"
#include "../application_strings.h"
#include "../settings/settings.h"

// application namespace
namespace advsettings
{
namespace
{
    // mode 2 is FloorAdjustExisting
    constexpr const char* k_openFloorAdjustMessage
        = "{\"type\":\"vrlink_room_setup\",\"mode\":2}";
    // Undocumented HMD property, true when the HMD supports in-headset room
    // setup
    constexpr auto k_propRoomSetupRequestsBool
        = static_cast<vr::ETrackedDeviceProperty>( 11004 );
} // namespace

void FixFloorTabController::initStage2( OverlayController* var_parent )
{
    this->parent = var_parent;
}

void FixFloorTabController::dashboardLoopTick(
    vr::TrackedDevicePose_t* devicePoses )
{
    if ( state > 0 )
    {
        if ( measurementCount == 0 )
        {
            // Get Controller ids for left/right hand
            auto leftId
                = vr::VRSystem()->GetTrackedDeviceIndexForControllerRole(
                    vr::TrackedControllerRole_LeftHand );
            if ( leftId == vr::k_unTrackedDeviceIndexInvalid )
            {
                statusMessage = "No left controller found.";
                statusMessageTimeout = 2.0;
                emit statusMessageSignal();
                emit measureEndSignal();
                state = 0;
                return;
            }
            auto rightId
                = vr::VRSystem()->GetTrackedDeviceIndexForControllerRole(
                    vr::TrackedControllerRole_RightHand );
            if ( rightId == vr::k_unTrackedDeviceIndexInvalid )
            {
                statusMessage = "No right controller found.";
                statusMessageTimeout = 2.0;
                emit statusMessageSignal();
                emit measureEndSignal();
                state = 0;
                return;
            }
            // Get poses
            vr::TrackedDevicePose_t* leftPose = devicePoses + leftId;
            vr::TrackedDevicePose_t* rightPose = devicePoses + rightId;
            if ( !leftPose->bPoseIsValid || !leftPose->bDeviceIsConnected
                 || leftPose->eTrackingResult != vr::TrackingResult_Running_OK )
            {
                statusMessage = "Left controller tracking problems.";
                statusMessageTimeout = 2.0;
                emit statusMessageSignal();
                emit measureEndSignal();
                state = 0;
                return;
            }
            else if ( !rightPose->bPoseIsValid || !rightPose->bDeviceIsConnected
                      || rightPose->eTrackingResult
                             != vr::TrackingResult_Running_OK )
            {
                statusMessage = "Right controller tracking problems.";
                statusMessageTimeout = 2.0;
                emit statusMessageSignal();
                emit measureEndSignal();
                state = 0;
                return;
            }
            else
            {
                // The controller with the lowest y-pos is the floor fix
                // reference

                if ( leftPose->mDeviceToAbsoluteTracking.m[1][3]
                     < rightPose->mDeviceToAbsoluteTracking.m[1][3] )
                {
                    referenceController = leftId;
                }
                else
                {
                    referenceController = rightId;
                }

                auto& m = devicePoses[referenceController]
                              .mDeviceToAbsoluteTracking.m;
                tempOffsetX = static_cast<double>( m[0][3] );
                tempOffsetY = static_cast<double>( m[1][3] );
                tempOffsetZ = static_cast<double>( m[2][3] );

                /*
                | Intrinsic y-x'-z" rotation matrix:
                | cr*cy+sp*sr*sy | cr*sp*sy-cy*sr | cp*sy |
                | cp*sr          | cp*cr          |-sp    |
                | cy*sp*sr-cr*sy | cr*cy*sp+sr*sy | cp*cy |

                yaw = atan2(cp*sy, cp*cy) [pi, -pi], CCW
                pitch = -asin(-sp) [pi/2, -pi/2]
                roll = atan2(cp*sr, cp*cr) [pi, -pi], CW
                */
                tempRoll = std::atan2( static_cast<double>( m[1][0] ),
                                       static_cast<double>( m[1][1] ) );
                measurementCount = 1;
            }
        }
        else
        {
            measurementCount++;
            auto& m
                = devicePoses[referenceController].mDeviceToAbsoluteTracking.m;

            double rollDiff = std::atan2( static_cast<double>( m[1][0] ),
                                          static_cast<double>( m[1][1] ) )
                              - tempRoll;
            if ( rollDiff > M_PI )
            {
                rollDiff -= 2.0 * M_PI;
            }
            else if ( rollDiff < -M_PI )
            {
                rollDiff += 2.0 * M_PI;
            }
            tempRoll += rollDiff / static_cast<double>( measurementCount );
            if ( tempRoll > M_PI )
            {
                tempRoll -= 2.0 * M_PI;
            }
            else if ( tempRoll < -M_PI )
            {
                tempRoll += 2.0 * M_PI;
            }

            if ( measurementCount >= 25 )
            {
                int type = 0;
                if ( std::abs( tempRoll ) <= M_PI_2 )
                {
                    type = getControllerType( referenceController );
                    if ( type == Controller_Wand )
                    {
                        floorOffsetY = static_cast<float>( tempOffsetY )
                                       - controllerUpOffsetCorrection;
                    }
                    else if ( type == Controller_Knuckles )
                    {
                        // Production

                        floorOffsetY = static_cast<float>( tempOffsetY )
                                       - knucklesUpOffsetCorrection;

                        // Generate Offset
                        // Comment out production and un-comment this.
                        // Only if Floor is known to be good (zero with wand)

                        /*
                        floorOffsetY = static_cast<float>(tempOffsetY);
                        qInfo() << "Offset For Knuckles up is: " <<
                        floorOffsetY;
                        */
                    }
                    else
                    {
                        floorOffsetY = static_cast<float>( tempOffsetY );
                    }
                }
                else
                {
                    type = getControllerType( referenceController );
                    if ( type == Controller_Wand )
                    {
                        floorOffsetY = static_cast<float>( tempOffsetY )
                                       - controllerDownOffsetCorrection;
                    }
                    else if ( type == Controller_Knuckles )
                    {
                        // Production

                        floorOffsetY = static_cast<float>( tempOffsetY )
                                       - knucklesDownOffsetCorrection;

                        // Generate Offset
                        // Comment out production and un-comment this.
                        // Only if Floor is known to be good (zero with wand)

                        /*
                        floorOffsetY = static_cast<float>(tempOffsetY);
                        qInfo() << "Offset For Knuckles up is: " <<
                        floorOffsetY;
                        */
                    }
                    else
                    {
                        floorOffsetY = static_cast<float>( tempOffsetY );
                    }
                }

                floorOffsetX = static_cast<float>( tempOffsetX );
                floorOffsetZ = static_cast<float>( tempOffsetZ );

                qInfo() << "Fix Floor and adjust space center: Floor Offset = ["
                        << floorOffsetX << ", " << floorOffsetY << ", "
                        << floorOffsetZ << "]";
                float offset[3] = { 0, 0, 0 };
                offset[1] = floorOffsetY;
                if ( state == 2 )
                {
                    offset[0] = floorOffsetX;
                    offset[2] = floorOffsetZ;
                }
                parent->m_moveCenterTabController.addOffset( offset );
                statusMessage
                    = ( state == 2 ) ? "Recentering ... Ok" : "Fixing ... OK";
                statusMessageTimeout = 1.0;
                emit statusMessageSignal();
                emit measureEndSignal();
                setCanUndo( true );
                state = 0;
                parent->m_moveCenterTabController.zeroOffsets();
                // this reset fixes a bug where fixed floor wouldn't show in WMR
                parent->m_moveCenterTabController.reset();
            }
        }
    }
}

int FixFloorTabController::getControllerType(
    vr::TrackedDeviceIndex_t controllerRole )
{
    const uint32_t maxLength = 64;
    /*
    vr::k_unMaxPropertyStringSize is Theoretical Max Size, however it is
    1024*32, and its pretty unrealistic to expect a controller name to be that
    big. We are just going to set 64 as an arbitrary size, and print error to
    log if too small
    */
    char controllerTypeString[maxLength];
    vr::ETrackedPropertyError error;
    auto stringLength = vr::VRSystem()->GetStringTrackedDeviceProperty(
        controllerRole,
        vr::Prop_ControllerType_String,
        controllerTypeString,
        maxLength,
        &error );
    if ( error != vr::TrackedProp_Success )
    {
        qCritical() << "Error With Controller Type: "
                    << vr::VRSystem()->GetPropErrorNameFromEnum( error );
    }
    else if ( stringLength == 0 )
    {
        qCritical() << "Device Index not valid";
    }
    else if ( strcmp( controllerTypeString, "knuckles" ) == 0 )
    {
        return Controller_Knuckles;
    }
    else if ( strcmp( controllerTypeString, "vive_controller" ) == 0 )
    {
        return Controller_Wand;
    }
    return Controller_Unknown;
}

QString FixFloorTabController::currentStatusMessage()
{
    return statusMessage;
}

float FixFloorTabController::currentStatusMessageTimeout()
{
    return statusMessageTimeout;
}

bool FixFloorTabController::canUndo() const
{
    return m_canUndo;
}

void FixFloorTabController::setCanUndo( bool value, bool notify )
{
    if ( m_canUndo != value )
    {
        m_canUndo = value;
        if ( notify )
        {
            emit canUndoChanged( m_canUndo );
        }
    }
}

void FixFloorTabController::fixFloorClicked()
{
    //aftter using frame's "fix floor" our fix floor no longer works.....
    //but since It's forced on users to fix localization issues....
    // we will use native instead of ours.....
    if ( !application_strings::k_nativeHeadsetBuild
         && parent->m_moveCenterTabController.isFrameHmd() )
    {
        adjustFloorHeight();
        return;
    }

    parent->m_moveCenterTabController.reset();
    statusMessage = "Fixing ...";
    statusMessageTimeout = 1.0;
    emit statusMessageSignal();
    emit measureStartSignal();
    measurementCount = 0;
    state = 1;
}

void FixFloorTabController::recenterClicked()
{
    parent->m_moveCenterTabController.sendSeatedRecenter();
}

void FixFloorTabController::adjustFloorHeight()
{
    qInfo() << "adjust floor FN called to prevent resets on Frame";

    //Desktop Option, forces open panel
    if constexpr ( !application_strings::k_nativeHeadsetBuild )
    {
        openFloorAdjustPanel();
        return;
    }

    vr::EVRInitError initError = vr::VRInitError_None;
    auto* chaperoneInternal
        = static_cast<vr::IVRChaperoneInternal*>( vr::VR_GetGenericInterface(
            vr::IVRChaperoneInternal_Version, &initError ) );
    if ( chaperoneInternal == nullptr || initError != vr::VRInitError_None )
    {
        qWarning() << "Could not get" << vr::IVRChaperoneInternal_Version
                   << "error:"
                   << vr::VR_GetVRInitErrorAsEnglishDescription( initError );
        return;
    }
    chaperoneInternal->SetUpRoomSetupTransform();

    //This should Be the same as the "adjust floor" option on frame, without UI
    //overhead and 0 offset.
    sendFloorHeightMessage(
        "vrcompositor_systemlayer",
        "{\"type\":\"reset_playspace_floorheight\",\"value_source\":0}" );
    sendFloorHeightMessage( "vrcompositor_systemlayer",
                            "{\"type\":\"commit_playspace_floorheight\"}" );
}

bool FixFloorTabController::frameFloorPanelForced() const
{
    return settings::getSetting(
        settings::BoolSetting::PLAYSPACE_frameFloorPanelForced );
}

void FixFloorTabController::setFrameFloorPanelForced( bool value, bool notify )
{
    settings::setSetting(
        settings::BoolSetting::PLAYSPACE_frameFloorPanelForced, value );

    if ( notify )
    {
        emit frameFloorPanelForcedChanged( value );
    }
}

void FixFloorTabController::openFloorAdjustPanel()
{
    if ( !frameFloorPanelForced() )
    {
        qInfo() << "Forced floor adjust panel disabled";
        return;
    }

    //this forces the Floor Adjust feature native to frame to apply
    //This fixes alot of the relocalization issues.
    vr::ETrackedPropertyError propError = vr::TrackedProp_Success;
    const bool hmdSupported = vr::VRSystem()->GetBoolTrackedDeviceProperty(
        vr::k_unTrackedDeviceIndex_Hmd,
        k_propRoomSetupRequestsBool,
        &propError );
    vr::EVRSettingsError settingsError = vr::VRSettingsError_None;
    const bool debugEnabled = vr::VRSettings()->GetBool(
        vr::k_pch_SteamVR_Section, "inHMDRoomSetupDebug", &settingsError );
    if ( !hmdSupported && !debugEnabled )
    {
        //This should never trigger, but is another sanitycheck
        qWarning() << "Adjust floor panel not supported by this headset";
        return;
    }

    // The vrlink_room_setup handler is registered on the dashboard store
    // mailbox, systemui logs it as unhandled
    sendFloorHeightMessage( "vrwebui_dashboardstore",
                            k_openFloorAdjustMessage );
}

//Will set for the fixfloor group box
void FixFloorTabController::setStatusMessage( const QString& message,
                                              float timeout )
{
    statusMessage = message;
    statusMessageTimeout = timeout;
    emit statusMessageSignal();
}

void FixFloorTabController::sendFloorHeightMessage( const char* recipient,
                                                    const char* message )
{
    vr::EVRInitError initError = vr::VRInitError_None;
    auto* mailbox = static_cast<vr::IVRMailbox*>(
        vr::VR_GetGenericInterface( vr::IVRMailbox_Version, &initError ) );
    if ( mailbox == nullptr || initError != vr::VRInitError_None )
    {
        qWarning() << "Could not get" << vr::IVRMailbox_Version << "error:"
                   << vr::VR_GetVRInitErrorAsEnglishDescription( initError );
        setStatusMessage( "Could not reach SteamVR.", 2.0f );
        return;
    }

    const vr::EVRMailboxError error
        = mailbox->DeliverMessage( 0, recipient, message );
    if ( error != vr::VRMailboxError_None )
    {
        qWarning() << "Mailbox message to" << recipient
                   << "failed, error:" << static_cast<int>( error );
        setStatusMessage( "Could not reach SteamVR.", 2.0f );
    }
}

void FixFloorTabController::undoFixFloorClicked()
{
    float off[3] = { -floorOffsetX, -floorOffsetY, -floorOffsetZ };
    parent->m_moveCenterTabController.addOffset( off );
    qInfo() << "Fix Floor: Undo Floor Offset = [" << -floorOffsetX << ", "
            << -floorOffsetY << ", " << -floorOffsetZ << "]";
    floorOffsetY = 0.0f;
    statusMessage = "Undo ... OK";
    statusMessageTimeout = 1.0;
    emit statusMessageSignal();
    setCanUndo( false );
    parent->m_moveCenterTabController.zeroOffsets();
}

} // namespace advsettings
