pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate

ColumnLayout {
    id: root

    spacing: Theme.spacingSmall

    signal edited()

    LLOLabel {
        text: qsTr("Language")
        font.pixelSize: Theme.bodySize
        color: Theme.textPrimary
    }
    LLOComboBox {
        id: languageBox
        Layout.preferredWidth: Math.round(themeSwitch.implicitWidth)
        model: [qsTr("System"), "English", "Русский"]
        function syncFromSettings() {
            const langIdx = ["system", "en", "ru"].indexOf(Settings.language)
            currentIndex = langIdx >= 0 ? langIdx : 0
        }
        onModelChanged: syncFromSettings()
        Component.onCompleted: syncFromSettings()
        onActivated: (idx) => {
            Settings.language = ["system", "en", "ru"][idx]
            I18n.setLanguage(Settings.language)
            root.edited()
        }
        Connections {
            target: Settings
            function onLanguageChanged() { languageBox.syncFromSettings() }
        }
    }

    Item { implicitHeight: Theme.spacingSmall }

    LLOLabel {
        text: qsTr("Theme")
        font.pixelSize: Theme.bodySize
        color: Theme.textPrimary
    }
    SegmentedControl {
        id: themeSwitch
        options: [
            { label: qsTr("System"), icon: "monitor" },
            { label: qsTr("Light"), icon: "sun" },
            { label: qsTr("Dark"), icon: "moon" }
        ]
        currentIndex: {
            const themeIdx = [UiController.System, UiController.Light,
                              UiController.Dark].indexOf(Settings.themeMode)
            return themeIdx >= 0 ? themeIdx : 0
        }
        onActivated: (idx) => {
            UiController.mode = [UiController.System, UiController.Light,
                                 UiController.Dark][idx]
            root.edited()
        }
    }

    Item { Layout.fillHeight: true }
}
