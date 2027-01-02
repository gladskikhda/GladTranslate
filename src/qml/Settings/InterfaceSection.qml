pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import GladTranslate
import GladUI

Item {
    id: root

    signal edited()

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

        AppearanceSettings {
            Layout.fillWidth: true
            language: Settings.language
            themeMode: Settings.themeMode
            onLanguageActivated: (langId) => {
                Settings.language = langId
                I18n.setLanguage(langId)
                root.edited()
            }
            onThemeActivated: (mode) => {
                UiController.mode = mode
                root.edited()
            }
        }

        Item { Layout.fillHeight: true }
    }
}
