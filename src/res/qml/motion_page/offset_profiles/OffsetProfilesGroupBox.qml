import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0
import "../../common"

SettingsGroupBox {
    id: offsetProfilesGroupBox
    Layout.fillWidth: true

    title: qsTr("Profiles")

    // The dialogs live on the page so they cover it, the page opens them on these.
    signal newProfileRequested()
    signal deleteProfileRequested(int profileIndex)

    ColumnLayout {
        spacing: 0
        anchors.fill: parent
        RowLayout {
            Layout.preferredHeight: rowHeight
            MyText {
                text: qsTr("Tracking Universe")
                Layout.preferredWidth: 230
            }
            MyText {
                id: spaceModeText
                font.bold: true
                // A binding (not assigned from JS) so it retranslates on language change.
                text: MoveCenterTabController.trackingUniverse === 0 ? qsTr("Sitting")
                    : MoveCenterTabController.trackingUniverse === 1 ? qsTr("Standing")
                    : qsTr("Unknown(%1)").arg(MoveCenterTabController.trackingUniverse)
            }
        }

        LineSeparator {
        }

        ColumnLayout {
            id: profileSection
            spacing: 0
            RowLayout {
                Layout.preferredHeight: rowHeight
                spacing: 18

                MyText {
                    text: qsTr("Profile")
                }

                MyComboBox {
                    id: offsetProfileComboBox
                    Layout.fillWidth: true
                    model: [""]
                    onCurrentIndexChanged: {
                        if (currentIndex > 0) {
                            offsetApplyProfileButton.enabled = true
                            offsetDeleteProfileButton.enabled = true
                        } else {
                            offsetApplyProfileButton.enabled = false
                            offsetDeleteProfileButton.enabled = false
                        }
                    }
                }

                MyPushButton {
                    id: offsetApplyProfileButton
                    enabled: false
                    Layout.preferredWidth: 200
                    text: qsTr("Apply")
                    onClicked: {
                        if (offsetProfileComboBox.currentIndex > 0) {
                            MoveCenterTabController.applyOffsetProfile(offsetProfileComboBox.currentIndex - 1)
                            offsetProfileComboBox.currentIndex = 0
                        }
                    }
                }
            }
            LineSeparator {
            }

            RowLayout {
                Layout.preferredHeight: rowHeight
                spacing: 18
                Item {
                    Layout.fillWidth: true
                }
                MyPushButton {
                    id: offsetDeleteProfileButton
                    enabled: false
                    Layout.preferredWidth: 200
                    text: qsTr("Delete Profile")
                    onClicked: {
                        if (offsetProfileComboBox.currentIndex > 0) {
                            offsetProfilesGroupBox.deleteProfileRequested(offsetProfileComboBox.currentIndex - 1)
                        }
                    }
                }
                MyPushButton {
                    Layout.preferredWidth: 200
                    text: qsTr("New Profile")
                    onClicked: {
                        offsetProfilesGroupBox.newProfileRequested()
                    }
                }
            }
        }
    }

    function reloadOffsetProfiles() {
        var profiles = [""]
        var profileCount = MoveCenterTabController.getOffsetProfileCount()
        for (var i = 0; i < profileCount; i++) {
            profiles.push(MoveCenterTabController.getOffsetProfileName(i))
        }
        offsetProfileComboBox.currentIndex = 0
        offsetProfileComboBox.model = profiles
    }

    Component.onCompleted: {
        reloadOffsetProfiles()
    }

    Connections {
        target: MoveCenterTabController
        function onOffsetProfilesUpdated() {
            reloadOffsetProfiles()
        }
    }
}
