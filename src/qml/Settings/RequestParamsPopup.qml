pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate
import "../Common"

Popup {
    id: popup

    property string profileId: ""
    property string profileTitle: ""

    signal edited()

    function openForProfile(id, title) {
        popup.profileId = id
        popup.profileTitle = title
        popup.open()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    modal: true
    width: 620
    height: Math.max(300, Math.min(500,
                                   requestTab.contentHeight + popupTitle.implicitHeight
                                   + Theme.spacing * 4))
    padding: Theme.spacing
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        color: Theme.surface
        border.color: Theme.border
        border.width: 1
        radius: Theme.controlRadius
    }

    onAboutToShow: requestTab.loadValues()
    onAboutToHide: popup.forceActiveFocus()

    contentItem: ColumnLayout {
        spacing: Theme.spacingSmall

        RowLayout {
            id: popupTitle
            Layout.fillWidth: true
            spacing: Theme.spacingSmall

            LLOLabel {
                Layout.fillWidth: true
                font.pixelSize: Theme.bodySize
                font.bold: true
                color: Theme.textPrimary
                wrapMode: Text.NoWrap
                elide: Text.ElideRight
                text: popup.profileTitle.length > 0
                      ? qsTr("Request parameters — %1").arg(popup.profileTitle)
                      : qsTr("Request parameters")
            }

            ToolButton {
                id: popupCloseButton

                implicitWidth: leftPadding + rightPadding + contentItem.implicitWidth
                implicitHeight: Math.max(Theme.controlHeight, topPadding + bottomPadding + contentItem.implicitHeight)
                onClicked: {
                    popupCloseButton.forceActiveFocus()
                    popup.close()
                }
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Close")

                contentItem: Item {
                    implicitWidth: closeIcon.size
                    implicitHeight: closeIcon.size

                    Icon {
                        id: closeIcon
                        anchors.centerIn: parent
                        name: "x"
                        size: Theme.iconSizeMedium
                        color: Theme.textSecondary
                    }
                }
            }
        }

        RequestTab {
            id: requestTab
            Layout.fillWidth: true
            Layout.fillHeight: true
            profileId: popup.profileId
            onEdited: popup.edited()
        }
    }
}
