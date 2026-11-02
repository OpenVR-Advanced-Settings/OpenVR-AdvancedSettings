import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0
import "../../common"

SettingsGroupBox {
    id: snapTurnGroupBox
    Layout.fillWidth: true

    title: qsTr("Bind Turn")

    ColumnLayout {
        spacing: 0
        anchors.fill: parent

        RowLayout {
            id: snapTurnRow
            Layout.preferredHeight: rowHeight
            Layout.fillWidth: true

            RowLayout {
                id: snapTurnGroup
                Layout.preferredWidth: Math.max(implicitWidth, Math.min(
                    (snapTurnRow.width - turnSeparator.width) / 2 - snapTurnRow.spacing,
                    snapTurnRow.width - turnSeparator.width - 2 * snapTurnRow.spacing - smoothTurnGroup.implicitWidth))

                MyText {
                    text: qsTr("Snap Turn Angle")
                    horizontalAlignment: Text.AlignRight
                    Layout.rightMargin: 2
                }

                MyTextField {
                    id: snapTurnAngleText
                    text: "45°"
                    keyBoardUID: 154
                    Layout.preferredWidth: 100
                    Layout.leftMargin: 10
                    horizontalAlignment: Text.AlignHCenter
                    function onInputEvent(input) {
                        var val = parseFloat(input)
                        if (!isNaN(val)) {
                            val = val % 180
                            MoveCenterTabController.snapTurnAngle = val.toFixed(2) * 100
                            text = ( Math.round( MoveCenterTabController.snapTurnAngle / 100 ) ) + "°"
                        } else {
                            text = ( Math.round( MoveCenterTabController.snapTurnAngle / 100 ) ) + "°"
                        }
                    }
                }

                MyPushButton {
                    id: snapTurnButton45
                    Layout.preferredWidth: 70
                    text:"45°"
                    onClicked: {
                        MoveCenterTabController.snapTurnAngle = 4500
                    }
               }
                MyPushButton {
                    id: snapTurnButton90
                    Layout.preferredWidth: 70
                    text:"90°"
                    onClicked: {
                        MoveCenterTabController.snapTurnAngle = 9000
                    }
               }
                MyPushButton {
                    id: snapTurnButton180
                    Layout.preferredWidth: 70
                    text:"180°"
                    onClicked: {
                        MoveCenterTabController.snapTurnAngle = 18000
                    }
               }

                Item {
                    Layout.fillWidth: true
                }
            }

            VerticalSeparator {
                id: turnSeparator
            }

            RowLayout {
                id: smoothTurnGroup
                Layout.fillWidth: true

                Item {
                    Layout.fillWidth: true
                }

                MyText {
                    text: qsTr("Smooth Turn Rate")
                    horizontalAlignment: Text.AlignRight
                    Layout.rightMargin: 2
                }

                MyTextField {
                    id: smoothTurnRateText
                    text: "100%"
                    keyBoardUID: 155
                    Layout.preferredWidth: 130
                    Layout.leftMargin: 10
                    horizontalAlignment: Text.AlignHCenter
                    function onInputEvent(input) {
                        var val = parseInt(input)
                        if (!isNaN(val)) {
                            MoveCenterTabController.smoothTurnRate = val
                            text = MoveCenterTabController.smoothTurnRate + "%"
                        } else {
                            text = MoveCenterTabController.smoothTurnRate + "%"
                        }
                    }
                }
            }
        }

        LineSeparator {
        }

        RowLayout {
            Layout.preferredHeight: rowHeight
            Layout.fillWidth: true

            Item {
                Layout.fillWidth: true
            }

            MyPushButton {
                id: snapTurnBindingsButton
                activationSoundEnabled: false
                text: qsTr("Open Bindings")
                Layout.preferredWidth: Math.max(180, implicitWidth)
                onClicked: {
                    SteamVRTabController.launchBindingUI()
                }
            }
        }
    }

    Component.onCompleted: {
        snapTurnAngleText.text = ( Math.round( MoveCenterTabController.snapTurnAngle / 100 ) ) + "°"
        smoothTurnRateText.text = MoveCenterTabController.smoothTurnRate + "%"
    }

    Connections {
        target: MoveCenterTabController

        function onSnapTurnAngleChanged() {
            snapTurnAngleText.text = ( Math.round( MoveCenterTabController.snapTurnAngle / 100 ) ) + "°"
        }
        function onSmoothTurnRateChanged() {
            smoothTurnRateText.text = MoveCenterTabController.smoothTurnRate + "%"
        }
    }
}
