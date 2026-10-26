import QtQuick 2.7
import QtQuick.Controls.Basic
import ovras.advsettings
import "." // QTBUG-34418, singletons require explicit import to load qmldir file
// Button With a background
Button {
    // Overload this
    // Empty string = no icon
    property string iconPath: ""

    property bool activationSoundEnabled: true
    hoverEnabled: true
    leftPadding: 18
    rightPadding: 18
    topPadding: 6
    bottomPadding: 6
    contentItem: MyText {
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        text: parent.text
        color: parent.enabled ? ((parent.activeFocus || parent.hovered) ? "#ffffff" : "#dcdedf") : "#5d636b"
    }
    background: Rectangle {
        radius: 3
        color: parent.enabled ? (parent.down ? "#1a9fff" : ((parent.activeFocus || parent.hovered) ? "#4b5361" : "#3a4049")) : "#32363e"
    }

    Image {
        source: iconPath
        height: parent.height
        width: height
    }

    onHoveredChanged: {
        if (hovered && !(Window.activeFocusItem && Window.activeFocusItem.keyBoardUID !== undefined)) {
            forceActiveFocus()
        } else {
            focus = false
        }
    }

    onClicked: {
        if (activationSoundEnabled) {
			OverlayController.playActivationSound()
        }
    }
    Connections {
    target: OverlayController
    }
}
