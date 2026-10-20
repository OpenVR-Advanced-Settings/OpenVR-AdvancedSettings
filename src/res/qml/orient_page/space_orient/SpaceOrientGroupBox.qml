import QtQuick 2.7
import QtQuick.Controls 2.0
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0
import "../../common"

// Left/right override devices are UI only for now. Empty string means not set.
SettingsGroupBox {
    id: spaceOrientGroupBox
    Layout.fillWidth: true

    title: qsTr("Space Orient")

    property string leftOverrideDevice: ""
    property string rightOverrideDevice: ""
    property string customOverrideDevice: MoveCenterTabController.customOrientDevice

    ColumnLayout {
        spacing: 0
        anchors.fill: parent

        RowLayout {
            Layout.preferredHeight: rowHeight
            Layout.fillWidth: true
            spacing: 16

            MyToggleButton {
                id: orientShortcutLeft
                text: qsTr("Left Hand")
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.rightMargin: 0
                onCheckedChanged: {
                    MoveCenterTabController.orientShortcutLeft = this.checked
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
                        spaceOrientDeviceDialog.openPopup(qsTr("Left Hand Override"),
                                                          leftOverrideDevice,
                                                          function(device) { leftOverrideDevice = device })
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
                id: orientShortcutRight
                text: qsTr("Right Hand")
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.rightMargin: 0
                onCheckedChanged: {
                    MoveCenterTabController.orientShortcutRight = this.checked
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
                        spaceOrientDeviceDialog.openPopup(qsTr("Right Hand Override"),
                                                          rightOverrideDevice,
                                                          function(device) { rightOverrideDevice = device })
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
                id: orientShortcutCustom
                text: qsTr("Custom")
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.rightMargin: 0
                onCheckedChanged: {
                    MoveCenterTabController.orientShortcutCustom = this.checked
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
                        spaceOrientDeviceDialog.openPopup(qsTr("Custom Override"),
                                                          customOverrideDevice,
                                                          function(device) { MoveCenterTabController.customOrientDevice = device })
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
    }

    Component.onCompleted: {
        orientShortcutLeft.checked = MoveCenterTabController.orientShortcutLeft
        orientShortcutRight.checked = MoveCenterTabController.orientShortcutRight
        orientShortcutCustom.checked = MoveCenterTabController.orientShortcutCustom
    }

    Connections {
        target: MoveCenterTabController

        function onOrientShortcutLeftChanged() {
            orientShortcutLeft.checked = MoveCenterTabController.orientShortcutLeft
        }
        function onOrientShortcutRightChanged() {
            orientShortcutRight.checked = MoveCenterTabController.orientShortcutRight
        }
        function onOrientShortcutCustomChanged() {
            orientShortcutCustom.checked = MoveCenterTabController.orientShortcutCustom
        }
    }
}
