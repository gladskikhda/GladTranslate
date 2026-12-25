pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

import GladTranslate

ComboBox {
    id: control
    implicitHeight: Theme.controlHeight
    font.pixelSize: Theme.bodySize

    padding: 0
    leftPadding: Theme.spacing
    rightPadding: Theme.spacing + Theme.iconSizeSmall + 2

    background: Rectangle {
        implicitWidth: 120
        radius: Theme.controlRadius
        color: control.down ? Theme.selected
                            : (control.hovered ? Theme.surfaceSunken : Theme.surfaceAlt)
        border.color: control.visualFocus ? Theme.cardAccent : Theme.border
        border.width: 1
    }

    contentItem: Text {
        text: control.displayText
        font: control.font
        color: control.enabled ? Theme.textPrimary : Theme.textMuted
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: Icon {
        x: control.width - width - Theme.spacing
        y: (control.height - height) / 2
        name: "chevron-down"
        size: Theme.iconSizeSmall
        color: control.enabled ? Theme.textSecondary : Theme.textMuted
    }

    delegate: ItemDelegate {
        id: entry

        required property int index
        font: Theme.button
        width: ListView.view ? ListView.view.width : control.width
        implicitHeight: Theme.controlHeight
        padding: 0
        leftPadding: Theme.spacing
        rightPadding: Theme.spacing

        text: control.textAt(index)
        highlighted: control.highlightedIndex === index
        hoverEnabled: control.hoverEnabled

        background: Rectangle {
            color: entry.highlighted ? Theme.selected
                                     : (entry.hovered ? Theme.surfaceSunken : "transparent")
        }

        contentItem: Text {
            text: entry.text
            font: entry.font
            color: Theme.textPrimary
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
    }

    popup: Popup {
        y: control.height + 2
        width: control.width
        height: Math.min(contentItem.implicitHeight + padding * 2,
                         Overlay.overlay ? Overlay.overlay.height - topMargin - bottomMargin : 300)
        topMargin: 6
        bottomMargin: 6
        padding: 4
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.delegateModel
            currentIndex: control.highlightedIndex
            highlightMoveDuration: 0

            ScrollIndicator.vertical: ScrollIndicator {}
        }

        background: Rectangle {
            radius: Theme.controlRadius
            color: Theme.surfaceAlt
            border.color: Theme.border
            border.width: 1
        }
    }
}
