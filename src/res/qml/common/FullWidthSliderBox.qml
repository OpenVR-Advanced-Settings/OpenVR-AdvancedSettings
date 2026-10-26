import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0

SettingsGroupBox {
    // Public properties
    // Overload
    property alias headerMessage: sliderBox.title
    property alias sliderText: steamDesktopForwardText.text
    property alias sliderValue: steamDesktopForwardSlider.value
    property alias lowerLimit: steamDesktopForwardSlider.from
    property alias upperLimit: steamDesktopForwardSlider.to
    property alias kbUID: steamDesktopForwardText.keyBoardUID


    function onValueChanged(value) {

    }

    function onComponentComplete() {

    }


    // Private properties
    id: sliderBox
    Layout.fillWidth: true
    title: qsTr("MISSING HEADER TEXT")

    property real sliderStepSize: 0.10
    readonly property real rightLeftLimit: 4.0

    ColumnLayout {
        anchors.fill: parent

        ColumnLayout {
            RowLayout {
                MyPushButton2 {
                    Layout.preferredWidth: 40
                    text: "-"
                    onClicked: {
                        steamDesktopForwardSlider.value -= sliderStepSize
                    }
                }

                MySlider {
                    id: steamDesktopForwardSlider
                    from: -rightLeftLimit
                    to: rightLeftLimit
                    stepSize: sliderStepSize
                    Layout.fillWidth: true
                    onValueChanged: {
                        sliderBox.onValueChanged(this.value)
                    }
                }

                MyPushButton2 {
                    Layout.preferredWidth: 40
                    text: "+"
                    onClicked: {
                        steamDesktopForwardSlider.value += sliderStepSize
                    }
                }

                MyTextField {
                    id: steamDesktopForwardText
                    text: "0.0"
                    keyBoardUID: 611
                    Layout.preferredWidth: 100
                    Layout.leftMargin: 10
                    horizontalAlignment: Text.AlignHCenter
                }
            }
        }
    }
    Component.onCompleted: {
        sliderBox.onComponentComplete()
    }
}
