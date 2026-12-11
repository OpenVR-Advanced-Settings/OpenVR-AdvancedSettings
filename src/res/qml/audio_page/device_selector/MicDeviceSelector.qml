import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0
import "../../common"

RowLayout {
    id: audioMicNameCombo
    Layout.preferredHeight: 48
    property string deviceText: qsTr("Microphone")

    // The entries in the dropdown box.
    property alias devices: selector.model
    // The current index of the chosen device.
    // Add one for use in the dropdown box because of the "Default" entry.
    property alias deviceIndex: selector.currentIndex
    MyText {
        text: deviceText
        Layout.preferredWidth: 260
    }
    MyComboBox {
        id: selector
        Layout.fillWidth: true
        onActivated: {
            if (deviceIndex >= 0) {
                // The device list contains a "Default" entry, hence
                // we need to subtract one to get the real index.
                // "Default" (-1) disables the SteamVR override.
                AudioTabController.setRecordingOverrideDevice(deviceIndex - 1)
            }
        }
    }
    function getAudioDeviceList() {
        var devices = [qsTr("Default")]
        var recordingDevicesCount = AudioTabController.getRecordingDeviceCount()
        for (var i = 0; i < recordingDevicesCount; i++) {
            var deviceName = AudioTabController.getRecordingDeviceName(i)
            devices.push(deviceName)
        }
        // Setting the model zeroes out the
        // index so we need to set devices first.
        return devices
    }
    function setShownAudioDevice(index) {
        // Without the override, or with an incorrect device, show "Default".
        if (!AudioTabController.recordingOverride || index < 0) {
            deviceIndex = 0
        }
        else {
            // The device list contains a "Default" entry
            // hence we need to add one to show the correct entry.
            deviceIndex = index + 1
        }
    }
    Component.onCompleted: {
        devices = getAudioDeviceList()
        setShownAudioDevice(AudioTabController.micDeviceIndex)
    }
    Connections {
        target: AudioTabController
        function onMicDeviceIndexChanged(index) {
            setShownAudioDevice(index)
        }
        function onRecordingDeviceListChanged() {
            devices = getAudioDeviceList()
            setShownAudioDevice(AudioTabController.micDeviceIndex)
        }
        function onRecordingOverrideChanged() {
            setShownAudioDevice(AudioTabController.micDeviceIndex)
        }
    }
    // The "Default" entry is built in JS, so retranslate() can't update it; rebuild instead.
    Connections {
        target: OverlayController
        function onLanguageChanged() {
            devices = getAudioDeviceList()
            setShownAudioDevice(AudioTabController.micDeviceIndex)
        }
    }
}
