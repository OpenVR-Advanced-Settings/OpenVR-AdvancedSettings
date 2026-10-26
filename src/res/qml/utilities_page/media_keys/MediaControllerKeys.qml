import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0
import "../../common"

SettingsGroupBox {
    id: mediaKeysGroupBox
    Layout.fillWidth: true

    title: qsTr("Media Control Keys")
    ColumnLayout {
        spacing: 0
        anchors.fill: parent

        RowLayout {
            Layout.preferredHeight: rowHeight
            property string playPauseButtonPath: "qrc:/qt/qml/AdvancedSettings/img/audio/media_keys/outline_play_pause_white_24dp.svg"
            property string stopButtonPath: "qrc:/qt/qml/AdvancedSettings/img/audio/media_keys/outline_stop_white_24dp.svg"
            property string previousButtonPath: "qrc:/qt/qml/AdvancedSettings/img/audio/media_keys/outline_skip_previous_white_24dp.svg"
            property string nextButtonPath: "qrc:/qt/qml/AdvancedSettings/img/audio/media_keys/outline_skip_next_white_24dp.svg"

            MediaButton {
                id: previousSongButton
                imagePath: parent.previousButtonPath
                onClicked: {
                    UtilitiesTabController.sendMediaPreviousSong()
                }
            }

            MediaButton {
                id: stopSongButton
                imagePath: parent.stopButtonPath
                onClicked: {
                    UtilitiesTabController.sendMediaStopSong()
                }
            }

            MediaButton {
                id: playPauseSongButton
                imagePath: parent.playPauseButtonPath
                onClicked: {
                    UtilitiesTabController.sendMediaPausePlay()
                }
            }

            MediaButton {
                id: nextSongButton
                imagePath: parent.nextButtonPath
                onClicked: {
                    UtilitiesTabController.sendMediaNextSong()
                }
            }
        }
    }
}
