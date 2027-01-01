pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

import GladTranslate
import GladUI

Item {
    id: root

    property bool windowVisible: true
    property string currentGlossaryId: ""
    property string currentGlossaryName: ""
    property bool syncing: false
    property int pendingFocusRow: -1

    readonly property bool hasGlossary: root.currentGlossaryId.length > 0

    ListModel {
        id: entriesModel
    }

    function flushActiveEdit() {
        root.forceActiveFocus()
    }

    function loadValues() {
        syncGlossarySelection(root.currentGlossaryId.length > 0 ? root.currentGlossaryId : Settings.glossaryId)
    }

    function cancelValues() {
        loadEntriesForCurrent()
    }

    function syncGlossarySelection(preferredId) {
        root.syncing = true
        const list = Glossaries.listModel
        let targetRow = -1
        if (preferredId && preferredId.length > 0)
            targetRow = list.rowOfId(preferredId)
        if (targetRow < 0 && list.count > 0)
            targetRow = 0

        if (targetRow >= 0) {
            glossaryCombo.currentIndex = targetRow
            const modelIdx = list.index(targetRow, 0)
            root.currentGlossaryId = list.data(modelIdx, Qt.UserRole + 1) || ""
            root.currentGlossaryName = list.data(modelIdx, Qt.UserRole + 2) || ""
        } else {
            glossaryCombo.currentIndex = -1
            root.currentGlossaryId = ""
            root.currentGlossaryName = ""
        }
        loadEntriesForCurrent()
        root.syncing = false
    }

    function loadEntriesForCurrent() {
        entriesModel.clear()
        if (!root.hasGlossary)
            return
        const raw = Glossaries.entriesVariant(root.currentGlossaryId)
        for (let i = 0; i < raw.length; ++i) {
            entriesModel.append({
                source: raw[i].source || "",
                target: raw[i].target || "",
                note: raw[i].note || ""
            })
        }
    }

    function saveEntries() {
        if (!root.hasGlossary)
            return
        const list = []
        for (let i = 0; i < entriesModel.count; ++i) {
            const row = entriesModel.get(i)
            list.push({
                source: row.source || "",
                target: row.target || "",
                note: row.note || ""
            })
        }
        root.syncing = true
        Glossaries.updateEntriesVariant(root.currentGlossaryId, list)
        const restoredRow = Glossaries.listModel.rowOfId(root.currentGlossaryId)
        if (restoredRow >= 0 && glossaryCombo.currentIndex !== restoredRow)
            glossaryCombo.currentIndex = restoredRow
        root.syncing = false
    }

    function updateEntryField(index, field, value) {
        if (index < 0 || index >= entriesModel.count)
            return
        const current = entriesModel.get(index)
        if (current[field] === value)
            return
        entriesModel.setProperty(index, field, value)
        saveEntries()
    }

    function addEmptyRow() {
        if (!root.hasGlossary)
            return
        root.flushActiveEdit()
        entriesModel.append({ source: "", target: "", note: "" })
        root.pendingFocusRow = entriesModel.count - 1
        entriesList.positionViewAtEnd()
    }

    function removeRow(index) {
        if (index < 0 || index >= entriesModel.count)
            return
        root.flushActiveEdit()
        entriesModel.remove(index)
        saveEntries()
    }

    Connections {
        target: Glossaries
        enabled: root.windowVisible && root.visible
        function onGlossariesChanged() {
            if (!root.syncing)
                root.syncGlossarySelection(root.currentGlossaryId)
        }
    }

    onVisibleChanged: {
        if (root.windowVisible && root.visible)
            root.syncGlossarySelection(root.currentGlossaryId)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.spacing

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingSmall

            GladComboBox {
                id: glossaryCombo
                Layout.fillWidth: true
                Layout.minimumWidth: 140
                model: Glossaries.listModel
                textRole: "name"
                valueRole: "glossaryId"
                enabled: Glossaries.listModel.count > 0
                onActivated: (idx) => {
                    if (idx >= 0) {
                        root.flushActiveEdit()
                        const modelIdx = Glossaries.listModel.index(idx, 0)
                        root.currentGlossaryId = Glossaries.listModel.data(modelIdx, Qt.UserRole + 1) || ""
                        root.currentGlossaryName = Glossaries.listModel.data(modelIdx, Qt.UserRole + 2) || ""
                        root.loadEntriesForCurrent()
                    }
                }
            }

            GladButton {
                Layout.minimumWidth: implicitWidth
                text: qsTr("+ New")
                onClicked: {
                    newGlossaryField.text = ""
                    newGlossaryDialog.open()
                }
            }
            GladButton {
                Layout.minimumWidth: implicitWidth
                text: qsTr("Rename")
                enabled: root.hasGlossary
                onClicked: {
                    renameGlossaryField.text = root.currentGlossaryName
                    renameGlossaryDialog.open()
                }
            }
            IconToolButton {
                iconName: "folder"
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Import glossary (.tsv, .csv, .json)")
                onClicked: importDialog.open()
            }
            IconToolButton {
                iconName: "upload"
                enabled: root.hasGlossary
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Export glossary (.tsv, .csv, .json)")
                onClicked: {
                    root.flushActiveEdit()
                    exportDialog.open()
                }
            }
            IconToolButton {
                iconName: "trash-2"
                enabled: root.hasGlossary
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Delete glossary")
                onClicked: deleteGlossaryDialog.open()
            }
        }

        GladLabel {
            Layout.fillWidth: true
            visible: Glossaries.lastError.length > 0
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.footnoteSize
            color: Theme.error
            text: Glossaries.lastError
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
                anchors.margins: Theme.spacing
                spacing: Theme.spacingSmall

                RowLayout {
                    Layout.fillWidth: true
                    visible: root.hasGlossary
                    spacing: Theme.spacingSmall

                    GladLabel {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        font.pixelSize: Theme.footnoteSize
                        color: Theme.textMuted
                        text: qsTr("Source term")
                    }
                    GladLabel {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        font.pixelSize: Theme.footnoteSize
                        color: Theme.textMuted
                        text: qsTr("Target term")
                    }
                    GladLabel {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        font.pixelSize: Theme.footnoteSize
                        color: Theme.textMuted
                        text: qsTr("Note")
                    }
                    Item {
                        Layout.preferredWidth: Theme.controlHeight
                    }
                }

                ListView {
                    id: entriesList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: root.hasGlossary
                    clip: true
                    spacing: Theme.spacingSmall
                    model: entriesModel
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                    delegate: RowLayout {
                        id: entryRow

                        required property int index
                        required property string source
                        required property string target
                        required property string note

                        width: entriesList.width
                        spacing: Theme.spacingSmall

                        TextField {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            implicitHeight: Theme.controlHeight
                            font.pixelSize: Theme.bodySmallSize
                            selectByMouse: true
                            placeholderText: qsTr("Source")
                            text: entryRow.source
                            Component.onCompleted: {
                                if (root.pendingFocusRow === entryRow.index) {
                                    root.pendingFocusRow = -1
                                    forceActiveFocus()
                                }
                            }
                            onEditingFinished: root.updateEntryField(entryRow.index, "source", text)
                        }

                        TextField {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            implicitHeight: Theme.controlHeight
                            font.pixelSize: Theme.bodySmallSize
                            selectByMouse: true
                            placeholderText: qsTr("Target")
                            text: entryRow.target
                            onEditingFinished: root.updateEntryField(entryRow.index, "target", text)
                        }

                        TextField {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            implicitHeight: Theme.controlHeight
                            font.pixelSize: Theme.bodySmallSize
                            selectByMouse: true
                            placeholderText: qsTr("Optional note")
                            text: entryRow.note
                            onEditingFinished: root.updateEntryField(entryRow.index, "note", text)
                        }

                        IconToolButton {
                            iconName: "trash-2"
                            text: ""
                            onClicked: root.removeRow(entryRow.index)
                            ToolTip.visible: hovered
                            ToolTip.text: qsTr("Remove row")
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    visible: root.hasGlossary
                    spacing: Theme.spacing

                    GladButton {
                        text: qsTr("+ Add row")
                        onClicked: root.addEmptyRow()
                    }

                    Item { Layout.fillWidth: true }

                    GladLabel {
                        font.pixelSize: Theme.footnoteSize
                        color: Theme.textMuted
                        text: qsTr("%1 entries").arg(entriesModel.count)
                    }
                }

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: !root.hasGlossary

                    GladLabel {
                        anchors.centerIn: parent
                        wrapMode: Text.WordWrap
                        horizontalAlignment: Text.AlignHCenter
                        font.pixelSize: Theme.bodySmallSize
                        color: Theme.textMuted
                        text: qsTr("No glossaries yet. Click \"+ New\" or \"Import\" to add one.")
                    }
                }
            }
        }

        GladLabel {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.footnoteSize
            color: Theme.helpColor
            text: qsTr("Changes to glossaries are saved immediately. Select an active glossary from the main window header.")
        }
    }

    Dialog {
        id: newGlossaryDialog
        parent: Overlay.overlay
        modal: true
        anchors.centerIn: parent
        width: 380
        title: qsTr("New glossary")
        standardButtons: Dialog.NoButton

        background: Rectangle {
            color: Theme.surface
            radius: Theme.dialogRadius
            border.color: Theme.border
            border.width: 1
        }

        onOpened: newGlossaryField.forceActiveFocus()

        contentItem: TextField {
            id: newGlossaryField
            implicitHeight: Theme.controlHeight
            font.pixelSize: Theme.bodySize
            placeholderText: qsTr("Glossary name")
            selectByMouse: true
            onAccepted: if (text.trim().length > 0) newGlossaryDialog.accept()
        }

        footer: DialogButtons {
            cancelText: qsTr("Cancel")
            acceptText: qsTr("Create")
            acceptEnabled: newGlossaryField.text.trim().length > 0
            onAccepted: newGlossaryDialog.accept()
            onRejected: newGlossaryDialog.reject()
        }

        onAccepted: {
            const id = Glossaries.createGlossary(newGlossaryField.text.trim())
            if (id.length > 0) {
                root.currentGlossaryId = id
                root.syncGlossarySelection(id)
            }
        }
    }

    Dialog {
        id: renameGlossaryDialog
        parent: Overlay.overlay
        modal: true
        anchors.centerIn: parent
        width: 380
        title: qsTr("Rename glossary")
        standardButtons: Dialog.NoButton

        background: Rectangle {
            color: Theme.surface
            radius: Theme.dialogRadius
            border.color: Theme.border
            border.width: 1
        }

        onOpened: renameGlossaryField.forceActiveFocus()

        contentItem: TextField {
            id: renameGlossaryField
            implicitHeight: Theme.controlHeight
            font.pixelSize: Theme.bodySize
            placeholderText: qsTr("Glossary name")
            selectByMouse: true
            onAccepted: if (text.trim().length > 0) renameGlossaryDialog.accept()
        }

        footer: DialogButtons {
            cancelText: qsTr("Cancel")
            acceptText: qsTr("Rename")
            acceptEnabled: renameGlossaryField.text.trim().length > 0
            onAccepted: renameGlossaryDialog.accept()
            onRejected: renameGlossaryDialog.reject()
        }

        onAccepted: {
            if (root.hasGlossary)
                Glossaries.renameGlossary(root.currentGlossaryId, renameGlossaryField.text.trim())
        }
    }

    Dialog {
        id: deleteGlossaryDialog
        parent: Overlay.overlay
        modal: true
        anchors.centerIn: parent
        width: 400
        title: qsTr("Delete glossary?")
        standardButtons: Dialog.NoButton

        background: Rectangle {
            color: Theme.surface
            radius: Theme.dialogRadius
            border.color: Theme.border
            border.width: 1
        }

        contentItem: GladLabel {
            width: deleteGlossaryDialog.availableWidth
            wrapMode: Text.WordWrap
            color: Theme.textPrimary
            text: qsTr("Delete \"%1\" and all its entries? This cannot be undone.").arg(root.currentGlossaryName)
        }

        footer: DialogButtons {
            cancelText: qsTr("Cancel")
            acceptText: qsTr("Delete")
            onAccepted: deleteGlossaryDialog.accept()
            onRejected: deleteGlossaryDialog.reject()
        }

        onAccepted: {
            if (!root.hasGlossary)
                return
            const deletedId = root.currentGlossaryId
            if (Glossaries.deleteGlossary(deletedId)) {
                if (Settings.glossaryId === deletedId)
                    Settings.glossaryId = ""
                root.currentGlossaryId = ""
                root.syncGlossarySelection("")
            }
        }
    }

    FileDialog {
        id: importDialog
        title: qsTr("Import glossary")
        fileMode: FileDialog.OpenFile
        nameFilters: [
            qsTr("Glossary files (*.tsv *.csv *.json)"),
            qsTr("TSV and CSV files (*.tsv *.csv)"),
            qsTr("JSON files (*.json)"),
            qsTr("All files (*)")
        ]
        onAccepted: {
            const id = Glossaries.importGlossaryFile(selectedFile)
            if (id.length > 0) {
                root.currentGlossaryId = id
                root.syncGlossarySelection(id)
            }
        }
    }

    FileDialog {
        id: exportDialog
        title: qsTr("Export glossary")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "tsv"
        nameFilters: [
            qsTr("TSV files (*.tsv)"),
            qsTr("CSV files (*.csv)"),
            qsTr("JSON files (*.json)"),
            qsTr("All files (*)")
        ]
        onAccepted: {
            if (root.hasGlossary)
                Glossaries.exportFile(root.currentGlossaryId, selectedFile)
        }
    }
}
