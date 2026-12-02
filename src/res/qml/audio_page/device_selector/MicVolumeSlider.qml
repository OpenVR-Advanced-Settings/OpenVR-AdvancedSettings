import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0
import "../../common"

ColumnLayout {
    spacing: 0

    // Height of each row, set by the page. -1 leaves rows at their implicit height.
    property real rowHeight: -1
    MicDeviceSelector {
        id: audioMicNameCombo
        Layout.preferredHeight: rowHeight
        Layout.fillWidth: true
    }
    LineSeparator {
    }
    RowLayout {
        Layout.preferredHeight: rowHeight
        MyText {
            text: qsTr("Microphone Volume")
            Layout.preferredWidth: 260
        }
        
        MyPushButton2 {
            id: audioMicMuteToggle
            Layout.preferredWidth: 44
            Layout.preferredHeight: 40
            checkable: true
            contentItem: Image {
                source: parent.checked ? "qrc:/qt/qml/AdvancedSettings/img/audio/microphone/mic_off.svg" : "qrc:/qt/qml/AdvancedSettings/img/audio/microphone/mic_on.svg"
                sourceSize.width: 26
                sourceSize.height: 26
                fillMode: Image.PreserveAspectFit
            }
            onCheckedChanged: {
                AudioTabController.setMicMuted(checked)
            }
        }

        MyPushButton2 {
            id: audioMicVolumeMinusButton
            text: "-"
            Layout.preferredWidth: 40
            onClicked: {
                audioMicVolumeSlider.value -= 0.1
            }
        }
        
        MySlider {
            id: audioMicVolumeSlider
            from: 0.0
            to: 1.0
            stepSize: 0.01
            value: 1.0
            Layout.fillWidth: true
            onPositionChanged: {
                var val = this.position * 100
                audioMicVolumeText.text = Math.round(val) + "%"
            }
            onValueChanged: {
                AudioTabController.setMicVolume(this.value.toFixed(2))
            }
        }
        
        MyPushButton2 {
            id: audioMicVolumePlusButton
            text: "+"
            Layout.preferredWidth: 40
            onClicked: {
                audioMicVolumeSlider.value += 0.1
            }
        }
        
        MyText {
            id: audioMicVolumeText
            text: "100%"
            Layout.preferredWidth: 85
            horizontalAlignment: Text.AlignRight
        }
    }
    Component.onCompleted: {
        if (AudioTabController.micDeviceIndex < 0) {
            audioMicVolumeMinusButton.enabled = false
            audioMicVolumeSlider.enabled = false
            audioMicVolumePlusButton.enabled = false
            audioMicMuteToggle.enabled = false
        }
        else {
            audioMicVolumeMinusButton.enabled = true
            audioMicVolumeSlider.enabled = true
            audioMicVolumePlusButton.enabled = true
            audioMicMuteToggle.enabled = true
            audioMicVolumeSlider.value = AudioTabController.micVolume
            audioMicMuteToggle.checked = AudioTabController.micMuted
        }
    }
    Connections {
        target: AudioTabController
        function onMicDeviceIndexChanged(index) {
            if (index < 0) {
                audioMicVolumeMinusButton.enabled = false
                audioMicVolumeSlider.enabled = false
                audioMicVolumePlusButton.enabled = false
                audioMicMuteToggle.enabled = false
            } else {
                audioMicVolumeMinusButton.enabled = true
                audioMicVolumeSlider.enabled = true
                audioMicVolumePlusButton.enabled = true
                audioMicMuteToggle.enabled = true
            }
        }
        function onMicVolumeChanged() {
            audioMicVolumeSlider.value = AudioTabController.micVolume
        }
        function onMicMutedChanged() {
            audioMicMuteToggle.checked = AudioTabController.micMuted
        }
        function onPlaybackDeviceListChanged() {

        }
        function onRecordingDeviceListChanged() {
            if (AudioTabController.micDeviceIndex < 0) {
                audioMicVolumeMinusButton.enabled = false
                audioMicVolumeSlider.enabled = false
                audioMicVolumePlusButton.enabled = false
                audioMicMuteToggle.enabled = false
            } else {
                audioMicVolumeMinusButton.enabled = true
                audioMicVolumeSlider.enabled = true
                audioMicVolumePlusButton.enabled = true
                audioMicMuteToggle.enabled = true
                audioMicVolumeSlider.value = AudioTabController.micVolume
                audioMicMuteToggle.checked = AudioTabController.micMuted
            }
        }
    }
}
