import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0
import "../../common"

SettingsGroupBox {
    id: brightnessGroupBox
    Layout.fillWidth: true

    title: qsTr("Misc")

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        MyToggleButton {
            id: videoMotionSmoothingToggle
            Layout.preferredHeight: rowHeight
            text: qsTr("Motion Smoothing")
            Layout.fillWidth: true
            Layout.rightMargin: 0
            onCheckedChanged: {
                VideoTabController.setMotionSmoothing(this.checked, false)
            }
        }
        LineSeparator {
        }
        MyToggleButton {
            id: videoAllowSupersampleFilteringToggle
            Layout.preferredHeight: rowHeight
            text: qsTr("Advanced SS Filtering")
            Layout.fillWidth: true
            Layout.rightMargin: 0
            onCheckedChanged: {
                VideoTabController.setAllowSupersampleFiltering(this.checked, false)
            }
        }
        LineSeparator {
        }
        MyToggleButton {
            id: videoUseOverlayToggle
            Layout.preferredHeight: rowHeight
            text: qsTr("Use Overlay For Color")
            Layout.fillWidth: true
            Layout.rightMargin: 0
            onCheckedChanged: {
                VideoTabController.setIsOverlayMethodActive(this.checked, true)
            }
        }
    }

    Component.onCompleted: {
        videoAllowSupersampleFilteringToggle.checked = VideoTabController.allowSupersampleFiltering
        videoMotionSmoothingToggle.checked = VideoTabController.motionSmoothing
        videoUseOverlayToggle.checked = VideoTabController.isOverlayMethodActive
    }

    Connections {
        target: VideoTabController
        function onAllowSupersampleFilteringChanged() {
            videoAllowSupersampleFilteringToggle.checked = VideoTabController.allowSupersampleFiltering
        }

        function onMotionSmoothingChanged() {
            videoMotionSmoothingToggle.checked = VideoTabController.motionSmoothing
        }
        function onIsOverlayMethodActiveChanged(){
            videoUseOverlayToggle.checked = VideoTabController.isOverlayMethodActive
        }

    }
}
