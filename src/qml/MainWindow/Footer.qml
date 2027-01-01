pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate

import GladUI

Item {
    id: root
    implicitHeight: column.implicitHeight
    width: parent ? parent.width : 0

    property bool bannerDismissed: false
    property bool errorDismissed: false

    signal openLogRequested()

    readonly property bool serverActive: Runtime.state === Runtime.Starting || Runtime.state === Runtime.Ready
    property bool isManaged: false
    property string vramLabel: ""

    function refreshRuntimeInfo() {
        root.isManaged = Settings.isManagedRole("translate")
        if (!root.isManaged) {
            root.vramLabel = ""
            return
        }
        const path = Settings.launchModelPathForRole("translate")
        if (!path || path.length === 0) {
            root.vramLabel = ""
            return
        }
        const est = Runtime.estimateModelMemory(path, "translate")
        root.vramLabel = (est && est.valid && (est.modelBytes || 0) > 0 && est.requiredVramBytes > 0 && est.requiredLabel)
                         ? String(est.requiredLabel) : ""
    }

    Component.onCompleted: root.refreshRuntimeInfo()

    Connections {
        target: Settings
        function onTaskRuntimeModesChanged() { root.refreshRuntimeInfo() }
        function onConnectionModeChanged() { root.refreshRuntimeInfo() }
        function onModelPathChanged() { root.refreshRuntimeInfo() }
        function onModelIdChanged() { root.refreshRuntimeInfo() }
        function onLaunchProfileIdChanged() { root.refreshRuntimeInfo() }
    }

    Connections {
        target: ModelInstaller
        function onInstalledChanged() { root.refreshRuntimeInfo() }
    }

    Connections {
        target: LaunchProfiles
        function onProfileChanged() { root.refreshRuntimeInfo() }
    }

    Connections {
        target: Runtime
        function onLaunchConfigDirtyChanged() {
            if (!Runtime.launchConfigDirty)
                root.bannerDismissed = false
        }
        function onStateChanged() {
            if (Runtime.state !== Runtime.Ready)
                root.bannerDismissed = false
        }
    }

    Connections {
        target: Controller
        function onErrorMessageChanged() {
            if (Controller.errorMessage.length > 0)
                root.errorDismissed = false
        }
    }

    function dotColor(state) {
        if (!root.isManaged)
            return Theme.success
        switch (state) {
        case Runtime.Starting:  return Theme.warning
        case Runtime.Ready:     return Theme.success
        case Runtime.Failed:    return Theme.error
        default:                return Theme.nothing
        }
    }

    function stateText() {
        if (!root.isManaged)
            return qsTr("External API")
        const why = Runtime.statusMessage
        switch (Runtime.state) {
        case Runtime.NotConfigured: return qsTr("Runtime: not configured")
        case Runtime.Stopped:       return why.length ? why : qsTr("Runtime: stopped")
        case Runtime.Starting:      return why.length ? why : qsTr("Runtime: starting…")
        case Runtime.Ready:         return qsTr("Runtime: ready")
        case Runtime.Stopping:      return qsTr("Runtime: stopping…")
        case Runtime.Failed:        return why.length ? why : qsTr("Runtime: failed")
        default:                    return qsTr("Runtime: unknown")
        }
    }

    ColumnLayout {
        id: column
        width: parent.width
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: visible ? restartBannerRow.implicitHeight + Theme.spacingMedium : 0
            visible: root.isManaged && Runtime.state === Runtime.Ready && Runtime.launchConfigDirty && !root.bannerDismissed
            color: Theme.surfaceAlt
            border.color: Theme.border
            border.width: 1

            RowLayout {
                id: restartBannerRow
                anchors.fill: parent
                anchors.leftMargin: Theme.spacingLarge
                anchors.rightMargin: Theme.spacing
                spacing: Theme.spacing

                GladLabel {
                    Layout.fillWidth: true
                    color: Theme.textPrimary
                    font: Theme.bodySmall
                    text: qsTr("Launch settings changed — restart the server to apply them.")
                }
                GladButton {
                    text: qsTr("Restart")
                    enabled: !Runtime.lockedOut
                    onClicked: {
                        Runtime.restartServer()
                        root.bannerDismissed = false
                    }
                }
                GladButton {
                    text: qsTr("Hide")
                    subtle: true
                    onClicked: root.bannerDismissed = true
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: visible ? orphanBannerRow.implicitHeight + Theme.spacingMedium : 0
            visible: Runtime.orphanDetected
            color: Theme.surfaceAlt
            border.color: Theme.warning
            border.width: 1

            RowLayout {
                id: orphanBannerRow
                anchors.fill: parent
                anchors.leftMargin: Theme.spacingLarge
                anchors.rightMargin: Theme.spacing
                spacing: Theme.spacing

                GladLabel {
                    Layout.fillWidth: true
                    color: Theme.textPrimary
                    font: Theme.bodySmall
                    text: Runtime.orphanInfo
                    wrapMode: Text.Wrap
                }
                GladButton {
                    text: qsTr("Stop it")
                    onClicked: Runtime.terminateOrphan()
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: visible ? errorBannerRow.implicitHeight + Theme.spacingMedium : 0
            visible: Controller.errorMessage.length > 0 && !root.errorDismissed
            color: Theme.diffRemovedBg
            border.color: Theme.error
            border.width: 1

            RowLayout {
                id: errorBannerRow
                anchors.fill: parent
                anchors.leftMargin: Theme.spacingLarge
                anchors.rightMargin: Theme.spacing
                spacing: Theme.spacing

                Rectangle {
                    Layout.preferredWidth: Theme.spacing
                    Layout.preferredHeight: Theme.spacing
                    radius: width / 2
                    color: Theme.error
                }

                GladLabel {
                    Layout.fillWidth: true
                    text: Controller.errorMessage
                    font: Theme.bodySmall
                    color: Theme.error
                    elide: Text.ElideRight
                    wrapMode: Text.NoWrap
                }

                ToolButton {
                    implicitWidth: Theme.controlHeight
                    implicitHeight: Theme.controlHeight
                    onClicked: root.errorDismissed = true
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Dismiss")

                    contentItem: Item {
                        Icon {
                            anchors.centerIn: parent
                            name: "x"
                            size: Theme.iconSizeMedium
                            color: Theme.error
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.controlHeight + Theme.spacing
            color: Theme.surface

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                height: 1
                color: Theme.divider
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.spacingLarge
                anchors.rightMargin: Theme.spacingLarge
                spacing: Theme.spacing

                MouseArea {
                    Layout.preferredWidth: Math.min(badgeRow.implicitWidth, 320)
                    Layout.minimumWidth: 0
                    Layout.maximumWidth: 320
                    Layout.preferredHeight: Theme.controlHeight
                    clip: true
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.openLogRequested()

                    RowLayout {
                        id: badgeRow
                        anchors.fill: parent
                        spacing: Theme.spacingSmall

                        Rectangle {
                            Layout.preferredWidth: 10
                            Layout.preferredHeight: 10
                            radius: 5
                            color: root.dotColor(Runtime.state)
                            border.color: Theme.border
                            border.width: 1
                        }

                        GladLabel {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            text: root.stateText()
                            font: Theme.caption
                            color: root.isManaged && Runtime.state === Runtime.Failed
                                   ? Theme.error : Theme.textSecondary
                            wrapMode: Text.NoWrap
                            elide: Text.ElideRight
                        }
                    }
                }

                GladLabel {
                    visible: Controller.activeModelTitle.length > 0
                    Layout.minimumWidth: 0
                    Layout.maximumWidth: 220
                    text: "· " + Controller.activeModelTitle
                    font: Theme.caption
                    color: Theme.textMuted
                    wrapMode: Text.NoWrap
                    elide: Text.ElideRight
                }

                GladLabel {
                    visible: root.isManaged && root.vramLabel.length > 0
                    Layout.minimumWidth: 0
                    Layout.maximumWidth: 140
                    text: "· " + qsTr("VRAM %1").arg(root.vramLabel)
                    font: Theme.caption
                    color: Theme.textMuted
                    wrapMode: Text.NoWrap
                    elide: Text.ElideRight
                }

                Item { Layout.fillWidth: true }

                GladButton {
                    visible: root.isManaged
                    Layout.minimumWidth: implicitWidth
                    font: Theme.buttonSmall
                    text: root.serverActive ? qsTr("Stop server") : qsTr("Start server")
                    enabled: !Runtime.lockedOut
                             && (root.serverActive
                                 || (Runtime.configValid && Runtime.state !== Runtime.Stopping))
                    onClicked: {
                        if (root.serverActive)
                            Runtime.stopServer()
                        else
                            Runtime.startServer()
                    }
                }

                GladButton {
                    visible: root.isManaged && Runtime.state === Runtime.Ready
                    Layout.minimumWidth: implicitWidth
                    font: Theme.buttonSmall
                    subtle: true
                    text: qsTr("Restart")
                    enabled: !Runtime.lockedOut
                    onClicked: Runtime.restartServer()
                }

                GladButton {
                    Layout.minimumWidth: implicitWidth
                    font: Theme.buttonSmall
                    subtle: true
                    text: qsTr("Server Log")
                    onClicked: root.openLogRequested()
                }
            }
        }
    }
}
