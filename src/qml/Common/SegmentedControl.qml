pragma ComponentBehavior: Bound

import QtQuick

import GladTranslate

Rectangle {
    id: root

    property var options: []
    property int currentIndex: 0

    signal activated(int index)

    readonly property int optionIconSize: Theme.iconSizeControl
    readonly property int optionPadding: 10

    implicitWidth: row.implicitWidth + 4
    implicitHeight: 24
    radius: Theme.controlRadius
    color: Theme.surfaceAlt
    border.color: Theme.divider
    border.width: 1

    function move(delta) {
        const count = root.options.length
        if (count === 0)
            return
        let index = root.currentIndex
        for (let i = 0; i < count; ++i) {
            index = (index + delta + count) % count
            if (root.options[index].enabled !== false)
                break
        }
        root.activated(index)
    }

    Row {
        id: row
        x: 2
        anchors.verticalCenter: parent.verticalCenter
        spacing: Theme.spacingTiny

        Repeater {
            model: root.options

            delegate: Item {
                id: segment

                required property var modelData
                required property int index

                readonly property bool selected: segment.index === root.currentIndex
                readonly property string label: segment.modelData.label
                readonly property string icon: segment.modelData.icon !== undefined
                                              ? segment.modelData.icon : ""
                readonly property bool available: segment.modelData.enabled !== undefined
                                                  ? segment.modelData.enabled : true

                width: content.width + root.optionPadding * 2
                height: root.height - 4
                activeFocusOnTab: true

                Accessible.role: Accessible.RadioButton
                Accessible.name: segment.label
                Accessible.checked: segment.selected

                Rectangle {
                    anchors.fill: parent
                    radius: Theme.controlRadius - 1
                    color: segment.selected ? Theme.selected
                                            : (segment.available && segmentHover.hovered
                                               ? Theme.selected : "transparent")
                    border.color: segment.selected ? Theme.border : "transparent"
                    border.width: 1
                }

                Item {
                    id: content
                    anchors.centerIn: parent
                    width: (segment.icon !== "" ? root.optionIconSize + Theme.spacingSmall : 0)
                           + segmentLabel.implicitWidth
                    height: Math.max(root.optionIconSize, segmentLabel.implicitHeight)

                    Icon {
                        visible: segment.icon !== ""
                        name: segment.icon
                        size: root.optionIconSize
                        color: segment.available ? Theme.textPrimary : Theme.textMuted
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        Accessible.ignored: true
                    }

                    Text {
                        id: segmentLabel
                        text: segment.label
                        textFormat: Text.PlainText
                        font: Theme.body
                        color: segment.available ? Theme.textPrimary : Theme.textMuted
                        anchors.left: parent.left
                        anchors.leftMargin: segment.icon !== ""
                                            ? root.optionIconSize + Theme.spacingSmall : 0
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                HoverHandler {
                    id: segmentHover
                    enabled: segment.available
                    cursorShape: Qt.PointingHandCursor
                }

                TapHandler {
                    enabled: segment.available
                    onTapped: root.activated(segment.index)
                }

                Keys.onLeftPressed: root.move(-1)
                Keys.onRightPressed: root.move(1)
                Keys.onSpacePressed: if (segment.available) root.activated(segment.index)
                Keys.onReturnPressed: if (segment.available) root.activated(segment.index)
            }
        }
    }
}
