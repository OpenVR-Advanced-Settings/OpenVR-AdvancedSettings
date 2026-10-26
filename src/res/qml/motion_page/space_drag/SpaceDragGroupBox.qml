import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0
import "../../common"

SettingsGroupBox {
    id: spaceDragGroupBox
    Layout.fillWidth: true

    title: qsTr("Space Drag")

    property string leftOverrideDevice: MoveCenterTabController.leftDragDevice
    property string rightOverrideDevice: MoveCenterTabController.rightDragDevice
    property string customOverrideDevice: MoveCenterTabController.customDragDevice

    ColumnLayout {
        spacing: 0
        anchors.fill: parent

        RowLayout {
            Layout.preferredHeight: rowHeight
            Layout.fillWidth: true
            spacing: 16

            MyToggleButton {
                id: moveShortcutLeft
                text: qsTr("Left Hand")
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.rightMargin: 0
                onCheckedChanged: {
                    MoveCenterTabController.moveShortcutLeft = this.checked
                }
            }

            VerticalSeparator {
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1

                MyPushButton {
                    text: qsTr("Override")
                    onClicked: {
                        spaceDragDeviceDialog.openPopup(qsTr("Left Hand Override"),
                                                        leftOverrideDevice,
                                                        function(device) { MoveCenterTabController.leftDragDevice = device })
                    }
                }

                MyText {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideRight
                    text: leftOverrideDevice === "" ? qsTr("Not Set") : leftOverrideDevice
                }
            }
        }

        LineSeparator {
        }

        RowLayout {
            Layout.preferredHeight: rowHeight
            Layout.fillWidth: true
            spacing: 16

            MyToggleButton {
                id: moveShortcutRight
                text: qsTr("Right Hand")
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.rightMargin: 0
                onCheckedChanged: {
                    MoveCenterTabController.moveShortcutRight = this.checked
                }
            }

            VerticalSeparator {
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1

                MyPushButton {
                    text: qsTr("Override")
                    onClicked: {
                        spaceDragDeviceDialog.openPopup(qsTr("Right Hand Override"),
                                                        rightOverrideDevice,
                                                        function(device) { MoveCenterTabController.rightDragDevice = device })
                    }
                }

                MyText {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideRight
                    text: rightOverrideDevice === "" ? qsTr("Not Set") : rightOverrideDevice
                }
            }
        }

        LineSeparator {
        }

        RowLayout {
            Layout.preferredHeight: rowHeight
            Layout.fillWidth: true
            spacing: 16

            MyToggleButton {
                id: moveShortcutCustom
                text: qsTr("Custom")
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.rightMargin: 0
                onCheckedChanged: {
                    MoveCenterTabController.moveShortcutCustom = this.checked
                }
            }

            VerticalSeparator {
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1

                MyPushButton {
                    text: qsTr("Override")
                    onClicked: {
                        spaceDragDeviceDialog.openPopup(qsTr("Custom Override"),
                                                        customOverrideDevice,
                                                        function(device) { MoveCenterTabController.customDragDevice = device })
                    }
                }

                MyText {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideRight
                    text: customOverrideDevice === "" ? qsTr("Not Set") : customOverrideDevice
                }
            }
        }

        LineSeparator {
        }

        RowLayout {
            Layout.preferredHeight: rowHeight
            Layout.fillWidth: true
            spacing: 16

            RowLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1

                MyText {
                    text: qsTr("Comfort Mode")
                    Layout.rightMargin: 10
                }

                MySlider {
                    id: dragComfortSlider
                    from: 0
                    to: 10
                    stepSize: 1
                    value: 0
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    onValueChanged: {
                        dragComfortText.text = dragComfortSlider.value
                        MoveCenterTabController.dragComfortFactor = dragComfortSlider.value
                    }
                }

                MyText {
                    id: dragComfortText
                    text: "0"
                    horizontalAlignment: Text.AlignRight
                    Layout.preferredWidth: 30
                }
            }

            VerticalSeparator {
            }

            MyToggleButton {
                id: dragBounds
                text: qsTr("Force Bounds")
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.rightMargin: 0
                onCheckedChanged: {
                    MoveCenterTabController.dragBounds = this.checked
                }
            }
        }

        LineSeparator {
        }

        RowLayout {
            Layout.preferredHeight: rowHeight
            Layout.fillWidth: true

            MyText {
                text: qsTr("Drag Multiplier")
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignLeft
            }
            MyTextField {
                id: dragMultText
                text: "1.0"
                keyBoardUID: 157
                Layout.preferredWidth: 120
                horizontalAlignment: Text.AlignHCenter
                function onInputEvent(input) {
                    var val = parseFloat(input)
                    if (!isNaN(val)) {
                        MoveCenterTabController.dragMult = val.toFixed(2)
                        text = MoveCenterTabController.dragMult.toFixed(2)
                    } else {
                        text = MoveCenterTabController.dragMult.toFixed(2)
                    }
                }
            }
            MyPushButton2 {
                Layout.preferredWidth: 50
                text: "1x"
                onClicked: {
                    MoveCenterTabController.dragMult = 1.0
                }
            }
            MyPushButton2 {
                Layout.preferredWidth: 50
                text: "2x"
                onClicked: {
                    MoveCenterTabController.dragMult = 2.0
                }
            }
            MyPushButton2 {
                Layout.preferredWidth: 50
                text: "3x"
                onClicked: {
                    MoveCenterTabController.dragMult = 3.0
                }
            }
        }
    }

    Component.onCompleted: {
        moveShortcutLeft.checked = MoveCenterTabController.moveShortcutLeft
        moveShortcutRight.checked = MoveCenterTabController.moveShortcutRight
        moveShortcutCustom.checked = MoveCenterTabController.moveShortcutCustom
        dragComfortSlider.value = MoveCenterTabController.dragComfortFactor
        dragBounds.checked = MoveCenterTabController.dragBounds
        dragMultText.text = MoveCenterTabController.dragMult.toFixed(2)
    }

    Connections {
        target: MoveCenterTabController

        function onMoveShortcutLeftChanged() {
            moveShortcutLeft.checked = MoveCenterTabController.moveShortcutLeft
        }
        function onMoveShortcutRightChanged() {
            moveShortcutRight.checked = MoveCenterTabController.moveShortcutRight
        }
        function onMoveShortcutCustomChanged() {
            moveShortcutCustom.checked = MoveCenterTabController.moveShortcutCustom
        }
        function onDragComfortFactorChanged() {
            dragComfortSlider.value = MoveCenterTabController.dragComfortFactor
        }
        function onDragBoundsChanged() {
            dragBounds.checked = MoveCenterTabController.dragBounds
        }
        function onDragMultChanged() {
            dragMultText.text = MoveCenterTabController.dragMult.toFixed(2)
        }
    }
}
