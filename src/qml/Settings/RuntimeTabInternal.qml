pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate
import GladUI
import "../Common"

ColumnLayout {
    id: root

    spacing: Theme.spacing

    signal edited()

    property var backendOptions: []

    function loadValues() {
        buildInstallOptions()
    }

    function buildInstallOptions() {
        RuntimeInstaller.rescanInstalledBuilds()
        const b = []
        for (let bi = 0; bi < RuntimeInstaller.availableBackends.length; bi++)
            b.push(RuntimeInstaller.backendDisplayName(RuntimeInstaller.availableBackends[bi]))
        backendOptions = b
        syncChannelBox()
        syncBackendBox()
    }

    function syncChannelBox() {
        if (!channelBox)
            return
        channelBox.currentIndex = RuntimeInstaller.channel === "beta" ? 1 : 0
    }

    function syncBackendBox() {
        if (!backendBox)
            return
        const idx = RuntimeInstaller.availableBackends.indexOf(RuntimeInstaller.backend)
        backendBox.currentIndex = idx >= 0 ? idx : 0
    }

    Connections {
        target: RuntimeInstaller
        function onBackendChanged() {
            root.syncBackendBox()
        }
        function onChannelChanged() {
            root.syncChannelBox()
        }
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: buildsCard.implicitHeight + Theme.spacing * 2
        color: Theme.surfaceAlt
        border.color: Theme.border
        border.width: 1
        radius: Theme.controlRadius + 2

        ColumnLayout {
            id: buildsCard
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
                    text: qsTr("llama.cpp builds")
                    font.pixelSize: Theme.bodySize
                    font.bold: true
                    color: Theme.textPrimary
                }
                GladButton {
                    text: qsTr("Clean up unused builds")
                    enabled: !RuntimeInstaller.busy
                    onClicked: RuntimeInstaller.cleanupUnusedBuilds()
                }
            }

            GladLabel {
                Layout.fillWidth: true
                visible: RuntimeInstaller.installedBuildCount === 0
                font.pixelSize: Theme.footnoteSize
                color: Theme.textMuted
                text: qsTr("No runtime installed yet")
            }

            RuntimeBuildsList {
                id: buildsList
                visible: RuntimeInstaller.installedBuildCount > 0
                Layout.fillWidth: true
                Layout.preferredHeight: buildsList.implicitHeight
                maxVisibleRows: -1
                scrollable: false
                onActionError: (msg) => buildsError.text = msg
            }

            GladLabel {
                id: buildsError
                Layout.fillWidth: true
                visible: text.length > 0
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.footnoteSize
                color: Theme.error
            }

            GladLabel {
                Layout.fillWidth: true
                font.pixelSize: Theme.footnoteSize
                color: Theme.textMuted
                text: qsTr("Platform: %1 · recommended backend: %2")
                    .arg(RuntimeInstaller.platformLabel)
                    .arg(RuntimeInstaller.backendDisplayName(RuntimeInstaller.recommendedBackend))
            }
        }
    }

    Rectangle {
        id: updatesCard

        readonly property bool fetching: RuntimeInstaller.state === RuntimeInstaller.Fetching
        readonly property bool installing: RuntimeInstaller.state === RuntimeInstaller.Downloading
                                            || RuntimeInstaller.state === RuntimeInstaller.Installing
        readonly property bool failed: RuntimeInstaller.state === RuntimeInstaller.Error
        readonly property bool catalogEmpty: RuntimeInstaller.releaseCount === 0
        readonly property bool candidateInstalled: RuntimeInstaller.candidateInstalled
        readonly property bool candidateIsActive: RuntimeInstaller.installedBuild.length > 0
                                                  && RuntimeInstaller.releaseIsActive(RuntimeInstaller.selectedRelease)
        readonly property bool offered: !updatesCard.catalogEmpty
                                        && RuntimeInstaller.candidateTag.length > 0
                                        && !updatesCard.candidateIsActive
                                        && !updatesCard.installing
                                        && !updatesCard.fetching
                                        && !updatesCard.failed
        readonly property bool upToDate: !updatesCard.offered
                                       && !updatesCard.failed && !updatesCard.fetching
                                       && !updatesCard.installing && !updatesCard.catalogEmpty
                                       && RuntimeInstaller.installedBuild.length > 0

        Layout.fillWidth: true
        implicitHeight: updatesColumn.implicitHeight + Theme.spacing * 2
        color: Theme.surfaceAlt
        border.color: Theme.border
        border.width: 1
        radius: Theme.controlRadius + 2

        function candidateText() {
            const parts = []
            if (RuntimeInstaller.candidateTag.length)
                parts.push(RuntimeInstaller.candidateTag)
            if (RuntimeInstaller.candidateDate.length)
                parts.push(RuntimeInstaller.candidateDate)
            if (RuntimeInstaller.candidateSize.length && !updatesCard.candidateInstalled)
                parts.push(RuntimeInstaller.candidateSize)
            return parts.join(" · ")
        }

        ColumnLayout {
            id: updatesColumn
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: Theme.spacing
            spacing: Theme.spacingSmall

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacing

                GladLabel {
                    text: qsTr("Updates")
                    font.pixelSize: Theme.bodySize
                    font.bold: true
                    color: Theme.textPrimary
                }
                Item { Layout.fillWidth: true }
                GladLabel {
                    visible: RuntimeInstaller.checkedAtLabel.length > 0
                    text: qsTr("Checked at %1").arg(RuntimeInstaller.checkedAtLabel)
                    font.pixelSize: Theme.footnoteSize
                    color: Theme.textMuted
                }
                IconToolButton {
                    iconName: "rotate-cw"
                    text: ""
                    enabled: !RuntimeInstaller.busy
                    onClicked: RuntimeInstaller.checkForUpdates()
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Check for updates")
                }
            }

            Rectangle {
                Layout.fillWidth: true
                visible: RuntimeInstaller.catalogWarning.length > 0
                implicitHeight: warningText.implicitHeight + 2 * Theme.spacingSmall
                radius: Theme.controlRadius
                color: Theme.warningBg
                border.color: Theme.warning
                border.width: 1

                GladLabel {
                    id: warningText
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: Theme.spacingSmall
                    wrapMode: Text.WordWrap
                    font.pixelSize: Theme.footnoteSize
                    color: Theme.textPrimary
                    text: RuntimeInstaller.catalogWarning
                }
            }

            RowLayout {
                Layout.fillWidth: true
                visible: updatesCard.failed
                spacing: Theme.spacing

                Rectangle {
                    implicitWidth: errorBadge.implicitWidth + Theme.spacing * 2
                    implicitHeight: errorBadge.implicitHeight + Theme.spacingSmall * 2
                    radius: Theme.controlRadius
                    color: Theme.diffRemovedBg
                    border.color: Theme.error
                    border.width: 1

                    GladLabel {
                        id: errorBadge
                        anchors.centerIn: parent
                        font.pixelSize: Theme.footnoteSize
                        color: Theme.error
                        text: updatesCard.catalogEmpty ? qsTr("Could not check")
                                                       : qsTr("Could not install")
                    }
                }
                GladLabel {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    font.pixelSize: Theme.footnoteSize
                    color: Theme.textSecondary
                    text: RuntimeInstaller.statusMessage
                }
                GladButton {
                    text: qsTr("Retry")
                    onClicked: {
                        if (updatesCard.catalogEmpty)
                            RuntimeInstaller.checkForUpdates()
                        else
                            RuntimeInstaller.startDownloadAndInstall()
                    }
                }
            }

            GladLabel {
                Layout.fillWidth: true
                visible: updatesCard.fetching
                font.pixelSize: Theme.footnoteSize
                color: Theme.textMuted
                text: RuntimeInstaller.statusMessage
            }

            RowLayout {
                Layout.fillWidth: true
                visible: updatesCard.offered
                spacing: Theme.spacingSmall

                GladLabel {
                    text: updatesCard.candidateInstalled ? qsTr("Installed")
                          : qsTr("Available")
                    font.pixelSize: Theme.bodySize
                }

                GladLabel {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    wrapMode: Text.NoWrap
                    font.pixelSize: Theme.bodySmallSize
                    color: Theme.textPrimary
                    text: updatesCard.candidateText()
                }

                GladButton {
                    visible: updatesCard.offered
                    text: updatesCard.candidateInstalled
                          ? qsTr("Activate")
                          : (RuntimeInstaller.installedBuild.length === 0 ? qsTr("Install") : qsTr("Update"))
                    emphasis: true
                    enabled: !RuntimeInstaller.busy
                    onClicked: {
                        if (updatesCard.candidateInstalled)
                            RuntimeInstaller.activateCandidate()
                        else
                            RuntimeInstaller.startDownloadAndInstall()
                    }
                }
                GladButton {
                    text: qsTr("Changes")
                    subtle: true
                    onClicked: RuntimeInstaller.openReleasePage()
                }
                UpdateVersionMenu {}
            }

            RowLayout {
                Layout.fillWidth: true
                visible: updatesCard.upToDate
                spacing: Theme.spacingSmall

                GladLabel {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    wrapMode: Text.NoWrap
                    font.pixelSize: Theme.bodySmallSize
                    color: Theme.textSecondary
                    text: qsTr("Active %1 — this is the latest build.").arg(RuntimeInstaller.installedBuild)
                }
                UpdateVersionMenu {}
            }

            RowLayout {
                Layout.fillWidth: true
                visible: updatesCard.installing
                spacing: Theme.spacingSmall

                GladLabel {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    wrapMode: Text.NoWrap
                    font.pixelSize: Theme.bodySmallSize
                    color: Theme.textPrimary
                    text: RuntimeInstaller.state === RuntimeInstaller.Installing
                          ? qsTr("Installing %1…").arg(RuntimeInstaller.candidateTag)
                          : qsTr("Downloading %1…").arg(RuntimeInstaller.candidateTag)
                }
                GladLabel {
                    font.pixelSize: Theme.bodySmallSize
                    color: Theme.textSecondary
                    text: Math.round(RuntimeInstaller.progress * 100) + "%"
                }
                GladButton {
                    text: qsTr("Cancel")
                    onClicked: RuntimeInstaller.cancelInstall()
                }
            }

            ProgressBar {
                Layout.fillWidth: true
                Layout.preferredHeight: 12
                visible: updatesCard.installing
                from: 0
                to: 1
                value: RuntimeInstaller.progress
            }

            GladLabel {
                Layout.fillWidth: true
                visible: updatesCard.offered && !updatesCard.candidateInstalled
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.footnoteSize
                color: Theme.textMuted
                text: qsTr("The installation runs in the background — you can keep working.")
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                Layout.topMargin: Theme.spacingSmall
                color: Theme.divider
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingSmall

                GladLabel {
                    text: qsTr("Channel")
                    font.pixelSize: Theme.footnoteSize
                    color: Theme.textMuted
                }
                GladComboBox {
                    id: channelBox
                    Layout.minimumWidth: 90
                    model: [qsTr("Stable"), qsTr("Beta")]
                    enabled: !RuntimeInstaller.busy
                    onModelChanged: root.syncChannelBox()
                    onActivated: {
                        RuntimeInstaller.channel = currentIndex === 1 ? "beta" : "stable"
                        root.edited()
                    }
                }

                GladLabel {
                    text: qsTr("Backend")
                    font.pixelSize: Theme.footnoteSize
                    color: Theme.textMuted
                }
                GladComboBox {
                    id: backendBox
                    Layout.minimumWidth: 110
                    model: root.backendOptions
                    enabled: !RuntimeInstaller.busy
                    onModelChanged: root.syncBackendBox()
                    onActivated: {
                        RuntimeInstaller.backend =
                            RuntimeInstaller.availableBackends[currentIndex]
                        root.edited()
                    }
                }
                Item { Layout.fillWidth: true }
            }
        }
    }
}
