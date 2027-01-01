pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import GladTranslate
import GladUI
import "../Common"

Item {
    id: root

    property var missingChoices: []

    signal modelsInstalled()

    readonly property bool complete: root.phase === "done"
                            && Runtime.configValid
                            && SelfTest.selftestOk
                            && !SelfTest.selftestRunning

    property string phase: "idle"
    property string failureKind: ""
    property bool userCancelled: false

    readonly property bool needsRuntime: !Runtime.serverPathValid
    readonly property bool needsModels: root.missingChoices.length > 0
    readonly property bool canResumeModels: root.phase === "failed" && root.failureKind === "modelDownloadFailed" && ModelInstaller.canResume
    readonly property bool chainBusy: RuntimeInstaller.busy || ModelInstaller.busy || ModelInstaller.taskQueueActive || SelfTest.selftestRunning

    readonly property real totalDownloadBytes: {
        let total = 0
        for (const choice of root.missingChoices)
            total += choice.size || 0
        return total
    }

    readonly property string statusText: {
        switch (root.phase) {
        case "runtime":
            return qsTr("Downloading the runtime…")
        case "models":
            return qsTr("Downloading the model…")
        case "check":
            return qsTr("Checking…")
        case "done":
            return qsTr("Check passed")
        case "failed":
            return qsTr("Check failed")
        default:
            return qsTr("The check has not run yet")
        }
    }

    readonly property color statusColor: {
        if (root.phase === "done")
            return Theme.success
        if (root.phase === "failed")
            return Theme.error
        if (root.chainBusy)
            return Theme.textSecondary
        return Theme.textMuted
    }

    readonly property var failure: root.failureDescription(root.failureKind)

    function failureDescription(kind) {
        switch (kind) {
        case "runtimeMissing":
            return {
                reason: qsTr("The llama.cpp runtime is not installed — its file is missing."),
                action: qsTr("Press the button above to download the runtime, or pick an installed build in Settings → Runtime.")
            }
        case "modelMissing":
            return {
                reason: qsTr("The translation model is not installed — its file is missing."),
                action: qsTr("Pick another model in Settings → Models, or press the button above to download it.")
            }
        case "runtimeDownloadFailed":
            return {
                reason: qsTr("The runtime could not be downloaded."),
                action: qsTr("Check your internet connection and free disk space, then press the button above again.")
            }
        case "modelDownloadFailed":
            return {
                reason: qsTr("The model could not be downloaded."),
                action: qsTr("Check your internet connection and free disk space, then press the button above again.")
            }
        case "portBusy":
            return {
                reason: qsTr("The server could not start because its port is taken by another program."),
                action: qsTr("Free the port or enable automatic port selection in Settings → Runtime, then retry.")
            }
        case "notEnoughMemory":
            return {
                reason: qsTr("The model did not fit into the memory of this machine."),
                action: qsTr("Pick a lighter quantization in Settings → Models, or lower the context size in launch parameters.")
            }
        case "backendUnavailable":
            return {
                reason: qsTr("The selected backend cannot run on this computer."),
                action: qsTr("Pick another backend on the Hardware step or in Settings → Runtime.")
            }
        case "noAnswer":
            return {
                reason: qsTr("The server is running but did not answer the test request in time."),
                action: qsTr("The model may still be loading — retry or check the server log in the main window.")
            }
        default:
            return {
                reason: qsTr("The check could not be completed."),
                action: qsTr("Press the button above again. If it keeps failing, look at the server log in the main window.")
            }
        }
    }

    implicitHeight: contentColumn.implicitHeight + 40

    onVisibleChanged: {
        if (root.visible && !root.chainBusy) {
            root.phase = "idle"
            root.failureKind = ""
            root.userCancelled = false
        }
    }

    function fmtBytes(bytes) {
        if (bytes <= 0)
            return ""
        if (bytes >= 1073741824)
            return (bytes / 1073741824).toFixed(1) + " GiB"
        if (bytes >= 1048576)
            return (bytes / 1048576).toFixed(1) + " MiB"
        return (bytes / 1024).toFixed(1) + " KiB"
    }

    function startChain() {
        if (root.chainBusy)
            return
        const resumeModels = root.canResumeModels
        root.userCancelled = false
        root.failureKind = ""
        if (root.needsRuntime) {
            root.phase = "runtime"
            RuntimeInstaller.startDownloadAndInstall()
        } else {
            root.startModelQueue(resumeModels)
        }
    }

    function startModelQueue(resumeModels) {
        root.userCancelled = false
        if (resumeModels === true) {
            root.phase = "models"
            ModelInstaller.resumeInstall()
        } else if (root.needsModels) {
            root.phase = "models"
            ModelInstaller.queueTaskInstalls(root.missingChoices)
            if (!ModelInstaller.taskQueueActive) {
                if (ModelInstaller.state === ModelInstaller.Error) {
                    root.failureKind = "modelDownloadFailed"
                    root.phase = "failed"
                } else {
                    root.modelsInstalled()
                    root.runCheck()
                }
            }
        } else {
            root.runCheck()
        }
    }

    function runCheck() {
        root.phase = "check"
        SelfTest.runSelfTestQml()
    }

    Connections {
        target: RuntimeInstaller
        function onStateChanged() {
            if (!root.visible || root.phase !== "runtime")
                return
            if (RuntimeInstaller.state === RuntimeInstaller.Installed)
                root.startModelQueue()
            else if (RuntimeInstaller.state === RuntimeInstaller.Error) {
                if (root.userCancelled) {
                    root.userCancelled = false
                    root.failureKind = ""
                    root.phase = "idle"
                } else {
                    root.failureKind = "runtimeDownloadFailed"
                    root.phase = "failed"
                }
            }
        }
    }

    Connections {
        target: ModelInstaller
        function onTaskQueueStateChanged() {
            if (!root.visible || root.phase !== "models" || ModelInstaller.taskQueueActive)
                return
            if (root.userCancelled) {
                root.userCancelled = false
                root.failureKind = ""
                root.phase = "idle"
            } else if (ModelInstaller.state === ModelInstaller.Error) {
                root.failureKind = "modelDownloadFailed"
                root.phase = "failed"
            } else {
                root.modelsInstalled()
                root.runCheck()
            }
        }
    }

    Connections {
        target: SelfTest
        function onSelftestFinished() {
            if (!root.visible || root.phase !== "check" || SelfTest.selftestRunning)
                return
            if (SelfTest.selftestOk) {
                root.failureKind = ""
                root.phase = "done"
            } else {
                root.failureKind = SelfTest.selftestFailure.length ? SelfTest.selftestFailure : "unknown"
                root.phase = "failed"
            }
        }
    }

    ColumnLayout {
        id: contentColumn
        anchors.fill: parent
        anchors.margins: 20
        spacing: Theme.spacing

        GladLabel {
            Layout.fillWidth: true
            text: qsTr("Check and launch")
            font.pixelSize: Theme.headingSize3
            font.bold: true
            color: Theme.textPrimary
        }

        GladLabel {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Theme.textSecondary
            text: qsTr("Download anything that is still missing — the runtime and model — then run a quick end-to-end translation check.")
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: root.needsRuntime || root.needsModels
            spacing: Theme.spacingSmall

            GladLabel {
                text: qsTr("To download")
                font.bold: true
            }

            GladLabel {
                visible: root.needsRuntime
                Layout.fillWidth: true
                text: qsTr("llama.cpp runtime — %1 backend")
                      .arg(RuntimeInstaller.backendDisplayName(RuntimeInstaller.backend))
            }

            Repeater {
                model: root.missingChoices

                delegate: GladLabel {
                    id: missingRow
                    required property var modelData
                    Layout.fillWidth: true
                    text: missingRow.modelData.model + " · " + missingRow.modelData.quantId
                          + (missingRow.modelData.size > 0
                             ? " (" + root.fmtBytes(missingRow.modelData.size) + ")" : "")
                }
            }

            GladLabel {
                visible: root.totalDownloadBytes > 0
                font.pixelSize: Theme.captionSize
                color: Theme.textSecondary
                text: qsTr("Model total: %1").arg(root.fmtBytes(root.totalDownloadBytes))
            }
        }

        GladLabel {
            Layout.fillWidth: true
            visible: !root.needsRuntime && !root.needsModels
            color: Theme.textSecondary
            text: qsTr("Everything is already installed — only the check remains.")
        }

        GladButton {
            emphasis: true
            text: (!root.needsRuntime && root.canResumeModels)
                  ? qsTr("Resume download and check")
                  : (root.needsRuntime || root.needsModels ? qsTr("Download and check") : qsTr("Check"))
            enabled: !root.chainBusy
            onClicked: root.startChain()
        }

        GladLabel {
            Layout.fillWidth: true
            Layout.topMargin: Theme.spacing
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.headingSize3
            font.bold: true
            color: root.statusColor
            text: root.statusText
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: root.phase === "failed"
            spacing: Theme.spacingSmall

            GladLabel {
                text: qsTr("What went wrong")
                font.bold: true
                color: Theme.textSecondary
            }

            GladLabel {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: root.failure.reason
            }

            GladLabel {
                Layout.topMargin: Theme.spacingSmall
                text: qsTr("What to do")
                font.bold: true
                color: Theme.textSecondary
            }

            GladLabel {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: root.failure.action
            }
        }

        InstallerStatusLabel {
            Layout.fillWidth: true
            visible: root.phase === "runtime" && RuntimeInstaller.busy
            isError: RuntimeInstaller.state === RuntimeInstaller.Error
            busy: RuntimeInstaller.busy
            statusText: RuntimeInstaller.statusMessage
        }
        InstallerProgressRow {
            Layout.fillWidth: true
            visible: root.phase === "runtime" && RuntimeInstaller.busy
            busy: RuntimeInstaller.busy
            progress: RuntimeInstaller.progress
            cancelVisible: RuntimeInstaller.state === RuntimeInstaller.Downloading
            onCancelClicked: {
                if (RuntimeInstaller.state !== RuntimeInstaller.Downloading)
                    return
                root.userCancelled = true
                RuntimeInstaller.cancelInstall()
            }
        }

        InstallerStatusLabel {
            Layout.fillWidth: true
            visible: (root.phase === "models" && (ModelInstaller.busy || ModelInstaller.taskQueueActive)) || root.canResumeModels
            isError: ModelInstaller.state === ModelInstaller.Error
            busy: ModelInstaller.busy || ModelInstaller.taskQueueActive
            statusText: ModelInstaller.statusMessage
        }
        InstallerProgressRow {
            Layout.fillWidth: true
            visible: (root.phase === "models" && (ModelInstaller.busy || ModelInstaller.taskQueueActive)) || root.canResumeModels
            busy: ModelInstaller.busy || ModelInstaller.taskQueueActive
            progressVisible: (ModelInstaller.busy || ModelInstaller.taskQueueActive) || (root.canResumeModels && ModelInstaller.progress > 0)
            progress: ModelInstaller.progress
            resumeVisible: root.canResumeModels
            cancelVisible: true
            onResumeClicked: {
                root.userCancelled = false
                root.failureKind = ""
                root.phase = "models"
                ModelInstaller.resumeInstall()
            }
            onCancelClicked: {
                root.userCancelled = true
                const wasFailed = root.phase === "failed"
                ModelInstaller.cancelTaskInstalls()
                if (wasFailed) {
                    root.userCancelled = false
                    root.failureKind = ""
                    root.phase = "idle"
                }
            }
        }

        Item { Layout.fillHeight: true }
    }
}
