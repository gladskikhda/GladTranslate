pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate
import GladUI

ApplicationWindow {
    id: window

    title: qsTr("Settings")
    width: 980
    height: 680
    minimumWidth: 820
    minimumHeight: 540
    modality: Qt.NonModal

    property bool dirty: false
    property bool forceClose: false
    property bool sessionStarted: false
    property bool pendingWizard: false

    signal wizardRequested()

    readonly property var sections: [
        { id: "interface", title: qsTr("Interface"), icon: "monitor" },
        { id: "glossaries", title: qsTr("Glossaries"), icon: "file-text" },
        { id: "runtime", title: qsTr("Runtime"), icon: "server" },
        { id: "models", title: qsTr("Models"), icon: "box" }
    ]

    function bringToFront() {
        if (visibility === Window.Minimized)
            showNormal()
        show()
        raise()
        requestActivate()
    }

    function showSection(sectionId) {
        for (let i = 0; i < window.sections.length; ++i) {
            if (window.sections[i].id === sectionId) {
                nav.currentIndex = i
                return
            }
        }
    }

    function armSession() {
        runtimeSection.beginSession()
        interfaceSection.beginSession()
    }

    function loadAll() {
        runtimeSection.loadValues()
        modelsSection.loadValues()
        glossariesSection.loadValues()
        RequestProfiles.reloadDraft()
        interfaceSection.loadValues()
        window.dirty = false
    }

    function saveAll() {
        glossariesSection.flushActiveEdit()
        if (!runtimeSection.confirmSave())
            return false
        if (!modelsSection.confirmSave())
            return false
        runtimeSection.saveValues()
        modelsSection.saveValues()
        RequestProfiles.saveDraft()
        interfaceSection.saveValues()
        Settings.forceSave()
        window.dirty = false
        return true
    }

    function cancelAll() {
        runtimeSection.cancelValues()
        modelsSection.cancelValues()
        glossariesSection.cancelValues()
        RequestProfiles.reloadDraft()
        interfaceSection.cancelValues()
        window.dirty = false
    }

    function resetAll() {
        Settings.resetToDefaults()
        LaunchProfiles.resetToDefaults()
        RequestProfiles.resetToDefaults()
        runtimeSection.resetValues()
        modelsSection.resetValues()
        interfaceSection.resetValues()
        window.armSession()
        window.loadAll()
    }

    function requestWizard() {
        window.pendingWizard = true
        window.close()
    }

    background: SettingsSurface {}

    onVisibleChanged: {
        if (!visible)
            return
        window.forceClose = false
        if (window.sessionStarted)
            return
        window.armSession()
        window.loadAll()
        window.sessionStarted = true
    }

    onClosing: (close) => {
        if (window.dirty && !window.forceClose) {
            close.accepted = false
            closeConfirmDialog.open()
            return
        }
        glossariesSection.flushActiveEdit()
        window.sessionStarted = false
        if (window.pendingWizard) {
            window.pendingWizard = false
            Qt.callLater(function() { window.wizardRequested() })
        }
    }

    footer: SettingsFooter {
        GladButton {
            subtle: true
            text: qsTr("Setup wizard")
            onClicked: window.requestWizard()
        }
        GladButton {
            subtle: true
            text: qsTr("Reset all settings")
            onClicked: resetDialog.open()
        }
        Item { Layout.fillWidth: true }
        GladButton {
            text: qsTr("Cancel")
            onClicked: {
                window.cancelAll()
                window.close()
            }
        }
        GladButton {
            emphasis: true
            text: qsTr("Save")
            onClicked: {
                if (window.saveAll())
                    window.close()
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingLarge
        spacing: Theme.spacingLarge

        SettingsSectionNav {
            id: nav

            Layout.preferredWidth: 210
            Layout.fillHeight: true
            sections: window.sections
            onSectionPicked: (sectionId) => window.showSection(sectionId)
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.surfaceAlt
            border.color: Theme.border
            border.width: 1
            radius: Theme.controlRadius + 2

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacingLarge
                spacing: Theme.spacing

                GladLabel {
                    Layout.fillWidth: true
                    text: nav.currentSectionTitle
                    font.pixelSize: Theme.subheadingSize
                    font.bold: true
                    color: Theme.textPrimary
                }

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    InterfaceSection {
                        id: interfaceSection
                        anchors.fill: parent
                        visible: nav.currentSectionId === "interface"
                        onEdited: window.dirty = true
                    }
                    GlossariesSection {
                        id: glossariesSection
                        anchors.fill: parent
                        visible: nav.currentSectionId === "glossaries"
                        windowVisible: window.visible
                    }
                    RuntimeSection {
                        id: runtimeSection
                        anchors.fill: parent
                        visible: nav.currentSectionId === "runtime"
                        windowVisible: window.visible
                        onEdited: window.dirty = true
                        onSaveConfirmed: {
                            if (window.saveAll())
                                window.close()
                        }
                    }
                    ModelsSection {
                        id: modelsSection
                        anchors.fill: parent
                        visible: nav.currentSectionId === "models"
                        windowVisible: window.visible
                        onEdited: window.dirty = true
                        onRuntimeSectionRequested: window.showSection("runtime")
                        onSaveConfirmed: {
                            if (window.saveAll())
                                window.close()
                        }
                    }
                }
            }
        }
    }

    Dialog {
        id: resetDialog

        parent: Overlay.overlay
        modal: true
        anchors.centerIn: parent
        width: 420
        title: qsTr("Reset all settings?")
        standardButtons: Dialog.NoButton

        background: Rectangle {
            color: Theme.surface
            radius: Theme.dialogRadius
            border.color: Theme.border
            border.width: 1
        }

        contentItem: GladLabel {
            width: resetDialog.availableWidth
            wrapMode: Text.WordWrap
            color: Theme.textPrimary
            text: qsTr("Every setting goes back to its default. The installed runtime, downloaded models, glossaries, and keys in the system store stay.")
        }

        footer: DialogButtons {
            cancelText: qsTr("Cancel")
            acceptText: qsTr("Reset")
            onAccepted: resetDialog.accept()
            onRejected: resetDialog.reject()
        }

        onAccepted: window.resetAll()
    }

    Dialog {
        id: closeConfirmDialog

        property bool acceptedClose: false

        parent: Overlay.overlay
        modal: true
        anchors.centerIn: parent
        width: 420
        title: qsTr("Discard changes?")
        standardButtons: Dialog.NoButton
        closePolicy: Popup.CloseOnEscape

        background: Rectangle {
            color: Theme.surface
            radius: Theme.dialogRadius
            border.color: Theme.border
            border.width: 1
        }

        contentItem: GladLabel {
            width: closeConfirmDialog.availableWidth
            wrapMode: Text.WordWrap
            color: Theme.textPrimary
            text: window.pendingWizard
                  ? qsTr("There are unsaved changes. They will be lost, and the setup wizard will start.")
                  : qsTr("There are unsaved changes. Close without saving?")
        }

        footer: DialogButtons {
            cancelText: qsTr("Go back")
            acceptText: qsTr("Close")
            onAccepted: closeConfirmDialog.accept()
            onRejected: closeConfirmDialog.reject()
        }

        onOpened: closeConfirmDialog.acceptedClose = false

        onAccepted: {
            closeConfirmDialog.acceptedClose = true
            window.cancelAll()
            window.dirty = false
            window.forceClose = true
            window.close()
        }

        onRejected: {
            window.pendingWizard = false
        }

        onClosed: {
            if (!closeConfirmDialog.acceptedClose)
                window.pendingWizard = false
        }
    }
}
