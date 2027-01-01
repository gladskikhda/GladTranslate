pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate

import GladUI
ListView {
    id: root

    property int rowHeight: 46
    property int maxVisibleRows: 3
    property bool scrollable: true

    signal actionError(string message)

    function fmtBytes(bytes) {
        if (bytes <= 0) return ""
        if (bytes >= 1073741824) return (bytes / 1073741824).toFixed(1) + " GiB"
        if (bytes >= 1048576) return (bytes / 1048576).toFixed(1) + " MiB"
        return (bytes / 1024).toFixed(1) + " KiB"
    }

    property int activeRowIndex: -1
    property string activeRowTag: ""
    property string activeRowBuild: ""
    property bool activeRowBinaryFound: false
    property bool activeRowActive: false

    function clearActiveRow() {
        root.activeRowIndex = -1
        root.activeRowTag = ""
        root.activeRowBuild = ""
        root.activeRowBinaryFound = false
        root.activeRowActive = false
    }

    function showPopup(popup, button) {
        if (!popup.parent)
            return
        const margin = Theme.spacing
        const anchor = button.mapToItem(popup.parent, 0, button.height + 2)
        popup.x = Math.max(margin,
                           Math.min(anchor.x, popup.parent.width - popup.width - margin))
        popup.y = anchor.y + popup.height + margin < popup.parent.height
                ? anchor.y
                : Math.max(margin, button.mapToItem(popup.parent, 0, -popup.height - 2).y)
        popup.open()
    }

    function openRowMenu(rowIndex, tag, build, binaryFound, active, button) {
        root.activeRowIndex = rowIndex
        root.activeRowTag = tag
        root.activeRowBuild = build
        root.activeRowBinaryFound = binaryFound
        root.activeRowActive = active
        rowMenu.measureLabels()
        showPopup(rowMenu, button)
    }

    Connections {
        target: RuntimeInstaller.installedBuilds
        function onModelReset() {
            rowMenu.close()
            root.clearActiveRow()
        }
    }

    FontMetrics {
        id: metrics
        font: Theme.bodySmall
    }

    readonly property int sizeColumn: Math.ceil(metrics.advanceWidth("1023.9 GiB"))
                                     + Theme.spacingSmall
    readonly property int actionColumn: Math.ceil(Math.max(metrics.advanceWidth(qsTr("Active")),
                                                           metrics.advanceWidth(qsTr("Activate"))))
                                       + 2 * Theme.spacingLarge

    visible: count > 0
    clip: true
    implicitHeight: count <= 0
                    ? 0
                    : (maxVisibleRows > 0 ? Math.min(count, maxVisibleRows) : count) * rowHeight
    model: RuntimeInstaller.installedBuilds
    interactive: root.scrollable
    ScrollBar.vertical: ScrollBar { policy: root.scrollable ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }

    delegate: Rectangle {
        id: buildRow
        required property int index
        required property string tag
        required property string build
        required property string backendDisplay
        required property string serverPath
        required property bool binaryFound
        required property bool active
        required property string displayBuild
        required property double sizeBytes

        width: root.width
        height: root.rowHeight
        color: active ? Theme.surfaceSunken : "transparent"
        border.color: active ? Theme.accent : "transparent"
        border.width: active ? 1 : 0
        radius: Theme.radius

        Item {
            anchors.fill: parent
            anchors.leftMargin: Theme.spacing
            anchors.rightMargin: Theme.spacing

            ColumnLayout {
                anchors.left: parent.left
                anchors.right: controls.left
                anchors.verticalCenter: parent.verticalCenter
                spacing: Theme.spacingTiny

                GladLabel {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    wrapMode: Text.NoWrap
                    font.pixelSize: Theme.bodySmallSize
                    color: Theme.textPrimary
                    text: buildRow.displayBuild.length ? buildRow.displayBuild : buildRow.tag
                }
                GladLabel {
                    Layout.fillWidth: true
                    elide: Text.ElideMiddle
                    wrapMode: Text.NoWrap
                    font.pixelSize: Theme.bodySmallSize
                    color: Theme.textMuted
                    text: buildRow.binaryFound
                          ? (buildRow.backendDisplay.length
                             ? buildRow.backendDisplay
                             : buildRow.tag)
                          : qsTr("%1 — binary missing").arg(buildRow.tag)
                }
            }

            RowLayout {
                id: controls
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: Theme.spacingSmall

                GladLabel {
                    Layout.preferredWidth: root.sizeColumn
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideRight
                    wrapMode: Text.NoWrap
                    font.pixelSize: Theme.bodySmallSize
                    color: Theme.textMuted
                    text: root.fmtBytes(buildRow.sizeBytes)
                }

                GladButton {
                    Layout.minimumWidth: root.actionColumn
                    text: buildRow.active ? qsTr("Active") : qsTr("Activate")
                    font: Theme.buttonSmall
                    enabled: !buildRow.active && !RuntimeInstaller.busy
                             && Runtime.state !== Runtime.Starting && buildRow.binaryFound
                    onClicked: {
                        if (Runtime.state === Runtime.Ready)
                            Runtime.stopServer()
                        const err = RuntimeInstaller.activateBuild(buildRow.index)
                        if (err.length)
                            root.actionError(err)
                    }
                }

                GladButton {
                    id: menuButton
                    implicitWidth: 26
                    text: ""
                    subtle: true
                    enabled: !RuntimeInstaller.busy
                    onClicked: root.openRowMenu(buildRow.index, buildRow.tag, buildRow.build,
                                                buildRow.binaryFound, buildRow.active, menuButton)

                    Column {
                        anchors.centerIn: parent
                        spacing: Theme.spacingTiny
                        Repeater {
                            model: 3
                            delegate: Rectangle {
                                width: 2.5
                                height: 2.5
                                radius: 1.25
                                color: !menuButton.enabled ? Theme.textMuted
                                     : menuButton.hovered ? Theme.textPrimary : Theme.textSecondary
                            }
                        }
                    }
                }
            }
        }
    }

    Popup {
        id: rowMenu
        parent: Overlay.overlay
        padding: 2
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        property real labelColumn: 0

        onClosed: root.clearActiveRow()

        function measureLabels() {
            let w = 0
            for (const label of [qsTr("Open folder"), qsTr("Delete build")]) {
                w = Math.max(w, metrics.advanceWidth(label))
            }
            labelColumn = w
        }

        width: labelColumn + 2 * Theme.spacing + 2 * padding

        background: Rectangle {
            color: Theme.surface
            border.color: Theme.border
            border.width: 1
            radius: Theme.controlRadius
        }

        contentItem: Column {
            spacing: 0

            MenuItem {
                id: openFolderItem
                width: rowMenu.availableWidth
                height: Theme.controlHeight
                text: ""
                enabled: root.activeRowIndex >= 0 && root.activeRowBinaryFound
                onTriggered: {
                    const idx = root.activeRowIndex
                    rowMenu.close()
                    if (idx < 0)
                        return
                    const err = RuntimeInstaller.openBuildFolder(idx)
                    if (err.length)
                        root.actionError(err)
                }

                GladLabel {
                    anchors.left: parent.left
                    anchors.leftMargin: Theme.spacing
                    anchors.verticalCenter: parent.verticalCenter
                    wrapMode: Text.NoWrap
                    font.pixelSize: Theme.bodySize
                    color: openFolderItem.enabled ? Theme.textPrimary : Theme.textMuted
                    text: qsTr("Open folder")
                }
            }
            MenuItem {
                id: deleteBuildItem
                width: rowMenu.availableWidth
                height: Theme.controlHeight
                text: ""
                enabled: root.activeRowTag.length > 0 && !root.activeRowActive && !RuntimeInstaller.busy
                onTriggered: {
                    const tag = root.activeRowTag
                    const build = root.activeRowBuild
                    rowMenu.close()
                    if (!tag.length)
                        return
                    deleteBuildDialog.pendingTag = tag
                    deleteBuildDialog.pendingLabel = build.length ? build : tag
                    deleteBuildDialog.open()
                }

                GladLabel {
                    anchors.left: parent.left
                    anchors.leftMargin: Theme.spacing
                    anchors.verticalCenter: parent.verticalCenter
                    wrapMode: Text.NoWrap
                    font.pixelSize: Theme.bodySize
                    color: deleteBuildItem.enabled ? Theme.textPrimary : Theme.textMuted
                    text: qsTr("Delete build")
                }
            }
        }
    }

    Dialog {
        id: deleteBuildDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        width: 380
        title: qsTr("Delete build")

        property string pendingTag: ""
        property string pendingLabel: ""

        contentItem: GladLabel {
            width: deleteBuildDialog.availableWidth
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.bodySmallSize
            color: Theme.textSecondary
            text: qsTr("%1 will be deleted from disk.").arg(deleteBuildDialog.pendingLabel)
        }

        footer: DialogButtons {
            cancelText: qsTr("Cancel")
            acceptText: qsTr("Delete")
            onRejected: deleteBuildDialog.close()
            onAccepted: {
                const err = RuntimeInstaller.removeBuild(deleteBuildDialog.pendingTag)
                deleteBuildDialog.close()
                if (err.length)
                    root.actionError(err)
            }
        }
    }
}
