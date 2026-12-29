pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate
import "../Common"

Item {
    id: root

    property string role: "translate"
    property string mode: "managed"
    property bool activeVisible: true
    property bool secretConfirmed: false

    signal edited()
    signal saveConfirmed()

    readonly property bool externalMode: root.mode === "external"
    readonly property var profiles: LaunchProfiles
    readonly property string runtimeNote: LaunchProfiles.modelRuntimeNote

    property var memoryEstimate: ({})
    readonly property bool hasValidEstimate: root.memoryEstimate.valid === true
                                             && (root.memoryEstimate.modelBytes || 0) > 0

    function refreshMemoryEstimate() {
        root.memoryEstimate = root.externalMode
                ? ({})
                : Runtime.estimateModelMemory(Settings.launchModelPathForRole(root.role), root.role)
    }

    function loadValues() {
        root.secretConfirmed = false
        root.profiles.reloadDraft()
        root.refreshMemoryEstimate()
    }

    onActiveVisibleChanged: {
        if (root.activeVisible)
            root.refreshMemoryEstimate()
    }

    Connections {
        target: ModelInstaller
        enabled: root.activeVisible
        function onInstalledChanged() { root.refreshMemoryEstimate() }
    }

    Connections {
        target: Settings
        enabled: root.activeVisible
        function onModelPathChanged() { root.refreshMemoryEstimate() }
        function onModelIdChanged() { root.refreshMemoryEstimate() }
    }

    Connections {
        target: LaunchProfiles
        enabled: root.activeVisible
        function onProfileChanged() { root.refreshMemoryEstimate() }
    }

    function confirmSave() {
        if (!root.secretConfirmed && root.profiles.draftHasSecretLikeParameter()) {
            secretValueDialog.open()
            return false
        }
        return true
    }

    function saveValues() {
        root.profiles.saveDraft()
        return true
    }

    function resetValues() {
        root.secretConfirmed = false
        root.profiles.loadDefaultDraft()
    }

    readonly property real nameWidth: 0.24
    readonly property real valueWidth: 0.2

    ColumnLayout {
        id: launchColumn
        anchors.fill: parent
        visible: !root.externalMode
        spacing: Theme.spacingSmall

        Item { implicitHeight: Theme.spacingSmall }

        RuntimeNoteWarning {
            note: root.runtimeNote
        }

        ParamsTableEditor {
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: root.profiles.draftModel
            nameWidth: root.nameWidth
            valueWidth: root.valueWidth
            valuePlaceholder: qsTr("(flag)")
            setValue: (row, text) => {
                const written = root.profiles.setDraftValue(row, text)
                if (written) {
                    root.secretConfirmed = false
                    root.edited()
                }
                return written
            }
        }

        LLOLabel {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.footnoteSize
            color: Theme.helpColor
            visible: root.hasValidEstimate
            text: root.hasValidEstimate
                  ? qsTr("Video memory for this model: %1 of %2 on this card — weights %3, KV cache %4, working set %5, overhead %6.")
                        .arg(root.memoryEstimate.requiredLabel)
                        .arg(root.memoryEstimate.vramLabel)
                        .arg(root.memoryEstimate.modelLabel)
                        .arg(root.memoryEstimate.kvLabel)
                        .arg(root.memoryEstimate.computeLabel)
                        .arg(root.memoryEstimate.overheadLabel)
                  : ""
        }

        LLOLabel {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.footnoteSize
            color: Theme.helpColor
            visible: root.hasValidEstimate && root.memoryEstimate.cpuOffload === true && root.memoryEstimate.overVramBudget === true
            text: qsTr("Partial offload: the card holds %1 of the weights, %2 stay in RAM — RAM >= %3 of %4 on this machine.")
                  .arg(root.memoryEstimate.splitInVramLabel)
                  .arg(root.memoryEstimate.splitInRamLabel)
                  .arg(root.memoryEstimate.requiredRamLabel)
                  .arg(root.memoryEstimate.ramLabel)
        }

        LLOLabel {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.footnoteSize
            color: Theme.error
            visible: root.hasValidEstimate && root.memoryEstimate.overVramBudget === true && root.memoryEstimate.cpuOffload !== true
            text: qsTr("The model does not fit in this card's video memory. Lower the number of GPU layers or the context window, or pick a smaller quantization.")
        }

        LLOLabel {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.footnoteSize
            color: Theme.error
            visible: root.hasValidEstimate && root.memoryEstimate.overRamBudget === true
            text: qsTr("Not enough RAM for partial offload: the model needs %1, this machine has %2.")
                  .arg(root.memoryEstimate.requiredRamLabel)
                  .arg(root.memoryEstimate.ramLabel)
        }

        LLOLabel {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.footnoteSize
            color: Theme.helpColor
            text: qsTr("Machine parameters: GPU layers, flash attention, and context window. Model-specific settings come from the active model profile.")
        }
    }

    ColumnLayout {
        anchors.fill: parent
        visible: root.externalMode
        spacing: Theme.spacingSmall

        LLOLabel {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.footnoteSize
            color: Theme.helpColor
            text: qsTr("The model is managed by the external server. Local launch parameters are not used in this mode.")
        }

        Item { Layout.fillHeight: true }
    }

    InterruptConfirmDialog {
        id: secretValueDialog

        title: qsTr("Save the value anyway?")
        prompt: qsTr("The value will be stored as plain text in the launch profile.")
        promptColor: Theme.accentAttention
        confirmText: qsTr("Save")
        onConfirmed: {
            root.secretConfirmed = true
            root.saveConfirmed()
        }
    }
}
