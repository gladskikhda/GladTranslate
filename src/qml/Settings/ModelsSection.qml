pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate
import "../Common"

Item {
    id: root

    signal edited()
    signal runtimeSectionRequested()

    property string selectedKey: ""
    property string selectedQuantId: ""
    property var quantOptions: []
    property bool loading: false
    property bool revealHfToken: false
    property string downloadingKey: ""
    property string downloadingQuantId: ""
    property string downloadBusyError: ""

    readonly property var translateModel: ModelInstaller.quantModel("translate")
    readonly property var currentQuant: {
        const target = root.selectedQuantId.toLowerCase()
        for (const q of root.quantOptions) {
            if ((q.id || "").toLowerCase() === target)
                return q
        }
        return null
    }
    readonly property bool installerActive: ModelInstaller.busy || ModelInstaller.taskQueueActive
    readonly property bool selectedQuantInstalled: !!(root.currentQuant && root.currentQuant.installed)
    readonly property bool selectedQuantActive: !!(root.currentQuant && root.currentQuant.active)
    readonly property bool selectedQuantDownloading: root.installerActive
        && (root.downloadingKey.length > 0
            ? (root.downloadingKey === root.selectedKey
               && root.downloadingQuantId.toLowerCase() === root.selectedQuantId.toLowerCase())
            : (Settings.modelId === root.selectedKey && !root.selectedQuantInstalled))

    onInstallerActiveChanged: {
        if (!root.installerActive) {
            root.downloadingKey = ""
            root.downloadingQuantId = ""
            root.downloadBusyError = ""
        }
    }

    function fmtBytes(bytes) {
        if (!bytes || bytes <= 0)
            return ""
        if (bytes >= 1073741824)
            return (bytes / 1073741824).toFixed(1) + " GiB"
        if (bytes >= 1048576)
            return (bytes / 1048576).toFixed(1) + " MiB"
        return (bytes / 1024).toFixed(1) + " KiB"
    }

    function loadValues() {
        root.loading = true
        root.downloadBusyError = ""
        if (!root.installerActive) {
            ModelInstaller.refreshInstalled()
            ModelInstaller.reloadPresets()
            ModelInstaller.rescanRegistry()
        }
        hfTokenField.load()
        syncFromInstaller()
        root.loading = false
    }

    function syncFromInstaller() {
        if (!root.translateModel)
            return
        let activeKey = ""
        let activeQuant = ""
        for (let i = 0; i < root.translateModel.count; ++i) {
            const idx = root.translateModel.index(i, 0)
            if (root.translateModel.data(idx, 256 + 14) === true) {
                activeKey = root.translateModel.data(idx, 256 + 1) || ""
                break
            }
        }
        if (activeKey.length === 0 && Settings.modelId.length > 0) {
            for (let i = 0; i < root.translateModel.count; ++i) {
                const key = root.translateModel.data(root.translateModel.index(i, 0), 256 + 1) || ""
                if (key === Settings.modelId) {
                    activeKey = key
                    break
                }
            }
        }
        if (activeKey.length === 0 && root.translateModel.count > 0)
            activeKey = root.translateModel.data(root.translateModel.index(0, 0), 256 + 1) || ""

        root.selectedKey = activeKey
        updateQuantsForKey(activeKey, activeQuant)
    }

    function updateQuantsForKey(key, preferredQuant) {
        if (!root.translateModel || key.length === 0) {
            root.quantOptions = []
            root.selectedQuantId = ""
            return
        }
        const row = root.translateModel.rowFor(key)
        const quants = row.quants || []
        root.quantOptions = quants

        let pick = preferredQuant || ""
        if (pick.length === 0) {
            for (const q of quants) {
                if (q.active) {
                    pick = q.id
                    break
                }
            }
        }
        if (pick.length === 0 && row.selected >= 0 && row.selected < quants.length)
            pick = quants[row.selected].id
        if (pick.length === 0 && quants.length > 0)
            pick = quants[0].id
        root.selectedQuantId = pick
    }

    function refreshSelectedQuants() {
        if (!root.translateModel)
            return
        if (root.selectedKey.length === 0) {
            syncFromInstaller()
            return
        }
        const row = root.translateModel.rowFor(root.selectedKey)
        if (!row || !row.key) {
            syncFromInstaller()
            return
        }
        updateQuantsForKey(root.selectedKey, root.selectedQuantId)
    }

    function saveValues() {
        hfTokenField.save()
        root.downloadBusyError = ""
        if (Settings.connectionMode === "external")
            return true
        if (root.selectedKey.length === 0 || root.selectedQuantId.length === 0)
            return true
        if (root.selectedQuantDownloading || root.selectedQuantActive)
            return true
        if (!root.selectedQuantInstalled && root.installerActive) {
            root.downloadBusyError = qsTr("Wait for the current download to finish or cancel it before selecting another model to download.")
            return false
        }

        const missing = ModelInstaller.applyTaskChoices([{
            task: "translate",
            key: root.selectedKey,
            quantId: root.selectedQuantId
        }])
        if (missing.length > 0) {
            missingDialog.items = missing
            missingDialog.open()
            return false
        }
        return true
    }

    function cancelValues() {
        root.downloadBusyError = ""
        hfTokenField.load()
        syncFromInstaller()
    }

    function resetValues() {
        root.loadValues()
    }

    Connections {
        target: Settings
        function onConnectionModeChanged() {
            if (!root.loading)
                root.syncFromInstaller()
        }
        function onTaskRuntimeModesChanged() {
            if (!root.loading)
                root.syncFromInstaller()
        }
    }

    Connections {
        target: ModelInstaller
        function onInstalledChanged() {
            root.refreshSelectedQuants()
        }
        function onPresetsChanged() {
            root.refreshSelectedQuants()
        }
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        contentHeight: contentColumn.implicitHeight
        ScrollBar.vertical.policy: ScrollBar.AsNeeded
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

        ColumnLayout {
            id: contentColumn
            width: parent.width
            spacing: Theme.spacing

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: pickerCard.implicitHeight + Theme.spacing * 2
                color: Theme.surfaceAlt
                border.color: Theme.border
                border.width: 1
                radius: Theme.controlRadius + 2

                ColumnLayout {
                    id: pickerCard
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: Theme.spacing
                    spacing: Theme.spacingSmall

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.spacing

                        LLOLabel {
                            Layout.fillWidth: true
                            font.pixelSize: Theme.bodySize
                            font.bold: true
                            color: Theme.textPrimary
                            text: qsTr("Translation model")
                        }
                        LLOButton {
                            text: qsTr("Configure runtime")
                            flat: true
                            onClicked: root.runtimeSectionRequested()
                        }
                    }

                    LLOLabel {
                        Layout.fillWidth: true
                        visible: Settings.connectionMode === "external"
                        wrapMode: Text.WordWrap
                        font.pixelSize: Theme.footnoteSize
                        color: Theme.helpColor
                        text: qsTr("External server mode is active. Local model downloads apply when you switch back to Managed local mode.")
                    }

                    ListView {
                        id: modelsList
                        Layout.fillWidth: true
                        implicitHeight: Math.min(contentHeight, 260)
                        clip: true
                        spacing: Theme.spacingSmall
                        model: root.translateModel
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        delegate: Rectangle {
                            id: modelRow

                            required property string key
                            required property string title
                            required property string subtitle
                            required property string license
                            required property var quants
                            required property bool active

                            readonly property bool isSelected: root.selectedKey === modelRow.key

                            width: modelsList.width
                            implicitHeight: rowCol.implicitHeight + Theme.spacing * 2
                            radius: Theme.controlRadius
                            color: modelRow.isSelected ? Theme.surfaceSunken : Theme.surface
                            border.color: modelRow.isSelected ? Theme.accent : Theme.border
                            border.width: 1

                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    if (root.selectedKey !== modelRow.key) {
                                        root.selectedKey = modelRow.key
                                        root.downloadBusyError = ""
                                        root.updateQuantsForKey(modelRow.key, "")
                                        if (!root.loading)
                                            root.edited()
                                    }
                                }
                            }

                            ColumnLayout {
                                id: rowCol
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: Theme.spacing
                                spacing: Theme.spacingTiny

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: Theme.spacing

                                    LLOLabel {
                                        text: modelRow.title
                                        font.pixelSize: Theme.bodySize
                                        font.bold: true
                                        color: Theme.textPrimary
                                    }
                                    LLOLabel {
                                        visible: modelRow.active
                                        text: qsTr("active")
                                        font.pixelSize: Theme.captionSize
                                        color: Theme.success
                                    }
                                    Item { Layout.fillWidth: true }
                                    LLOLabel {
                                        visible: modelRow.license.length > 0
                                        text: modelRow.license
                                        font.pixelSize: Theme.captionSize
                                        color: Theme.textMuted
                                    }
                                    ToolButton {
                                        implicitWidth: leftPadding + rightPadding + contentItem.implicitWidth
                                        implicitHeight: Math.max(28, topPadding + bottomPadding + contentItem.implicitHeight)
                                        onClicked: requestParamsPopup.openForProfile(modelRow.key, modelRow.title)
                                        ToolTip.visible: hovered
                                        ToolTip.text: qsTr("Request parameters")

                                        contentItem: Item {
                                            implicitWidth: gearIcon.size
                                            implicitHeight: gearIcon.size

                                            Icon {
                                                id: gearIcon
                                                anchors.centerIn: parent
                                                name: "settings"
                                                size: Theme.iconSizeMedium
                                                color: Theme.textSecondary
                                            }
                                        }
                                    }
                                }

                                LLOLabel {
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                    wrapMode: Text.NoWrap
                                    font.pixelSize: Theme.footnoteSize
                                    color: Theme.textMuted
                                    text: modelRow.subtitle
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    visible: modelRow.isSelected && root.quantOptions.length > 0
                                    spacing: Theme.spacingSmall

                                    LLOLabel {
                                        text: qsTr("Quantization")
                                        font.pixelSize: Theme.bodySmallSize
                                        color: Theme.textSecondary
                                    }

                                    LLOComboBox {
                                        id: quantCombo
                                        Layout.minimumWidth: 160
                                        model: {
                                            const labels = []
                                            for (const q of root.quantOptions) {
                                                let label = q.id
                                                if (q.size > 0)
                                                    label += " · " + root.fmtBytes(q.size)
                                                if (q.installed)
                                                    label += " (" + qsTr("installed") + ")"
                                                labels.push(label)
                                            }
                                            return labels
                                        }
                                        function syncIndex() {
                                            for (let i = 0; i < root.quantOptions.length; ++i) {
                                                if (root.quantOptions[i].id === root.selectedQuantId) {
                                                    currentIndex = i
                                                    return
                                                }
                                            }
                                            currentIndex = root.quantOptions.length > 0 ? 0 : -1
                                        }
                                        Component.onCompleted: syncIndex()
                                        onModelChanged: syncIndex()
                                        Connections {
                                            target: root
                                            function onSelectedQuantIdChanged() { quantCombo.syncIndex() }
                                            function onQuantOptionsChanged() { quantCombo.syncIndex() }
                                        }
                                        onActivated: (idx) => {
                                            const q = root.quantOptions[idx]
                                            if (q) {
                                                root.selectedQuantId = q.id
                                                root.downloadBusyError = ""
                                                if (!root.loading)
                                                    root.edited()
                                            }
                                        }
                                    }

                                    Item { Layout.fillWidth: true }

                                    LLOButton {
                                        text: root.selectedQuantDownloading
                                              ? qsTr("Downloading…")
                                              : (root.selectedQuantActive
                                                 ? qsTr("Active")
                                                 : (root.selectedQuantInstalled ? qsTr("Use selected") : qsTr("Download")))
                                        emphasis: !root.selectedQuantActive && !root.selectedQuantDownloading
                                        enabled: !root.installerActive && !root.selectedQuantActive && root.selectedQuantId.length > 0
                                        onClicked: {
                                            root.downloadBusyError = ""
                                            const missing = ModelInstaller.applyTaskChoices([{
                                                task: "translate",
                                                key: root.selectedKey,
                                                quantId: root.selectedQuantId
                                            }])
                                            if (missing.length > 0) {
                                                root.downloadingKey = root.selectedKey
                                                root.downloadingQuantId = root.selectedQuantId
                                                ModelInstaller.queueTaskInstalls(missing)
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    LLOLabel {
                        Layout.fillWidth: true
                        visible: !root.translateModel || root.translateModel.count === 0
                        wrapMode: Text.WordWrap
                        font.pixelSize: Theme.footnoteSize
                        color: Theme.textMuted
                        text: qsTr("No translation model profiles found.")
                    }

                    LLOLabel {
                        Layout.fillWidth: true
                        visible: root.downloadBusyError.length > 0
                        wrapMode: Text.WordWrap
                        font.pixelSize: Theme.footnoteSize
                        color: Theme.error
                        text: root.downloadBusyError
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                visible: root.installerActive || ModelInstaller.state === ModelInstaller.Error
                spacing: Theme.spacingSmall

                InstallerStatusLabel {
                    Layout.fillWidth: true
                    isError: ModelInstaller.state === ModelInstaller.Error
                    busy: root.installerActive
                    statusText: ModelInstaller.statusMessage
                }
                InstallerProgressRow {
                    Layout.fillWidth: true
                    visible: root.installerActive
                    busy: root.installerActive
                    progress: ModelInstaller.progress
                    cancelVisible: ModelInstaller.taskQueueActive
                    onCancelClicked: ModelInstaller.cancelTaskInstalls()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: filesCard.implicitHeight + Theme.spacing * 2
                color: Theme.surfaceAlt
                border.color: Theme.border
                border.width: 1
                radius: Theme.controlRadius + 2

                ColumnLayout {
                    id: filesCard
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: Theme.spacing
                    spacing: Theme.spacingSmall

                    LLOLabel {
                        Layout.fillWidth: true
                        font.pixelSize: Theme.bodySize
                        font.bold: true
                        color: Theme.textPrimary
                        text: qsTr("Downloaded models")
                    }

                    LLOLabel {
                        id: filesErrorLabel
                        Layout.fillWidth: true
                        visible: text.length > 0
                        wrapMode: Text.WordWrap
                        font.pixelSize: Theme.footnoteSize
                        color: Theme.error
                    }

                    ListView {
                        id: filesList
                        Layout.fillWidth: true
                        implicitHeight: Math.min(contentHeight, 260)
                        clip: true
                        spacing: Theme.spacingTiny
                        visible: ModelInstaller.installedCount > 0
                        model: ModelInstaller.installedFiles
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        delegate: RowLayout {
                            id: fileRow

                            required property string entryId
                            required property string title
                            required property string quant
                            required property string sizeLabel
                            required property int usageCount
                            required property string usageText
                            required property bool removable
                            required property string note

                            width: filesList.width
                            implicitHeight: Theme.controlHeight
                            spacing: Theme.spacingSmall

                            LLOLabel {
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                                wrapMode: Text.NoWrap
                                font.pixelSize: Theme.bodySmallSize
                                text: fileRow.title
                                color: Theme.textPrimary
                            }
                            LLOLabel {
                                Layout.preferredWidth: 72
                                font.pixelSize: Theme.bodySmallSize
                                text: fileRow.quant
                                color: Theme.textSecondary
                            }
                            LLOLabel {
                                Layout.preferredWidth: 76
                                horizontalAlignment: Text.AlignRight
                                font.pixelSize: Theme.bodySmallSize
                                text: fileRow.sizeLabel
                                color: Theme.textSecondary
                            }
                            LLOLabel {
                                Layout.preferredWidth: 185
                                elide: Text.ElideRight
                                wrapMode: Text.NoWrap
                                font.pixelSize: Theme.bodySmallSize
                                text: fileRow.usageCount > 0 ? qsTr("In use") : fileRow.usageText
                                color: fileRow.usageCount > 0 ? Theme.textPrimary : Theme.textMuted
                            }
                            ToolButton {
                                implicitWidth: leftPadding + rightPadding + contentItem.implicitWidth
                                implicitHeight: Math.max(Theme.controlHeight, topPadding + bottomPadding + contentItem.implicitHeight)
                                onClicked: filesErrorLabel.text = ModelInstaller.openInstalledEntryFolder(fileRow.entryId)
                                ToolTip.visible: hovered
                                ToolTip.text: qsTr("Open folder")

                                contentItem: Item {
                                    implicitWidth: folderIcon.size
                                    implicitHeight: folderIcon.size
                                    Icon {
                                        id: folderIcon
                                        anchors.centerIn: parent
                                        name: "folder"
                                        size: Theme.iconSizeMedium
                                        color: Theme.textSecondary
                                    }
                                }
                            }
                            ToolButton {
                                implicitWidth: leftPadding + rightPadding + contentItem.implicitWidth
                                implicitHeight: Math.max(Theme.controlHeight, topPadding + bottomPadding + contentItem.implicitHeight)
                                onClicked: {
                                    if (!fileRow.removable) {
                                        filesErrorLabel.text = fileRow.note
                                        return
                                    }
                                    deleteFileDialog.entryId = fileRow.entryId
                                    deleteFileDialog.subject = fileRow.title + " · " + fileRow.quant
                                    deleteFileDialog.usageCount = fileRow.usageCount
                                    deleteFileDialog.open()
                                }
                                ToolTip.visible: hovered
                                ToolTip.text: fileRow.removable ? qsTr("Delete") : fileRow.note

                                contentItem: Item {
                                    implicitWidth: trashIcon.size
                                    implicitHeight: trashIcon.size
                                    Icon {
                                        id: trashIcon
                                        anchors.centerIn: parent
                                        name: "trash-2"
                                        size: Theme.iconSizeMedium
                                        color: parent.enabled ? Theme.textSecondary : Theme.textMuted
                                    }
                                }
                            }
                        }
                    }

                    LLOLabel {
                        Layout.fillWidth: true
                        visible: ModelInstaller.installedCount === 0
                        wrapMode: Text.WordWrap
                        font.pixelSize: Theme.footnoteSize
                        color: Theme.helpColor
                        text: qsTr("Downloaded models will appear here once downloaded.")
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: hfCard.implicitHeight + Theme.spacing * 2
                color: Theme.surfaceAlt
                border.color: Theme.border
                border.width: 1
                radius: Theme.controlRadius + 2

                ColumnLayout {
                    id: hfCard
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: Theme.spacing
                    spacing: Theme.spacingSmall

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.spacing

                        LLOLabel {
                            Layout.fillWidth: true
                            font.pixelSize: Theme.bodySize
                            font.bold: true
                            color: Theme.textPrimary
                            text: qsTr("Hugging Face token (optional)")
                        }
                        LLOCheckBox {
                            text: qsTr("Show")
                            font.pixelSize: Theme.footnoteSize
                            checked: root.revealHfToken
                            onToggled: root.revealHfToken = checked
                        }
                    }

                    SecretKeyField {
                        id: hfTokenField
                        Layout.fillWidth: true
                        keySet: Settings.hfTokenSet
                        revealed: root.revealHfToken
                        emptyHint: qsTr("optional token for gated repositories")
                        commit: function(text) { Settings.setHfToken(text) }
                        onTyped: if (!root.loading) root.edited()
                    }
                }
            }
        }
    }

    Dialog {
        id: missingDialog

        property var items: []

        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        width: 420
        standardButtons: Dialog.NoButton
        title: qsTr("Download model")

        background: Rectangle {
            color: Theme.surface
            radius: Theme.dialogRadius
            border.color: Theme.border
            border.width: 1
        }

        ColumnLayout {
            spacing: Theme.spacingSmall

            Repeater {
                model: missingDialog.items

                delegate: LLOLabel {
                    required property var modelData
                    Layout.fillWidth: true
                    text: modelData.model + " · " + modelData.quantId
                          + (modelData.size > 0 ? " (" + root.fmtBytes(modelData.size) + ")" : "")
                }
            }
        }

        footer: DialogButtons {
            cancelText: qsTr("Cancel")
            acceptText: qsTr("Download")
            acceptEnabled: !root.installerActive
            onAccepted: {
                root.downloadingKey = missingDialog.items.length > 0 ? missingDialog.items[0].key : ""
                root.downloadingQuantId = missingDialog.items.length > 0 ? missingDialog.items[0].quantId : ""
                ModelInstaller.queueTaskInstalls(missingDialog.items)
                missingDialog.close()
            }
            onRejected: missingDialog.close()
        }
    }

    Dialog {
        id: deleteFileDialog

        property string entryId: ""
        property string subject: ""
        property int usageCount: 0

        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        width: 420
        title: qsTr("Delete model file")

        onOpened: deleteFileButton.forceActiveFocus()

        contentItem: LLOLabel {
            width: deleteFileDialog.availableWidth
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.captionSize
            color: Theme.textSecondary
            text: deleteFileDialog.usageCount > 0
                  ? qsTr("%1 is currently selected for translation. Delete it from disk anyway?").arg(deleteFileDialog.subject)
                  : qsTr("Delete %1 from disk?").arg(deleteFileDialog.subject)
        }

        footer: Item {
            implicitHeight: buttons.implicitHeight + Theme.spacingLarge

            RowLayout {
                id: buttons
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.leftMargin: Theme.spacingLarge
                anchors.rightMargin: Theme.spacingLarge
                anchors.bottomMargin: Theme.spacing
                spacing: Theme.spacing

                Item { Layout.fillWidth: true }
                LLOButton {
                    text: qsTr("Cancel")
                    onClicked: deleteFileDialog.close()
                }
                LLOButton {
                    id: deleteFileButton
                    text: qsTr("Delete")
                    emphasis: true
                    Keys.onEscapePressed: deleteFileDialog.close()
                    onClicked: {
                        const err = ModelInstaller.removeInstalledEntry(deleteFileDialog.entryId)
                        deleteFileDialog.close()
                        filesErrorLabel.text = err
                    }
                }
            }
        }
    }

    RequestParamsPopup {
        id: requestParamsPopup
        onEdited: if (!root.loading) root.edited()
    }
}
