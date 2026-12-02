import QtQuick 2.7
import QtQuick.Controls.Basic
import ovras.advsettings 1.0

TextField {
	property int keyBoardUID: 0
    property string savedText: ""
    property bool active: false
    id: myTextField
    color: "#ffffff"
    text: ""
    font.pointSize: 16
    leftPadding: 10
    rightPadding: 10
    topPadding: 6
    bottomPadding: 6
    background: Button {
        hoverEnabled: true
        background: Rectangle {
            color: parent.hovered ? "#262a31" : "#1d2026"
            border.width: 1
            border.color: myTextField.activeFocus ? "#1a9fff" : "#3a4049"
            radius: 3
        }
        onClicked: {
            myTextField.forceActiveFocus()
            active = true;
        }
    }
    onActiveFocusChanged: {
        if (activeFocus) {
            active = true;
            if (!OverlayController.desktopMode) {
                OverlayController.showKeyboard(text, keyBoardUID)
            }
            //savedText = text
        }
        //When box loses focus apply changes
        else{
            myTextField.onInputEvent(text)
            active = false;
            if (!OverlayController.desktopMode) {
                OverlayController.hideKeyboard(keyBoardUID)
            }
        }
    }
    //Enter/Return drops focus, which applies the text via onActiveFocusChanged
    onAccepted: {
        myTextField.focus = false
    }
    function onInputEvent(input) {
        text = input
	}
    Connections {
        target: OverlayController

        function onSubmitLastTextField(value) {
            //value here is UID
            if(value == 0){
                active = false;
                return;
            }

            if(value == keyBoardUID && active == true){
                myTextField.onInputEvent(text)
                active = false;
            }
        }

        function onKeyBoardInputSignal(input, userValue) {
            if (userValue == keyBoardUID) {
                if(input == '\b'){
                    if (selectionStart !== selectionEnd) {
                        remove(selectionStart, selectionEnd)
                    } else if (cursorPosition > 0) {
                        remove(cursorPosition - 1, cursorPosition)
                    }
                    return
                }
                else if(input == '\x7f'){
                    if (selectionStart !== selectionEnd) {
                        remove(selectionStart, selectionEnd)
                    } else {
                        remove(cursorPosition, cursorPosition + 1)
                    }
                    return;
                }
                else if(input == '\n'){
                    if(!OverlayController.desktopMode){
                        //myTextField.onInputEvent(input)
                        myTextField.focus = false;
                    }
                    return;
                }
                else if(input=='\r'){
                    return;
                }
                else{
                    if (selectionStart !== selectionEnd) {
                        remove(selectionStart, selectionEnd)
                    }
                    insert(cursorPosition, input)
                }
                //if (myTextField.text !== input) {
                //    myTextField.onInputEvent(input)
                //}

            }
        }
    }
}
