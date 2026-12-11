import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0
import "../../common"

MyToggleButton {
    id: audioMuteProximitySensorToggle
    Layout.preferredHeight: 48
    Layout.preferredWidth: 600
    text: qsTr("Proximity Sensor Mutes/Unmutes Microphone")
    onClicked: {
        AudioTabController.setMicProximitySensorCanMute(checked, false)
    }
    Component.onCompleted: {
        if (AudioTabController.micDeviceIndex < 0) {
            audioMuteProximitySensorToggle.enabled = false
        } else {
            audioMuteProximitySensorToggle.enabled = true
            audioMuteProximitySensorToggle.checked = AudioTabController.micProximitySensorCanMute
        }
    }
    Connections {
        target: AudioTabController
        function onMicProximitySensorCanMuteChanged() {
            audioMuteProximitySensorToggle.checked = AudioTabController.micProximitySensorCanMute
        }
    }
}
