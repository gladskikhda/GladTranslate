pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate
import GladUI
import "../Common"

Item {
    id: root

    property bool windowVisible: true

    signal edited()
    signal runtimeSectionRequested()
    signal saveConfirmed()

    property string selectedKey: ""
    property string selectedQuantId: ""
    property var quantOptions: []
    property bool loading: false
    property bool missingConfirmed: false
    property bool revealHfToken: false
    property string downloadingKey: ""
    property string downloadingQuantId: ""
    property string downloadBusyError: ""
    property string modelFilesError: ""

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
        root.missingConfirmed = false
        root.downloadBusyError = ""
        root.modelFilesError = ""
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

    function confirmSave() {
        root.downloadBusyError = ""
        if (Settings.connectionMode === "external")
            return true
        if (root.selectedKey.length === 0 || root.selectedQuantId.length === 0)
            return true
        if (root.selectedQuantDownloading || root.selectedQuantActive || root.selectedQuantInstalled)
            return true
        if (root.installerActive) {
            root.downloadBusyError = qsTr("Wait for the current download to finish or cancel it before selecting another model to download.")
            return false
        }
        if (!root.missingConfirmed) {
            const row = root.translateModel ? root.translateModel.rowFor(root.selectedKey) : null
            const title = (row && row.title) ? row.title : root.selectedKey
            const size = (root.currentQuant && root.currentQuant.size) ? root.currentQuant.size : 0
            missingDialog.items = [{
                key: root.selectedKey,
                model: title,
                quantId: root.selectedQuantId,
                size: size
            }]
            missingDialog.open()
            return false
        }
        return true
    }

    function saveValues() {
        hfTokenField.save()
        root.downloadBusyError = ""
        const confirmed = root.missingConfirmed
        root.missingConfirmed = false
        if (Settings.connectionMode === "external")
            return true
        if (root.selectedKey.length === 0 || root.selectedQuantId.length === 0)
            return true
        if (root.selectedQuantDownloading || root.selectedQuantActive)
            return true

        const missing = ModelInstaller.applyTaskChoices([{
            task: "translate",
            key: root.selectedKey,
            quantId: root.selectedQuantId
        }])
        if (missing.length > 0 && confirmed) {
            root.downloadingKey = missing[0].key
            root.downloadingQuantId = missing[0].quantId
            ModelInstaller.queueTaskInstalls(missing)
        }
        return true
    }

    function cancelValues() {
        root.missingConfirmed = false
        root.downloadBusyError = ""
        root.modelFilesError = ""
        hfTokenField.load()
        syncFromInstaller()
    }

    function resetValues() {
        root.loadValues()
    }

    onVisibleChanged: {
        if (root.windowVisible && root.visible && !root.loading)
            root.refreshSelectedQuants()
    }

    Connections {
        target: Settings
        enabled: root.windowVisible && root.visible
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
        enabled: root.windowVisible && root.visible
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

                        GladLabel {
                            Layout.fillWidth: true
                            font.pixelSize: Theme.bodySize
                            font.bold: true
                            color: Theme.textPrimary
                            text: qsTr("Translation model")
                        }
                        IconToolButton {
                            text: qsTr("Models folder")
                            iconName: "folder"
                            onClicked: root.modelFilesError = Controller.openModelsFolder()
                        }
                        GladButton {
                            text: qsTr("Configure runtime")
                            flat: true
                            onClicked: root.runtimeSectionRequested()
                        }
                    }

                    GladLabel {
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
                        implicitHeight: contentHeight
                        interactive: false
                        spacing: Theme.spacingSmall
                        model: root.translateModel

                        delegate: Rectangle {
                            id: modelRow

                            required property string key
                            required property string title
                            required property string subtitle
                            required property string license
                            required property var quants
                            required property bool active

                            readonly property bool isSelected: root.selectedKey === modelRow.key
                            readonly property var installedQuants: {
                                const out = []
                                for (const q of (modelRow.quants || [])) {
                                    if (q.installed === true)
                                        out.push(q)
                                }
                                return out
                            }
                            readonly property bool hasInstalled: modelRow.installedQuants.length > 0
                            readonly property string firstInstalledQuantId: modelRow.hasInstalled ? modelRow.installedQuants[0].id : ""
                            readonly property string installedSummary: {
                                const parts = []
                                for (const q of modelRow.installedQuants) {
                                    parts.push(q.sizeLabel && q.sizeLabel.length > 0
                                               ? (q.id + " (" + q.sizeLabel + ")")
                                               : q.id)
                                }
                                return parts.join(", ")
                            }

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
                                        root.missingConfirmed = false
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

                                    GladLabel {
                                        text: modelRow.title
                                        font.pixelSize: Theme.bodySize
                                        font.bold: true
                                        color: Theme.textPrimary
                                    }
                                    GladLabel {
                                        visible: modelRow.active
                                        text: qsTr("active")
                                        font.pixelSize: Theme.captionSize
                                        color: Theme.success
                                    }
                                    GladLabel {
                                        visible: !modelRow.active && modelRow.hasInstalled
                                        text: qsTr("installed")
                                        font.pixelSize: Theme.captionSize
                                        color: Theme.textSecondary
                                    }
                                    Item { Layout.fillWidth: true }
                                    GladLabel {
                                        visible: modelRow.license.length > 0
                                        text: modelRow.license
                                        font.pixelSize: Theme.captionSize
                                        color: Theme.textMuted
                                    }
                                    ToolButton {
                                        visible: modelRow.hasInstalled
                                        implicitWidth: leftPadding + rightPadding + contentItem.implicitWidth
                                        implicitHeight: Math.max(Theme.controlHeight, topPadding + bottomPadding + contentItem.implicitHeight)
                                        onClicked: {
                                            root.modelFilesError = ""
                                            const qid = (modelRow.isSelected && root.selectedQuantInstalled)
                                                        ? root.selectedQuantId
                                                        : modelRow.firstInstalledQuantId
                                            root.modelFilesError = ModelInstaller.openQuantFolder(modelRow.key, qid, "translate")
                                        }
                                        ToolTip.visible: hovered
                                        ToolTip.text: qsTr("Open model folder")

                                        contentItem: Item {
                                            implicitWidth: modelFolderIcon.size
                                            implicitHeight: modelFolderIcon.size

                                            Icon {
                                                id: modelFolderIcon
                                                anchors.centerIn: parent
                                                name: "folder"
                                                size: Theme.iconSizeMedium
                                                color: Theme.textSecondary
                                            }
                                        }
                                    }
                                    ToolButton {
                                        visible: modelRow.hasInstalled
                                        implicitWidth: leftPadding + rightPadding + contentItem.implicitWidth
                                        implicitHeight: Math.max(Theme.controlHeight, topPadding + bottomPadding + contentItem.implicitHeight)
                                        onClicked: {
                                            root.modelFilesError = ""
                                            const multi = modelRow.installedQuants.length > 1
                                            deleteFileDialog.deleteMode = multi ? "model" : "quant"
                                            deleteFileDialog.modelKey = modelRow.key
                                            deleteFileDialog.quantId = modelRow.firstInstalledQuantId
                                            deleteFileDialog.subject = multi
                                                                       ? modelRow.title
                                                                       : (modelRow.title + " · " + modelRow.firstInstalledQuantId)
                                            deleteFileDialog.quantCount = modelRow.installedQuants.length
                                            deleteFileDialog.isActive = modelRow.active
                                            deleteFileDialog.open()
                                        }
                                        ToolTip.visible: hovered
                                        ToolTip.text: modelRow.installedQuants.length > 1
                                                      ? qsTr("Delete all downloaded quantizations")
                                                      : qsTr("Delete model")

                                        contentItem: Item {
                                            implicitWidth: modelTrashIcon.size
                                            implicitHeight: modelTrashIcon.size

                                            Icon {
                                                id: modelTrashIcon
                                                anchors.centerIn: parent
                                                name: "trash-2"
                                                size: Theme.iconSizeMedium
                                                color: Theme.textSecondary
                                            }
                                        }
                                    }
                                    ToolButton {
                                        implicitWidth: leftPadding + rightPadding + contentItem.implicitWidth
                                        implicitHeight: Math.max(Theme.controlHeight, topPadding + bottomPadding + contentItem.implicitHeight)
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

                                GladLabel {
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                    wrapMode: Text.NoWrap
                                    font.pixelSize: Theme.footnoteSize
                                    color: Theme.textMuted
                                    text: modelRow.subtitle
                                }

                                GladLabel {
                                    Layout.fillWidth: true
                                    visible: modelRow.hasInstalled
                                    elide: Text.ElideRight
                                    wrapMode: Text.NoWrap
                                    font.pixelSize: Theme.footnoteSize
                                    color: Theme.textSecondary
                                    text: qsTr("Downloaded: %1").arg(modelRow.installedSummary)
                                }

                                Loader {
                                    Layout.fillWidth: true
                                    active: modelRow.isSelected && root.quantOptions.length > 0
                                    visible: active
                                    sourceComponent: RowLayout {
                                        spacing: Theme.spacingSmall

                                        GladLabel {
                                            text: qsTr("Quantization")
                                            font.pixelSize: Theme.bodySmallSize
                                            color: Theme.textSecondary
                                        }

                                        GladComboBox {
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
                                                    root.missingConfirmed = false
                                                    root.downloadBusyError = ""
                                                    if (!root.loading)
                                                        root.edited()
                                                }
                                            }
                                        }

                                        ToolButton {
                                            visible: root.selectedQuantInstalled && modelRow.installedQuants.length > 1
                                            implicitWidth: leftPadding + rightPadding + contentItem.implicitWidth
                                            implicitHeight: Math.max(Theme.controlHeight, topPadding + bottomPadding + contentItem.implicitHeight)
                                            onClicked: {
                                                root.modelFilesError = ""
                                                deleteFileDialog.deleteMode = "quant"
                                                deleteFileDialog.modelKey = modelRow.key
                                                deleteFileDialog.quantId = root.selectedQuantId
                                                deleteFileDialog.subject = modelRow.title + " · " + root.selectedQuantId
                                                deleteFileDialog.quantCount = 1
                                                deleteFileDialog.isActive = root.selectedQuantActive
                                                deleteFileDialog.open()
                                            }
                                            ToolTip.visible: hovered
                                            ToolTip.text: qsTr("Delete %1").arg(root.selectedQuantId)

                                            contentItem: Item {
                                                implicitWidth: quantTrashIcon.size
                                                implicitHeight: quantTrashIcon.size

                                                Icon {
                                                    id: quantTrashIcon
                                                    anchors.centerIn: parent
                                                    name: "trash-2"
                                                    size: Theme.iconSizeMedium
                                                    color: Theme.textSecondary
                                                }
                                            }
                                        }

                                        Item { Layout.fillWidth: true }

                                        GladButton {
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
                    }

                    GladLabel {
                        Layout.fillWidth: true
                        visible: !root.translateModel || root.translateModel.count === 0
                        wrapMode: Text.WordWrap
                        font.pixelSize: Theme.footnoteSize
                        color: Theme.textMuted
                        text: qsTr("No translation model profiles found.")
                    }

                    GladLabel {
                        Layout.fillWidth: true
                        visible: root.downloadBusyError.length > 0
                        wrapMode: Text.WordWrap
                        font.pixelSize: Theme.footnoteSize
                        color: Theme.error
                        text: root.downloadBusyError
                    }

                    GladLabel {
                        Layout.fillWidth: true
                        visible: root.modelFilesError.length > 0
                        wrapMode: Text.WordWrap
                        font.pixelSize: Theme.footnoteSize
                        color: Theme.error
                        text: root.modelFilesError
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
                    visible: root.installerActive || ModelInstaller.canResume
                    busy: root.installerActive
                    progressVisible: root.installerActive || (ModelInstaller.canResume && ModelInstaller.progress > 0)
                    progress: ModelInstaller.progress
                    resumeVisible: ModelInstaller.canResume
                    cancelVisible: ModelInstaller.taskQueueActive || ModelInstaller.canResume
                    onResumeClicked: ModelInstaller.resumeInstall()
                    onCancelClicked: ModelInstaller.cancelTaskInstalls()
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

                        GladLabel {
                            Layout.fillWidth: true
                            font.pixelSize: Theme.bodySize
                            font.bold: true
                            color: Theme.textPrimary
                            text: qsTr("Hugging Face token (optional)")
                        }
                        GladCheckBox {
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
                        onCommitted: (text) => Settings.setHfToken(text)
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

        contentItem: ColumnLayout {
            width: missingDialog.availableWidth
            spacing: Theme.spacingSmall

            Repeater {
                model: missingDialog.items

                delegate: GladLabel {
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
                root.missingConfirmed = true
                missingDialog.close()
                root.saveConfirmed()
            }
            onRejected: missingDialog.close()
        }
    }

    Dialog {
        id: deleteFileDialog

        property string deleteMode: "quant"
        property string modelKey: ""
        property string quantId: ""
        property string subject: ""
        property int quantCount: 0
        property bool isActive: false

        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        width: 420
        title: deleteFileDialog.deleteMode === "model" ? qsTr("Delete model files") : qsTr("Delete model file")

        background: Rectangle {
            color: Theme.surface
            radius: Theme.dialogRadius
            border.color: Theme.border
            border.width: 1
        }

        contentItem: GladLabel {
            width: deleteFileDialog.availableWidth
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.captionSize
            color: Theme.textSecondary
            text: deleteFileDialog.deleteMode === "model"
                  ? (deleteFileDialog.isActive
                     ? qsTr("%1 is currently selected for translation. Delete all %2 downloaded quantizations from disk anyway?").arg(deleteFileDialog.subject).arg(deleteFileDialog.quantCount)
                     : qsTr("Delete all %1 downloaded quantizations of %2 from disk?").arg(deleteFileDialog.quantCount).arg(deleteFileDialog.subject))
                  : (deleteFileDialog.isActive
                     ? qsTr("%1 is currently selected for translation. Delete it from disk anyway?").arg(deleteFileDialog.subject)
                     : qsTr("Delete %1 from disk?").arg(deleteFileDialog.subject))
        }

        footer: DialogButtons {
            cancelText: qsTr("Cancel")
            acceptText: qsTr("Delete")
            onRejected: deleteFileDialog.close()
            onAccepted: {
                root.modelFilesError = ""
                const err = deleteFileDialog.deleteMode === "model"
                            ? ModelInstaller.removeModelRow(deleteFileDialog.modelKey, "translate")
                            : ModelInstaller.removeQuant(deleteFileDialog.modelKey, deleteFileDialog.quantId, "translate")
                deleteFileDialog.close()
                root.modelFilesError = err
            }
        }
    }

    RequestParamsPopup {
        id: requestParamsPopup
        onEdited: if (!root.loading) root.edited()
    }
}
