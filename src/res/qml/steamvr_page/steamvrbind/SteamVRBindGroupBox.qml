import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0
import "../../common"

SettingsGroupBox {
    id: steamVRBindGroupBox
    Layout.fillWidth: true

    title: qsTr("Per-Game Bindings")

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        MyToggleButton {
            id: steamvrBindingToggle
            Layout.preferredHeight: rowHeight
            text: qsTr("On/Off")
            Layout.fillWidth: true
            Layout.rightMargin: 0
            onToggled: {
                SteamVRTabController.setPerAppBindEnabled(this.checked, false)
            }
            // UI state only, also runs when checked is set from code
            onCheckedChanged: {
                if(!steamvrBindingToggle.checked){
                    appSelect.enabled = false;
                    setDefaultBtn.enabled = false;
                    setBinding.enabled = false;
                }else{
                    appSelect.enabled = true;
                    setDefaultBtn.enabled = true;
                    setBinding.enabled = true;
                }
            }
        }
        LineSeparator {
        }
        RowLayout {
            Layout.preferredHeight: rowHeight
            spacing: 16
            // Match the Enable toggle row height.

            MyText {
                text: qsTr("Application")
                horizontalAlignment: Text.AlignLeft
            }
            MyTextField {
                id: appSelect
                Layout.fillWidth: true
                text: qsTr("steam.overlay.1009850")
                keyBoardUID: 201
                Layout.fillHeight: true
                horizontalAlignment: Text.AlignHCenter
                function onInputEvent(input) {
                    this.text = input
                }
            }
            MyPushButton {
                id: bindingsButton
                Layout.fillHeight: true
                activationSoundEnabled: false
                text: qsTr("Open Bindings")
                Layout.preferredWidth: Math.max(180, implicitWidth)
                onClicked: {
                     SteamVRTabController.launchBindingUI()
                }
            }
        }
        LineSeparator {
        }
        RowLayout {
            Layout.preferredHeight: rowHeight
            spacing: 16
            // Match the Enable toggle row height.

            MyText {
                text: qsTr("Save Current Binding")
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignLeft
            }
            MyPushButton {
                id: setBinding
                Layout.fillHeight: true
                text: qsTr("Game")
                onClicked: {
                    SteamVRTabController.setBindingQMLWrapper(appSelect.text)
                }
            }
            MyPushButton {
                id: setDefaultBtn
                Layout.fillHeight: true
                text: qsTr("Default")
                onClicked: {
                    SteamVRTabController.setBindingQMLWrapper(appSelect.text,true)
                }
            }
        }
    }

    Component.onCompleted: {
            steamvrBindingToggle.checked = SteamVRTabController.perAppBindEnabled
        if(!steamvrBindingToggle.checked){
            appSelect.enabled = false;
            setDefaultBtn.enabled = false;
            setBinding.enabled = false;
        }else{
            appSelect.enabled = true;
            setDefaultBtn.enabled = true;
            setBinding.enabled = true;
        }
    }

    Connections {
        target: SteamVRTabController
        function onPerAppBindEnabledChanged() {
            steamvrBindingToggle.checked = SteamVRTabController.perAppBindEnabled
        }

    }
}
