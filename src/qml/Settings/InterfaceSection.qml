pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import GladTranslate
import "../Common"

Item {
    id: root

    signal edited()
    signal wizardRequested()

    property string snapshotLanguage: ""
    property int snapshotTheme: -1

    function beginSession() {
        root.snapshotLanguage = Settings.language
        root.snapshotTheme = UiController.mode
    }

    function loadValues() {
    }

    function saveValues() {
    }

    function cancelValues() {
        if (root.snapshotLanguage !== "" && root.snapshotLanguage !== Settings.language) {
            Settings.language = root.snapshotLanguage
            I18n.setLanguage(Settings.language)
        }
        if (root.snapshotTheme >= 0 && root.snapshotTheme !== UiController.mode)
            UiController.mode = root.snapshotTheme
    }

    function resetValues() {
        Settings.language = "system"
        I18n.setLanguage("system")
        UiController.mode = UiController.System
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.spacingLarge

        InterfaceSettings {
            Layout.fillWidth: true
            onEdited: root.edited()
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: Theme.divider
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingSmall

            LLOLabel {
                text: qsTr("Setup wizard")
                font.pixelSize: Theme.bodySize
                color: Theme.textPrimary
            }
            LLOLabel {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.footnoteSize
                color: Theme.helpColor
                text: qsTr("Run the initial setup wizard to pick between the managed local server and an external OpenAI-compatible endpoint.")
            }
            LLOButton {
                text: qsTr("Run Setup Wizard")
                onClicked: root.wizardRequested()
            }
        }

        Item { Layout.fillHeight: true }
    }
}
