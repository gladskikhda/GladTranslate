pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

import GladTranslate

ComboBox {
    id: control
    implicitHeight: Theme.controlHeight
    implicitWidth: Math.max(120, control.widestTextWidth + control.leftPadding + control.rightPadding)
    font.pixelSize: Theme.bodySize

    padding: 0
    leftPadding: Theme.spacing
    rightPadding: Theme.spacing * 2 + Theme.iconSizeSmall

    FontMetrics {
        id: fontMetrics
        font: control.font
    }

    function measureTextWidth(text) {
        if (!text || text.length === 0)
            return 0
        return Math.ceil(Math.max(fontMetrics.advanceWidth(text), fontMetrics.boundingRect(text).width))
    }

    readonly property real widestItemWidth: {
        // Read model, textRole, and count so the binding re-evaluates on model updates only.
        const _m = control.model
        const _r = control.textRole
        const n = control.count
        let maxW = 0
        for (let i = 0; i < n; ++i)
            maxW = Math.max(maxW, control.measureTextWidth(control.textAt(i)))
        return maxW
    }

    readonly property real widestTextWidth: {
        const w = control.count > 0 ? control.widestItemWidth : control.measureTextWidth(control.displayText)
        return w > 0 ? w + 4 : 0
    }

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
        textFormat: Text.PlainText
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
        font: control.font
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
            textFormat: Text.PlainText
            font: entry.font
            color: Theme.textPrimary
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
    }

    popup: Popup {
        y: control.height + 2
        width: Math.min(Math.max(control.width, control.implicitWidth),
                        Overlay.overlay ? Overlay.overlay.width - Theme.spacingLarge
                                        : Math.max(control.width, control.implicitWidth))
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
