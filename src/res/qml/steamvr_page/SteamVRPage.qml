import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0
import "../common"
import "camera"
import "steamvrmisc"
import "steamvrbind"
import "gamebindings"

MyStackViewPage {
    headerText: qsTr("SteamVR")

    // Every group box row on this page uses this height.
    readonly property int groupBoxRowHeight: 44

    content: ColumnLayout {
        spacing: 8

        SteamVRMiscGroupBox {
            id: steamVRMiscGroupBox
            rowHeight: groupBoxRowHeight
        }
        CameraGroupBox {
            id: cameraGroupBox
            rowHeight: groupBoxRowHeight
        }
        SteamVRBindGroupBox{
            id: steamVRBindGroupBox
            rowHeight: groupBoxRowHeight
        }
        GameBindingsGroupBox {
            id: gameBindingsGroupBox
            rowHeight: groupBoxRowHeight
        }

        Item { Layout.fillHeight: true; Layout.fillWidth: true}

        RowLayout {
            Layout.fillWidth: true

            MyPushButton {
                text: qsTr("Lighthouse Device Pairing")
                Layout.preferredWidth: Math.max(350, implicitWidth)

                onClicked: {
                    OverlayController.playFocusChangedSound()
                    mainView.push(steamVRTXRXPage)
                    SteamVRTabController.updateRXTXList()
                }
            }

            Item { Layout.fillWidth: true}

            MyPushButton {
                id: steamVRRestartButton
                text: qsTr("Restart SteamVR")
                Layout.preferredWidth: Math.max(250, implicitWidth)
                onClicked: {
                    SteamVRTabController.restartSteamVR()
                }
            }
        }
    }
    Connections {
    target: OverlayController 
    }
}
