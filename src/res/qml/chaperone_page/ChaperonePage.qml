import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0
import "." // QTBUG-34418, singletons require explicit import to load qmldir file
import "../common"
import "change_orientation"
import "proximity_warnings"
import "chaperoneboundscolor"
import "chaperonemisc"

MyStackViewPage {
    headerText: qsTr("Chaperone Settings")

    // Every group box row on this page uses this height.
    readonly property int groupBoxRowHeight: 44

    MyDialogOkPopup {
        id: chaperoneMessageDialog
        function showMessage(title, text) {
            dialogTitle = title
            dialogText = text
            open()
        }
    }

    MyDialogOkCancelPopup {
        id: chaperoneDeleteProfileDialog
        property int profileIndex: -1
        dialogTitle: qsTr("Delete Profile")
        dialogText: qsTr("Do you really want to delete this profile?")
        onClosed: {
            if (okClicked) {
                ChaperoneTabController.deleteChaperoneProfile(profileIndex)
            }
        }
    }

    MyDialogOkCancelPopup {
        id: chaperoneNewProfileDialog
        dialogTitle: qsTr("Create New Profile")
        dialogWidth: 800
        dialogHeight: 680
        dialogContentItem: ColumnLayout {
            RowLayout {
                Layout.topMargin: 16
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                MyText {
                    text: qsTr("Name ")
                }
                MyTextField {
                    id: chaperoneNewProfileName
                    keyBoardUID: 390
                    color: "#ffffff"
                    text: ""
                    Layout.fillWidth: true
                    font.pointSize: 16
                    function onInputEvent(input) {
                        chaperoneNewProfileName.text = input
                    }
                }
            }
            MyText {
                Layout.topMargin: 16
                text: qsTr("What to include")
            }
            Flickable {
                id: chaperoneNewProfileIncludeFlickable
                Layout.preferredWidth: 760
                Layout.preferredHeight: 420
                clip: true
                contentWidth: width
                contentHeight: chaperoneNewProfileIncludeColumn.implicitHeight
                flickableDirection: Flickable.VerticalFlick
                boundsBehavior: Flickable.StopAtBounds
                interactive: contentHeight > height

                ScrollBar.vertical: ScrollBar {
                    policy: chaperoneNewProfileIncludeFlickable.interactive ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                    contentItem: Rectangle {
                        implicitWidth: 6
                        radius: 3
                        color: parent.pressed ? "#8b929a" : "#4b5361"
                    }
                }

                ColumnLayout {
                    id: chaperoneNewProfileIncludeColumn
                    width: chaperoneNewProfileIncludeFlickable.width
                    spacing: 0
                    MyToggleButton {
                        id: chaperoneNewProfileIncludeGeometry
                        Layout.leftMargin: 32
                        Layout.rightMargin: 20
                        Layout.fillWidth: true
                        topPadding: 2
                        bottomPadding: 2
                        text: qsTr("Chaperone Geometry")
                    }
                    MyToggleButton {
                        id: chaperoneNewProfileIncludeStyle
                        Layout.leftMargin: 32
                        Layout.rightMargin: 20
                        Layout.fillWidth: true
                        topPadding: 2
                        bottomPadding: 2
                        text: qsTr("Chaperone Style")
                    }
                    MyToggleButton {
                        id: chaperoneNewProfileIncludeBoundsColor
                        Layout.leftMargin: 32
                        Layout.rightMargin: 20
                        Layout.fillWidth: true
                        topPadding: 2
                        bottomPadding: 2
                        text: qsTr("Chaperone Color")
                    }
                    MyToggleButton {
                        id: chaperoneNewProfileIncludeVisibility
                        Layout.leftMargin: 32
                        Layout.rightMargin: 20
                        Layout.fillWidth: true
                        topPadding: 2
                        bottomPadding: 2
                        text: qsTr("Visibility Setting")
                    }
                    MyToggleButton {
                        id: chaperoneNewProfileIncludeFadeDistance
                        Layout.leftMargin: 32
                        Layout.rightMargin: 20
                        Layout.fillWidth: true
                        topPadding: 2
                        bottomPadding: 2
                        text: qsTr("Fade Distance Setting")
                    }
                    MyToggleButton {
                        id: chaperoneNewProfileIncludeCenterMarker
                        Layout.leftMargin: 32
                        Layout.rightMargin: 20
                        Layout.fillWidth: true
                        topPadding: 2
                        bottomPadding: 2
                        text: qsTr("Center Marker Setting")
                    }
                    MyToggleButton {
                        id: chaperoneNewProfileIncludePlaySpaceMarker
                        Layout.leftMargin: 32
                        Layout.rightMargin: 20
                        Layout.fillWidth: true
                        topPadding: 2
                        bottomPadding: 2
                        text: qsTr("Play Space Marker Setting")
                    }
                    MyToggleButton {
                        id: chaperoneNewProfileIncludeFloorBoundsMarker
                        Layout.leftMargin: 32
                        Layout.rightMargin: 20
                        Layout.fillWidth: true
                        topPadding: 2
                        bottomPadding: 2
                        text: qsTr("Floor Bounds Always On Setting")
                    }
                    MyToggleButton {
                        id: chaperoneNewProfileIncludeForceBounds
                        Layout.leftMargin: 32
                        Layout.rightMargin: 20
                        Layout.fillWidth: true
                        topPadding: 2
                        bottomPadding: 2
                        text: qsTr("Force Bounds Setting")
                    }
                    MyToggleButton {
                        id: chaperoneNewProfileIncludeProximityWarnings
                        Layout.leftMargin: 32
                        Layout.rightMargin: 20
                        Layout.fillWidth: true
                        topPadding: 2
                        bottomPadding: 2
                        text: qsTr("Proximity Warning Settings")
                    }
                }
            }
        }
        onClosed: {
            if (okClicked) {
                if (chaperoneNewProfileName.text == "") {
                    chaperoneMessageDialog.showMessage(qsTr("Create New Profile"), qsTr("ERROR: Empty profile name."))
                } else if (!chaperoneNewProfileIncludeGeometry.checked
                            && !chaperoneNewProfileIncludeVisibility.checked
                            && !chaperoneNewProfileIncludeFadeDistance.checked
                            && !chaperoneNewProfileIncludeCenterMarker.checked
                            && !chaperoneNewProfileIncludePlaySpaceMarker.checked
                            && !chaperoneNewProfileIncludeFloorBoundsMarker.checked
                            && !chaperoneNewProfileIncludeBoundsColor.checked
                            && !chaperoneNewProfileIncludeStyle.checked
                            && !chaperoneNewProfileIncludeForceBounds.checked
                            && !chaperoneNewProfileIncludeProximityWarnings.checked) {
                    chaperoneMessageDialog.showMessage(qsTr("Create New Profile"), qsTr("ERROR: Nothing included."))
                } else if ( Math.abs(MoveCenterTabController.offsetX) > 0.00000000001
                           || Math.abs(MoveCenterTabController.offsetY) > 0.00000000001
                           || Math.abs(MoveCenterTabController.offsetZ) > 0.00000000001
                           || MoveCenterTabController.rotation !== 0) {
                    chaperoneMessageDialog.showMessage(qsTr("Create New Profile"), qsTr("ERROR: Offsets not reset."))
                } else {
                    ChaperoneTabController.addChaperoneProfile(chaperoneNewProfileName.text,
                                                               chaperoneNewProfileIncludeGeometry.checked,
                                                               chaperoneNewProfileIncludeVisibility.checked,
                                                               chaperoneNewProfileIncludeFadeDistance.checked,
                                                               chaperoneNewProfileIncludeCenterMarker.checked,
                                                               chaperoneNewProfileIncludePlaySpaceMarker.checked,
                                                               chaperoneNewProfileIncludeFloorBoundsMarker.checked,
                                                               chaperoneNewProfileIncludeBoundsColor.checked,
                                                               chaperoneNewProfileIncludeStyle.checked,
                                                               chaperoneNewProfileIncludeForceBounds.checked,
                                                               chaperoneNewProfileIncludeProximityWarnings.checked)
                }

            }
        }
        function openPopup() {
            chaperoneNewProfileName.text = ""
            chaperoneNewProfileIncludeGeometry.checked = false
            chaperoneNewProfileIncludeVisibility.checked = false
            chaperoneNewProfileIncludeFadeDistance.checked = false
            chaperoneNewProfileIncludeCenterMarker.checked = false
            chaperoneNewProfileIncludePlaySpaceMarker.checked = false
            chaperoneNewProfileIncludeFloorBoundsMarker.checked = false
            chaperoneNewProfileIncludeBoundsColor.checked = false
            chaperoneNewProfileIncludeStyle.checked = false
            chaperoneNewProfileIncludeForceBounds.checked = false
            chaperoneNewProfileIncludeProximityWarnings.checked = false
            open()
        }
    }


    content: ColumnLayout {
        spacing: 8

        SettingsGroupBox {
            rowHeight: groupBoxRowHeight
            title: qsTr("Profiles")
            ColumnLayout {
                anchors.fill: parent
                spacing: 0
                RowLayout {
                    Layout.preferredHeight: groupBoxRowHeight
                    spacing: 18

                    MyText {
                        text: qsTr("Profile")
                    }

                    MyComboBox {
                        id: chaperoneProfileComboBox
                        Layout.fillWidth: true
                        model: [""]
                        onCurrentIndexChanged: {
                            if (currentIndex > 0) {
                                chaperoneApplyProfileButton.enabled = true
                                chaperoneDeleteProfileButton.enabled = true
                            } else {
                                chaperoneApplyProfileButton.enabled = false
                                chaperoneDeleteProfileButton.enabled = false
                            }
                        }
                    }

                    MyPushButton {
                        id: chaperoneApplyProfileButton
                        enabled: false
                        Layout.preferredWidth: 200
                        text: qsTr("Apply")
                        onClicked: {
                            if (chaperoneProfileComboBox.currentIndex > 0) {
                                ChaperoneTabController.applyChaperoneProfile(chaperoneProfileComboBox.currentIndex - 1)
                                chaperoneProfileComboBox.currentIndex = 0
                            }
                        }
                    }
                }
                LineSeparator {
                }

                RowLayout {
                    Layout.preferredHeight: groupBoxRowHeight
                    spacing: 18
                    Item {
                        Layout.fillWidth: true
                    }
                    MyPushButton {
                        id: chaperoneDeleteProfileButton
                        enabled: false
                        Layout.preferredWidth: 200
                        text: qsTr("Delete Profile")
                        onClicked: {
                            if (chaperoneProfileComboBox.currentIndex > 0) {
                                chaperoneDeleteProfileDialog.profileIndex = chaperoneProfileComboBox.currentIndex - 1
                                chaperoneDeleteProfileDialog.open()
                            }
                        }
                    }
                    MyPushButton {
                        Layout.preferredWidth: 200
                        text: qsTr("New Profile")
                        onClicked: {
                            chaperoneNewProfileDialog.openPopup()
                        }
                    }
                }
            }
        }

        SettingsGroupBox {
            rowHeight: groupBoxRowHeight
            title: qsTr("Boundaries")
            ColumnLayout {
                anchors.fill: parent
                spacing: 0
                RowLayout {
                    Layout.preferredHeight: groupBoxRowHeight
                    MyText {
                        text: qsTr("Height")
                        Layout.rightMargin: 12
                        Layout.preferredWidth: 200
                    }
                    MyPushButton2 {
                        text: "-"
                        Layout.preferredWidth: 40
                        onClicked: {
                            chaperoneHeightSlider.decrease()
                        }
                    }
                    MySlider {
                        id: chaperoneHeightSlider
                        from: 0.01
                        to: 5.0
                        stepSize: 0.01
                        value: 2.0
                        Layout.fillWidth: true
                        onPositionChanged: {
                            var val = (this.from + ( this.position  * (this.to - this.from))).toFixed(2)
                            if (activeFocus) {
                                ChaperoneTabController.setHeight(val, false);
                            }
                            chaperoneHeightText.text = val
                        }
                        onValueChanged: {
                            ChaperoneTabController.setHeight(value.toFixed(2), false)
                        }
                    }
                    MyPushButton2 {
                        text: "+"
                        Layout.preferredWidth: 40
                        onClicked: {
                            chaperoneHeightSlider.increase()
                        }
                    }
                    MyTextField {
                        id: chaperoneHeightText
                        text: "0.00"
                        keyBoardUID: 303
                        Layout.preferredWidth: 100
                        Layout.leftMargin: 10
                        horizontalAlignment: Text.AlignHCenter
                        function onInputEvent(input) {
                            var val = parseFloat(input)
                            if (!isNaN(val)) {
                                if (val < 0.01) {
                                    val = 0.01
                                }
                                var v = val.toFixed(2)
                                if (v <= chaperoneHeightSlider.to) {
                                    chaperoneHeightSlider.value = v
                                } else {
                                    ChaperoneTabController.setHeight(v, false)
                                }
                            }
                            text = ChaperoneTabController.height.toFixed(2)
                        }
                    }
                }
                LineSeparator {
                }
                RowLayout {
                    Layout.preferredHeight: groupBoxRowHeight
                    MyText {
                        text: qsTr("Visibility")
                        Layout.rightMargin: 12
                        Layout.preferredWidth: 200
                    }
                    MyPushButton2 {
                        id: chaperoneVisibilityMinus
                        text: "-"
                        Layout.preferredWidth: 40
                        onClicked: {
                            chaperoneVisibilitySlider.value -= 0.05
                        }
                    }
                    MySlider {
                        id: chaperoneVisibilitySlider
                        from: 0.3
                        to: 1.0
                        stepSize: 0.01
                        value: 0.6
                        Layout.fillWidth: true
                        onPositionChanged: {
                            var val = (this.value * 100)
                            chaperoneVisibilityText.text = Math.round(val) + "%"
                        }
                        onValueChanged: {
                            ChaperoneTabController.setBoundsVisibility(value.toFixed(2), false)
                        }
                    }
                    MyPushButton2 {
                        id: chaperoneVisibilityPlus
                        text: "+"
                        Layout.preferredWidth: 40
                        onClicked: {
                            chaperoneVisibilitySlider.value += 0.05
                        }
                    }
                    MyTextField {
                        id: chaperoneVisibilityText
                        text: "60.00"
                        keyBoardUID: 301
                        Layout.preferredWidth: 100
                        Layout.leftMargin: 10
                        horizontalAlignment: Text.AlignHCenter
                        function onInputEvent(input) {
                            var val = parseFloat(input)
                            if (!isNaN(val)) {
                                if (val < 30.0) {
                                    val = 30.0
                                } else if (val > 100.0) {
                                    val = 100.0
                                }
                                if(val>100){
                                    val = 100.0
                                }
                                var v = (val/100).toFixed(2)
                                if (v <= chaperoneVisibilitySlider.to) {
                                    chaperoneVisibilitySlider.value = v
                                } else {
                                    ChaperoneTabController.setBoundsVisibility(v, false)
                                }
                            }
                            text = Math.round(ChaperoneTabController.boundsVisibility * 100) + "%"
                        }
                    }
                }
                LineSeparator {
                }
                RowLayout {
                    Layout.preferredHeight: groupBoxRowHeight
                    MyText {
                        text: qsTr("Fade Distance")
                        Layout.rightMargin: 12
                        Layout.preferredWidth: 200
                    }
                    MyPushButton2 {
                        id: chaperoneFadeDistanceMinus
                        text: "-"
                        Layout.preferredWidth: 40
                        onClicked: {
                            chaperoneFadeDistanceSlider.decrease()
                        }
                    }
                    MySlider {
                        id: chaperoneFadeDistanceSlider
                        from: 0.0
                        to: 2.0
                        stepSize: 0.1
                        value: 0.7
                        Layout.fillWidth: true
                        onPositionChanged: {
                            var val = this.from + ( this.position  * (this.to - this.from))
                            chaperoneFadeDistanceText.text = val.toFixed(1)
                        }
                        onValueChanged: {
                            ChaperoneTabController.setFadeDistance(this.value.toFixed(1), false)
                        }
                    }
                    MyPushButton2 {
                        id: chaperoneFadeDistancePlus
                        text: "+"
                        Layout.preferredWidth: 40
                        onClicked: {
                            chaperoneFadeDistanceSlider.increase()
                        }
                    }
                    MyTextField {
                        id: chaperoneFadeDistanceText
                        text: "0.00"
                        keyBoardUID: 302
                        Layout.preferredWidth: 100
                        Layout.leftMargin: 10
                        horizontalAlignment: Text.AlignHCenter
                        function onInputEvent(input) {
                            var val = parseFloat(input)
                            if (!isNaN(val)) {
                                if (val < 0.0) {
                                    val = 0.0
                                }
                                var v = val.toFixed(1)
                                if (v <= chaperoneFadeDistanceSlider.to) {
                                    chaperoneFadeDistanceSlider.value = v
                                } else {
                                    ChaperoneTabController.setFadeDistance(v, false)
                                }
                            }
                            text = ChaperoneTabController.fadeDistance.toFixed(1)
                        }
                    }
                }
                LineSeparator {
                }
                RowLayout {
                    Layout.preferredHeight: groupBoxRowHeight
                    Layout.fillWidth: true
                    spacing: 16
                    MyToggleButton {
                        id: chaperoneDisableChaperone
                        text: qsTr("Disable Chaperone")
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.rightMargin: 0
                        onToggled: {
                            ChaperoneTabController.setDisableChaperone(this.checked, false)
                        }
                        // UI state only, also runs when checked is set from code
                        onCheckedChanged: {
                            if(this.checked || ChaperoneTabController.chaperoneDimHeight > 0.0){
                                chaperoneFadeDistanceMinus.enabled = false;
                                chaperoneFadeDistancePlus.enabled = false;
                                chaperoneFadeDistanceSlider.enabled = false;
                                chaperoneFadeDistanceText.enabled = false;

                            }else{
                                chaperoneFadeDistanceMinus.enabled = true;
                                chaperoneFadeDistancePlus.enabled = true;
                                chaperoneFadeDistanceSlider.enabled = true;
                                chaperoneFadeDistanceText.enabled = true;
                            }
                        }
                    }
                    VerticalSeparator {
                    }
                    MyToggleButton {
                        id: chaperoneForceBoundsToggle
                        text: qsTr("Force Bounds")
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.rightMargin: 0
                        onToggled: {
                            ChaperoneTabController.setForceBounds(this.checked, false)
                        }
                    }
                }
                LineSeparator {
                }
                RowLayout {
                    Layout.preferredHeight: groupBoxRowHeight
                    Layout.fillWidth: true
                    spacing: 16
                    MyToggleButton {
                        id: chaperonePlaySpaceToggle
                        text: qsTr("Play Space")
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.rightMargin: 0
                        onToggled: {
                            ChaperoneTabController.setPlaySpaceMarker(this.checked, false)
                        }
                    }
                    VerticalSeparator {
                    }
                    MyToggleButton {
                        id: chaperoneCenterMarkerToggle
                        text: qsTr("Center Marker")
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.rightMargin: 0
                        onToggled: {
                            ChaperoneTabController.setCenterMarkerNew(this.checked, false)
                        }
                    }
                }
            }
        }

        ChangeOrientationGroupBox { rowHeight: groupBoxRowHeight }

        ChaperoneBoundsColorGroupBox { rowHeight: groupBoxRowHeight }

        ChaperoneMiscGroupBox { rowHeight: groupBoxRowHeight }

        ProximityWarningsGroupBox { rowHeight: groupBoxRowHeight }


        Item { Layout.fillHeight: true; Layout.fillWidth: true}

        RowLayout {
            Layout.fillWidth: true

            MyPushButton {
                id: chaperoneResetButton
                text: qsTr("Reset")
                Layout.preferredWidth: 250
                onClicked: {
                    ChaperoneTabController.reset()
                }
            }

            Item { Layout.fillWidth: true}

            MyPushButton {
                id: chaperoneReloadFromDiskButton
                text: qsTr("Reload from Disk")
                Layout.preferredWidth: Math.max(250, implicitWidth)
                onClicked: {
                    ChaperoneTabController.reloadFromDisk()
                }
            }
        }

        Component.onCompleted: {
            chaperoneVisibilitySlider.value = ChaperoneTabController.boundsVisibility
            if(chaperoneVisibilitySlider.value < 0.3){
                chaperoneVisibilitySlider.value = 0.3
            }

            var d = ChaperoneTabController.fadeDistance.toFixed(1)
            if (d <= chaperoneFadeDistanceSlider.to) {
                chaperoneFadeDistanceSlider.value = d
            }
            chaperoneFadeDistanceText.text = d
            var h = ChaperoneTabController.height.toFixed(2)
            if (h <= chaperoneHeightSlider.to) {
                chaperoneHeightSlider.value = h
            }
            chaperoneHeightText.text = h
            chaperoneCenterMarkerToggle.checked = ChaperoneTabController.centerMarkerNew
            //We Need a Set call on init in order to display the overlay!
            ChaperoneTabController.setCenterMarkerNew(chaperoneCenterMarkerToggle.checked);
            chaperonePlaySpaceToggle.checked = ChaperoneTabController.playSpaceMarker
            chaperoneForceBoundsToggle.checked = ChaperoneTabController.forceBounds
            chaperoneDisableChaperone.checked = ChaperoneTabController.disableChaperone
            var dim = ChaperoneTabController.chaperoneDimHeight
            if(dim > 0.0 || chaperoneDisableChaperone.checked){
                chaperoneFadeDistanceMinus.enabled = false;
                chaperoneFadeDistancePlus.enabled = false;
                chaperoneFadeDistanceSlider.enabled = false;
                chaperoneFadeDistanceText.enabled = false;

            }else{
                chaperoneFadeDistanceMinus.enabled = true;
                chaperoneFadeDistancePlus.enabled = true;
                chaperoneFadeDistanceSlider.enabled = true;
                chaperoneFadeDistanceText.enabled = true;
            }
            reloadChaperoneProfiles()
        }

        Connections {
            target: ChaperoneTabController
            function onBoundsVisibilityChanged() {
                if (Math.abs(chaperoneVisibilitySlider.value - ChaperoneTabController.boundsVisibility) > 0.008) {
                    chaperoneVisibilitySlider.value = ChaperoneTabController.boundsVisibility
                }
            }
            function onFadeDistanceChanged() {
                var d = ChaperoneTabController.fadeDistance.toFixed(1)
                if (d <= chaperoneFadeDistanceSlider.to && Math.abs(chaperoneFadeDistanceSlider.value - d) > 0.008) {
                    chaperoneFadeDistanceSlider.value = d
                }
                chaperoneFadeDistanceText.text = d
            }
            function onHeightChanged() {
                var h = ChaperoneTabController.height.toFixed(2)
                if (h <= chaperoneHeightSlider.to && Math.abs(chaperoneHeightSlider.value - h) > 0.008) {
                    chaperoneHeightSlider.value = h
                }
                chaperoneHeightText.text = h
            }
            function onChaperoneDimHeightChanged() {
                var dim = ChaperoneTabController.chaperoneDimHeight
                if(dim > 0.0 || chaperoneDisableChaperone.checked){
                    chaperoneFadeDistanceMinus.enabled = false;
                    chaperoneFadeDistancePlus.enabled = false;
                    chaperoneFadeDistanceSlider.enabled = false;
                    chaperoneFadeDistanceText.enabled = false;

                }else{
                    chaperoneFadeDistanceMinus.enabled = true;
                    chaperoneFadeDistancePlus.enabled = true;
                    chaperoneFadeDistanceSlider.enabled = true;
                    chaperoneFadeDistanceText.enabled = true;
                }
            }
            function onCenterMarkerNewChanged() {
                chaperoneCenterMarkerToggle.checked = ChaperoneTabController.centerMarkerNew
            }
            function onPlaySpaceMarkerChanged() {
                chaperonePlaySpaceToggle.checked = ChaperoneTabController.playSpaceMarker
            }
            function onForceBoundsChanged() {
                chaperoneForceBoundsToggle.checked = ChaperoneTabController.forceBounds
            }
            function onChaperoneProfilesUpdated() {
                reloadChaperoneProfiles()
            }
        }
    }

    function reloadChaperoneProfiles() {
        var profiles = [""]
        var profileCount = ChaperoneTabController.getChaperoneProfileCount()
        for (var i = 0; i < profileCount; i++) {
            profiles.push(ChaperoneTabController.getChaperoneProfileName(i))
        }
        chaperoneProfileComboBox.currentIndex = 0
        chaperoneProfileComboBox.model = profiles
    }
}
