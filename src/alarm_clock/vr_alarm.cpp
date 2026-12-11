#include "../tabcontrollers/UtilitiesTabController.h"
#include "vr_alarm.h"
#include "../openvr/ovr_overlay_wrapper.h"
#include "../utils/update_rate.h"
#include "../utils/ImageUtils.h"

#include <QtLogging>
#include <QtDebug>
#include <QImage>

namespace alarm_clock
{
using ::settings::BoolSetting;
using ::settings::getSetting;
using ::settings::IntSetting;

VrAlarm::VrAlarm()
    : m_alarm( getSetting( IntSetting::UTILITY_alarmHour ),
               getSetting( IntSetting::UTILITY_alarmMinute ),
               getSetting( IntSetting::UTILITY_alarmSecond ) )
{
    ovr_overlay_wrapper::createOverlay(
        "OVR-AlarmOverlay", "OVR-AlarmOverlay", &m_alarmOverlayHandle );

    ovr_overlay_wrapper::hideOverlay( m_alarmOverlayHandle );

    // Only need to set it once, no need to keep it in memory
    constexpr QSize k_alarmIconSize( 64, 64 );
    QImage alarmIcon = utils::renderSvgToImage(
        ":/qt/qml/AdvancedSettings/img/alarm/alarm.svg", k_alarmIconSize );
    if ( !alarmIcon.isNull() )
    {
        ovr_overlay_wrapper::setOverlayFromQImage( m_alarmOverlayHandle,
                                                   alarmIcon );
    }

    ovr_overlay_wrapper::setOverlayWidthInMeters( m_alarmOverlayHandle, 0.02f );

    vr::HmdMatrix34_t overlayTransform = { { { 1.0f, 0.0f, 0.0f, 0.12f },
                                             { 0.0f, 1.0f, 0.0f, 0.08f },
                                             { 0.0f, 0.0f, 1.0f, -0.3f } } };

    vr::VROverlay()->SetOverlayTransformTrackedDeviceRelative(
        m_alarmOverlayHandle,
        vr::k_unTrackedDeviceIndex_Hmd,
        &overlayTransform );
}

void VrAlarm::eventLoopTick()
{
    if ( m_alarmActive )
    {
        // Stop after the display time, or early if the user opens the
        // dashboard (it being open when the alarm fired doesn't count).
        constexpr auto k_alarmDisplayTime = std::chrono::seconds( 5 );
        const bool dashboardVisible = vr::VROverlay()->IsDashboardVisible();
        const bool dashboardOpened = dashboardVisible && !m_dashboardWasVisible;
        m_dashboardWasVisible = dashboardVisible;

        if ( dashboardOpened
             || std::chrono::steady_clock::now() - m_alarmShownAt
                    >= k_alarmDisplayTime )
        {
            hideAlarmNotification();
        }
    }

    if ( updateRate.shouldSubjectNotRun(
             UpdateSubject::UtilitiesTabController ) )
    {
        return;
    }

    if ( alarmEnabled() && m_alarm.isValid() )
    {
        checkAlarmStatus();
    }
}

void VrAlarm::showAlarmNotification()
{
    ovr_overlay_wrapper::showOverlay( m_alarmOverlayHandle );
    m_alarmActive = true;
    m_alarmShownAt = std::chrono::steady_clock::now();
    m_dashboardWasVisible = vr::VROverlay()->IsDashboardVisible();
    emit alarmFired();
}

void VrAlarm::hideAlarmNotification()
{
    ovr_overlay_wrapper::hideOverlay( m_alarmOverlayHandle );
    m_alarmActive = false;
    emit alarmStopped();
}

bool VrAlarm::alarmEnabled()
{
    return getSetting( BoolSetting::UTILITY_alarmEnabled );
}

void VrAlarm::setAlarmEnabled( const bool enabled )
{
    setSetting( BoolSetting::UTILITY_alarmEnabled, enabled );
    emit alarmEnabledChanged();
}

void VrAlarm::checkAlarmStatus()
{
    const auto timeToAlarmActivation = QTime::currentTime().secsTo( m_alarm );
    // Allow times to be set across the 24:00 hour line.
    // Setting a timer at 0100 when it's 2359 should not trigger
    // alarm immediately.
    const auto secondsOfGracePeriod = 2;
    const auto activateAlarm = timeToAlarmActivation < secondsOfGracePeriod
                               && timeToAlarmActivation > 0;
    if ( activateAlarm )
    {
        qInfo() << "Alarm fired at " << m_alarm.hour() << ":"
                << m_alarm.minute() << ":" << m_alarm.second() << ".";
        showAlarmNotification();
        setAlarmEnabled( false );
    }
}

void VrAlarm::setAlarmTimeToCurrentTime()
{
    auto now = QTime::currentTime();
    setAlarmTime( now.hour(), now.minute(), now.second() );
}

void VrAlarm::setAlarmTime( const int hour, const int minute, const int second )
{
    if ( !QTime::isValid( hour, minute, second ) )
    {
        qCritical() << "setAlarmTime passed invalid time values: '" << hour
                    << "' hours, '" << minute << "' minutes, '" << second
                    << "' seconds.";
        return;
    }

    setSetting( IntSetting::UTILITY_alarmHour, hour );
    setSetting( IntSetting::UTILITY_alarmMinute, minute );
    setSetting( IntSetting::UTILITY_alarmSecond, second );

    m_alarm.setHMS( hour, minute, second );
    emit alarmTimeChanged();
}

void VrAlarm::modAlarmTime( const int hour, const int minute, const int second )
{
    // QTime::addSecs wraps around midnight in both directions.
    const QTime base = m_alarm.isValid() ? m_alarm : QTime( 0, 0 );
    const QTime result = base.addSecs( hour * 3600 + minute * 60 + second );

    setAlarmTime( result.hour(), result.minute(), result.second() );
}

int VrAlarm::getAlarmHour()
{
    return getSetting( IntSetting::UTILITY_alarmHour );
}

int VrAlarm::getAlarmMinute()
{
    return getSetting( IntSetting::UTILITY_alarmMinute );
}

int VrAlarm::getAlarmSecond()
{
    return getSetting( IntSetting::UTILITY_alarmSecond );
}

} // namespace alarm_clock
