pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate

ToolButton {
    id: iconButton

    property string iconName: ""
    property int iconSize: Theme.iconSizeMedium
    property bool highlight: false
    property bool stopMode: false

    font: Theme.button
    implicitHeight: Theme.controlHeight
    implicitWidth: leftPadding + rightPadding + contentItem.implicitWidth
    leftPadding: 5
    rightPadding: 5
    Layout.minimumWidth: implicitWidth

    contentItem: Item {
        implicitWidth: contentRow.implicitWidth
        implicitHeight: contentRow.implicitHeight

        Row {
            id: contentRow
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.spacingSmall

            Item {
                id: iconSlot
                width: iconButton.iconSize
                height: iconButton.iconSize
                implicitWidth: width
                implicitHeight: height

                Icon {
                    anchors.centerIn: parent
                    name: iconButton.iconName
                    size: iconButton.iconSize
                    visible: iconButton.iconName.length > 0 && !iconButton.stopMode
                    color: iconButton.highlight ? Theme.accentAttention
                          : (iconButton.enabled ? Theme.textPrimary : Theme.textMuted)
                }

                Item {
                    anchors.fill: parent
                    visible: iconButton.stopMode

                    Icon {
                        id: stopRing
                        anchors.centerIn: parent
                        name: "loader-circle"
                        size: Theme.iconSizeIndicator
                        color: Theme.textSecondary

                        RotationAnimation on rotation {
                            from: 0
                            to: 360
                            duration: 900
                            loops: Animation.Infinite
                            running: iconButton.stopMode
                        }
                    }

                    Icon {
                        anchors.centerIn: stopRing
                        name: "square"
                        // Even size prevents half-pixel offset inside the ring.
                        size: Math.floor(stopRing.width * 5 / 16) * 2
                        color: Theme.textPrimary
                    }
                }
            }

            Text {
                visible: iconButton.text.length > 0
                anchors.verticalCenter: parent.verticalCenter
                text: iconButton.text
                font: iconButton.font
                color: iconButton.highlight ? Theme.accentAttention
                      : (iconButton.enabled ? Theme.textPrimary : Theme.textMuted)
            }
        }
    }
}
