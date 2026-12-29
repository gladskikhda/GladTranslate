pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate
import "../Common"

Item {
    id: root

    implicitWidth: menuButton.implicitWidth
    implicitHeight: menuButton.implicitHeight

    FontMetrics {
        id: metrics
        font: Theme.body
    }

    // Track catalog and installed-build changes so Q_INVOKABLE release lookups stay reactive.
    readonly property string catalogRevision: RuntimeInstaller.checkedAtLabel + "|" + RuntimeInstaller.candidateTag + "|" + RuntimeInstaller.releaseCount

    readonly property int listWidth: {
        const _rev = root.catalogRevision
        let widest = 0
        for (let i = 0; i < RuntimeInstaller.releaseCount; ++i) {
            widest = Math.max(widest,
                              metrics.advanceWidth(RuntimeInstaller.releaseTag(i))
                              + metrics.advanceWidth(RuntimeInstaller.releaseDate(i))
                              + metrics.advanceWidth(qsTr("· active")))
        }
        return widest + 3 * Theme.spacingSmall + 2 * Theme.spacing
    }

    function open() {
        if (!versionMenu.parent)
            return
        const margin = Theme.spacing
        const anchor = menuButton.mapToItem(versionMenu.parent, 0, menuButton.height + 2)
        versionMenu.x = Math.max(margin,
                                 Math.min(anchor.x, versionMenu.parent.width - versionMenu.width - margin))
        versionMenu.y = anchor.y + versionMenu.height + margin < versionMenu.parent.height
                ? anchor.y
                : Math.max(margin, menuButton.mapToItem(versionMenu.parent, 0, -versionMenu.height - 2).y)
        versionMenu.open()
    }

    LLOButton {
        id: menuButton
        anchors.fill: parent
        implicitWidth: 26
        text: ""
        subtle: true
        enabled: !RuntimeInstaller.busy
        onClicked: root.open()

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

    Popup {
        id: versionMenu
        parent: Overlay.overlay
        padding: 2
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        width: Math.max(240, root.listWidth)

        background: Rectangle {
            color: Theme.surface
            border.color: Theme.border
            border.width: 1
            radius: Theme.controlRadius
        }

        contentItem: Column {
            id: versionMenuContent
            spacing: 0

            Repeater {
                model: RuntimeInstaller.releaseCount
                delegate: MenuItem {
                    id: releaseItem
                    required property int index

                    width: versionMenuContent.width
                    height: Theme.controlHeight
                    text: ""
                    onTriggered: {
                        versionMenu.close()
                        RuntimeInstaller.selectedRelease = releaseItem.index
                    }

                    contentItem: RowLayout {
                        spacing: Theme.spacingSmall

                        LLOLabel {
                            font.pixelSize: Theme.bodySize
                            color: Theme.textPrimary
                            text: root.catalogRevision.length >= 0 ? RuntimeInstaller.releaseTag(releaseItem.index) : ""
                        }
                        Item { Layout.fillWidth: true }
                        LLOLabel {
                            font.pixelSize: Theme.bodySize
                            color: Theme.textMuted
                            text: root.catalogRevision.length >= 0 ? RuntimeInstaller.releaseDate(releaseItem.index) : ""
                        }
                        LLOLabel {
                            visible: RuntimeInstaller.installedBuild.length > 0 && root.catalogRevision.length >= 0
                                     && RuntimeInstaller.releaseIsActive(releaseItem.index)
                            font.pixelSize: Theme.bodySize
                            color: Theme.success
                            text: qsTr("· active")
                        }
                    }
                }
            }
        }
    }
}
