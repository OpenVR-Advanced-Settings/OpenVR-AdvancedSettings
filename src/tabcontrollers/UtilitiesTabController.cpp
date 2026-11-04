#include "UtilitiesTabController.h"
#include <QQuickWindow>
#include <QApplication>
#include <QtLogging>
#include <QtDebug>
#include "../overlaycontroller.h"
#include "../keyboard_input/input_sender.h"
#include "../settings/settings.h"
#include "../utils/update_rate.h"
#include "../openvr/ovr_overlay_wrapper.h"
#include <chrono>
#include <qimage.h>
#include <QPainter>
#include <QSvgRenderer>
#include <algorithm>
#include <thread>

// application namespace
namespace advsettings
{
void UtilitiesTabController::initStage2( OverlayController* var_parent )
{
    this->m_parent = var_parent;
}

void UtilitiesTabController::sendKeyboardInput( QString input )
{
    keyboardinput::sendKeyboardInput( input );
}

void UtilitiesTabController::sendKeyboardEnter()
{
    keyboardinput::sendKeyboardEnter();
}

void UtilitiesTabController::sendKeyboardAltEnter()
{
    keyboardinput::sendKeyboardAltEnter();
}

void UtilitiesTabController::sendKeyboardAltTab()
{
    keyboardinput::sendKeyboardAltTab();
}

void UtilitiesTabController::sendKeyboardCtrlC()
{
    keyboardinput::sendKeyboardCtrlC();
}

void UtilitiesTabController::sendKeyboardCtrlV()
{
    keyboardinput::sendKeyboardCtrlV();
}

void UtilitiesTabController::sendKeyboardCtrlX()
{
    keyboardinput::sendKeyboardCtrlX();
}

void UtilitiesTabController::sendKeyboardBackspace( const int count )
{
    keyboardinput::sendKeyboardBackspace( count );
}

void UtilitiesTabController::sendKeyboardRShiftTilde1()
{
    keyboardinput::sendKeyboardRShiftTilde1();
}

void UtilitiesTabController::sendKeyboardRShiftTilde2()
{
    keyboardinput::sendKeyboardRShiftTilde2();
}

void UtilitiesTabController::sendKeyboardRShiftTilde3()
{
    keyboardinput::sendKeyboardRShiftTilde3();
}

void UtilitiesTabController::sendKeyboardRShiftTilde4()
{
    keyboardinput::sendKeyboardRShiftTilde4();
}

void UtilitiesTabController::sendKeyboardRShiftTilde5()
{
    keyboardinput::sendKeyboardRShiftTilde5();
}

void UtilitiesTabController::sendKeyboardRShiftTilde6()
{
    keyboardinput::sendKeyboardRShiftTilde6();
}

void UtilitiesTabController::sendKeyboardRShiftTilde7()
{
    keyboardinput::sendKeyboardRShiftTilde7();
}

void UtilitiesTabController::sendKeyboardRShiftTilde8()
{
    keyboardinput::sendKeyboardRShiftTilde8();
}

void UtilitiesTabController::sendKeyboardRShiftTilde9()
{
    keyboardinput::sendKeyboardRShiftTilde9();
}

void UtilitiesTabController::sendKeyboardRShiftTilde0()
{
    keyboardinput::sendKeyboardRShiftTilde0();
}

void UtilitiesTabController::sendKeyboardRShiftTilde1Delayed()
{
    keyboardinput::sendKeyboardRShiftTilde1Delayed();
}

void UtilitiesTabController::sendKeyboardRShiftTilde2Delayed()
{
    keyboardinput::sendKeyboardRShiftTilde2Delayed();
}

void UtilitiesTabController::sendKeyboardRShiftTilde3Delayed()
{
    keyboardinput::sendKeyboardRShiftTilde3Delayed();
}

void UtilitiesTabController::sendKeyboardRShiftTilde4Delayed()
{
    keyboardinput::sendKeyboardRShiftTilde4Delayed();
}

void UtilitiesTabController::sendKeyboardRShiftTilde5Delayed()
{
    keyboardinput::sendKeyboardRShiftTilde5Delayed();
}

void UtilitiesTabController::sendKeyboardRShiftTilde6Delayed()
{
    keyboardinput::sendKeyboardRShiftTilde6Delayed();
}

void UtilitiesTabController::sendKeyboardRShiftTilde7Delayed()
{
    keyboardinput::sendKeyboardRShiftTilde7Delayed();
}

void UtilitiesTabController::sendKeyboardRShiftTilde8Delayed()
{
    keyboardinput::sendKeyboardRShiftTilde8Delayed();
}

void UtilitiesTabController::sendKeyboardRShiftTilde9Delayed()
{
    keyboardinput::sendKeyboardRShiftTilde9Delayed();
}

void UtilitiesTabController::sendKeyboardRShiftTilde0Delayed()
{
    keyboardinput::sendKeyboardRShiftTilde0Delayed();
}

void UtilitiesTabController::sendMediaNextSong()
{
    keyboardinput::sendMediaNextSong();
}
void UtilitiesTabController::sendMediaPreviousSong()
{
    keyboardinput::sendMediaPreviousSong();
}
void UtilitiesTabController::sendMediaPausePlay()
{
    keyboardinput::sendMediaPausePlay();
}
void UtilitiesTabController::sendMediaStopSong()
{
    keyboardinput::sendMediaStopSong();
}

void UtilitiesTabController::sendKeyboardOne()
{
    const auto commands = settings::getSetting(
        settings::StringSetting::KEYBOARDSHORTCUT_keyboardOne );

    sendStringAsInput( commands );
}
void UtilitiesTabController::sendKeyboardTwo()
{
    const auto commands = settings::getSetting(
        settings::StringSetting::KEYBOARDSHORTCUT_keyboardTwo );

    sendStringAsInput( commands );
}
void UtilitiesTabController::sendKeyboardThree()
{
    const auto commands = settings::getSetting(
        settings::StringSetting::KEYBOARDSHORTCUT_keyboardThree );

    sendStringAsInput( commands );
}

bool UtilitiesTabController::vrcDebug() const
{
    return settings::getSetting( settings::BoolSetting::UTILITY_vrcDebug );
}

void UtilitiesTabController::setVrcDebug( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::UTILITY_vrcDebug, value );
    if ( notify )
    {
        emit vrcDebugChanged( value );
    }
}

bool UtilitiesTabController::trackerOvlEnabled() const
{
    return settings::getSetting(
        settings::BoolSetting::UTILITY_trackerOverlayEnabled );
}

void UtilitiesTabController::setTrackerOvlEnabled( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::UTILITY_trackerOverlayEnabled,
                          value );
    if ( notify )
    {
        emit trackerOvlEnabledChanged( value );
    }
    if ( !value )
    {
        destroyBatteryOverlays();
    }
}

vr::VROverlayHandle_t UtilitiesTabController::createBatteryOverlay(
    vr::TrackedDeviceIndex_t index,
    unsigned style )
{
    vr::VROverlayHandle_t handle = vr::k_ulOverlayHandleInvalid;
    std::string batteryKey = std::string( application_strings::applicationKey )
                             + ".battery." + std::to_string( index );
    vr::VROverlayError overlayError = vr::VROverlay()->CreateOverlay(
        batteryKey.c_str(), batteryKey.c_str(), &handle );
    if ( overlayError == vr::VROverlayError_None )
    {
        // ordered empty to full, each image covers an equal share of 0-100%
        static constexpr std::array<const char*, 5> batteryIcons
            = { "alert", "1", "3", "5", "full" };
        for ( size_t i = 0; i < batteryIcons.size(); ++i )
        {
            QSvgRenderer renderer(
                QString( ":/qt/qml/AdvancedSettings/img/battery/"
                         "battery_android_%1.svg" )
                    .arg( batteryIcons[i] ) );
            m_batteryImgs[i] = std::make_unique<QImage>(
                440, 240, QImage::Format_ARGB32_Premultiplied );
            m_batteryImgs[i]->fill( Qt::transparent );
            QPainter painter( m_batteryImgs[i].get() );
            renderer.render( &painter );
        }
        ovr_overlay_wrapper::setOverlayFromQImage( handle, *m_batteryImgs[0] );
        vr::VROverlay()->SetOverlayWidthInMeters( handle, 0.045f );
        vr::HmdMatrix34_t notificationTransform;
        if ( style == 1 )
        {
            notificationTransform = { { { 1.0f, 0.0f, 0.0f, 0.00f },
                                        { 0.0f, -1.0f, 0.0f, 0.0081f },
                                        { 0.0f, 0.0f, -1.0f, -0.028f } } };
        }
        else
        {
            notificationTransform = { { { 1.0f, 0.0f, 0.0f, 0.00f },
                                        { 0.0f, -1.0f, 0.0f, 0.0081f },
                                        { 0.0f, 0.0f, -1.0f, -0.0178f } } };
        }
        vr::VROverlay()->SetOverlayTransformTrackedDeviceRelative(
            handle, index, &notificationTransform );
        qInfo() << "Created battery overlay for device " << index;
    }
    else
    {
        qCritical() << "Could not create ptt notification overlay: "
                    << vr::VROverlay()->GetOverlayErrorNameFromEnum(
                           overlayError );
    }

    return handle;
}

void UtilitiesTabController::destroyBatteryOverlays()
{
    for ( auto& el : m_batteryOverlayHandles )
    {
        if ( el == 0 )
        {
            continue;
        }
        auto err = vr::VROverlay()->DestroyOverlay( el );
        el = 0;
        if ( err != vr::VROverlayError_None )
        {
            qCritical() << "Could not Delete Battery Overlay: "
                        << vr::VROverlay()->GetOverlayErrorNameFromEnum( err );
        }
    }
}

void UtilitiesTabController::handleTrackerBatOvl()
{
    // attach battery overlay to all tracked devices that aren't a
    // controller or hmd
    for ( vr::TrackedDeviceIndex_t i = 0; i < vr::k_unMaxTrackedDeviceCount;
          i++ )
    {
        vr::ETrackedDeviceClass deviceClass
            = vr::VRSystem()->GetTrackedDeviceClass( i );
        if ( deviceClass
             == vr::ETrackedDeviceClass::TrackedDeviceClass_GenericTracker )
        {
            if ( m_batteryOverlayHandles[i] == 0 )
            {
                auto type = ovr_system_wrapper::getStringTrackedProperty(
                    i, vr::Prop_RenderModelName_String );
                unsigned style = 0;
                if ( type.first == ovr_system_wrapper::SystemError::NoError )
                {
                    if ( type.second.find( "tundra" ) != std::string::npos )
                    {
                        style = 1;
                    }
                }

                //qInfo() << "Creating battery overlay for device " << i;
                m_batteryOverlayHandles[i] = createBatteryOverlay( i, style );
                // new overlays start hidden and showing the empty icon, so
                // force the first visibility and battery updates to apply
                m_batteryVisible[i] = false;
                m_batteryState[i] = -1;
                updateBatteryOverlayVisibility();
            }

            bool hasBatteryStatus
                = vr::VRSystem()->GetBoolTrackedDeviceProperty(
                    i,
                    vr::ETrackedDeviceProperty::
                        Prop_DeviceProvidesBatteryStatus_Bool );
            if ( hasBatteryStatus )
            {
                float battery = vr::VRSystem()->GetFloatTrackedDeviceProperty(
                    i,
                    vr::ETrackedDeviceProperty::
                        Prop_DeviceBatteryPercentage_Float );
                int batteryState = std::clamp(
                    static_cast<int>( battery
                                      * static_cast<float>(
                                          m_batteryImgs.size() ) ),
                    0,
                    static_cast<int>( m_batteryImgs.size() ) - 1 );

                if ( batteryState != m_batteryState[i] )
                {
                    qInfo() << "Updating battery overlay for device " << i
                            << " to " << batteryState << "(" << battery << ")"
                            << QString::number( m_batteryOverlayHandles[i] );
                    ovr_overlay_wrapper::setOverlayFromQImage(
                        m_batteryOverlayHandles[i],
                        *m_batteryImgs[batteryState] );
                    m_batteryState[i] = batteryState;
                }
            }
        }
    }
}

void UtilitiesTabController::updateBatteryOverlayVisibility()
{
    bool shouldShow = vr::VROverlay()->IsDashboardVisible();
    for ( vr::TrackedDeviceIndex_t i = 0; i < vr::k_unMaxTrackedDeviceCount;
          i++ )
    {
        if ( m_batteryOverlayHandles[i] == 0
             || shouldShow == m_batteryVisible[i] )
        {
            continue;
        }
        if ( shouldShow )
        {
            vr::VROverlay()->ShowOverlay( m_batteryOverlayHandles[i] );
        }
        else
        {
            vr::VROverlay()->HideOverlay( m_batteryOverlayHandles[i] );
        }
        m_batteryVisible[i] = shouldShow;
    }
}

void UtilitiesTabController::eventLoopTick()
{
    // checked every tick so the overlays follow the dashboard without the
    // update rate delay
    if ( trackerOvlEnabled() )
    {
        updateBatteryOverlayVisibility();
    }
    if ( updateRate.shouldSubjectNotRun(
             UpdateSubject::UtilitiesTabController ) )
    {
        return;
    }
    if ( trackerOvlEnabled() )
    {
        handleTrackerBatOvl();
    }
}

} // namespace advsettings
