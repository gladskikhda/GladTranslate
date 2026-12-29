pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate

ToolButton {
    id: root

    property string iconName: ""
    property int iconSize: Theme.iconSizeMedium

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
                width: root.iconSize
                height: root.iconSize
                implicitWidth: width
                implicitHeight: height

                Icon {
                    anchors.centerIn: parent
                    name: root.iconName
                    size: root.iconSize
                    visible: root.iconName.length > 0
                    color: root.enabled ? Theme.textPrimary : Theme.textMuted
                }
            }

            Text {
                visible: root.text.length > 0
                anchors.verticalCenter: parent.verticalCenter
                text: root.text
                textFormat: Text.PlainText
                font: root.font
                color: root.enabled ? Theme.textPrimary : Theme.textMuted
            }
        }
    }
}
