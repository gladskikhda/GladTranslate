pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate

Item {
    id: root

    required property var model

    implicitHeight: contentLayout.implicitHeight

    property real nameWidth: 0.24
    property real valueWidth: 0.24
    property string valuePlaceholder: qsTr("value")

    property var setValue: null

    ColumnLayout {
        id: contentLayout
        anchors.fill: parent
        spacing: Theme.spacingSmall

        Item {
            id: headerRow
            Layout.fillWidth: true
            implicitHeight: Math.max(headerName.implicitHeight, headerValue.implicitHeight, headerDesc.implicitHeight)

            LLOLabel {
                id: headerName
                anchors.left: parent.left
                width: headerRow.width * root.nameWidth
                elide: Text.ElideRight
                wrapMode: Text.NoWrap
                font.pixelSize: Theme.footnoteSize
                color: Theme.textMuted
                text: qsTr("Parameter")
            }
            LLOLabel {
                id: headerValue
                anchors.left: parent.left
                anchors.leftMargin: headerRow.width * root.nameWidth + Theme.spacing
                width: headerRow.width * root.valueWidth
                elide: Text.ElideRight
                wrapMode: Text.NoWrap
                font.pixelSize: Theme.footnoteSize
                color: Theme.textMuted
                text: qsTr("Value")
            }
            LLOLabel {
                id: headerDesc
                anchors.left: headerValue.right
                anchors.leftMargin: Theme.spacing
                anchors.right: parent.right
                elide: Text.ElideRight
                wrapMode: Text.NoWrap
                font.pixelSize: Theme.footnoteSize
                color: Theme.textMuted
                text: qsTr("Description")
            }
        }

        ListView {
            id: paramsList
            Layout.fillWidth: true
            Layout.fillHeight: true
            implicitHeight: Math.min(contentHeight, 440)
            clip: true
            spacing: Theme.spacing
            model: root.model
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            delegate: Item {
                id: paramRow

                required property int index
                required property var model

                readonly property var choices: model.choices || []
                readonly property int choiceIndex: model.choiceIndex !== undefined ? model.choiceIndex : -1

                width: paramsList.width
                implicitHeight: Math.max(Theme.controlHeight,
                                         descriptionLabel.implicitHeight)

                onChoiceIndexChanged: {
                    if (paramRow.choices.length > 0 && choiceBox.currentIndex !== paramRow.choiceIndex)
                        choiceBox.currentIndex = paramRow.choiceIndex
                }

                LLOLabel {
                    id: nameLabel
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    width: paramRow.width * root.nameWidth
                    elide: Text.ElideRight
                    wrapMode: Text.NoWrap
                    font.pixelSize: Theme.bodySmallSize
                    color: Theme.textPrimary
                    text: paramRow.model.name
                }

                Item {
                    id: valueColumn
                    anchors.left: nameLabel.right
                    anchors.leftMargin: Theme.spacing
                    anchors.verticalCenter: parent.verticalCenter
                    width: paramRow.width * root.valueWidth
                    height: Theme.controlHeight

                    TextField {
                        id: valueField
                        anchors.fill: parent
                        implicitHeight: Theme.controlHeight
                        font.pixelSize: Theme.bodySmallSize
                        selectByMouse: true
                        placeholderText: root.valuePlaceholder
                        text: paramRow.model.valueText
                        visible: paramRow.choices.length === 0

                        onEditingFinished: {
                            if (text !== paramRow.model.valueText && root.setValue)
                                root.setValue(paramRow.index, text)
                            // Re-establish binding unconditionally so canonical formatting and future model updates flow back.
                            text = Qt.binding(() => paramRow.model.valueText)
                        }
                    }

                    LLOComboBox {
                        id: choiceBox
                        anchors.fill: parent
                        visible: paramRow.choices.length > 0
                        model: paramRow.choices
                        textRole: "label"
                        valueRole: "value"

                        Component.onCompleted: {
                            if (paramRow.choices.length > 0)
                                currentIndex = paramRow.choiceIndex
                        }
                        onModelChanged: {
                            if (paramRow.choices.length > 0)
                                currentIndex = paramRow.choiceIndex
                        }
                        onActivated: (index) => {
                            const choice = paramRow.choices[index]
                            if (choice && root.setValue && !root.setValue(paramRow.index, choice.value))
                                choiceBox.currentIndex = paramRow.choiceIndex
                        }
                    }
                }

                LLOLabel {
                    id: descriptionLabel
                    anchors.left: valueColumn.right
                    anchors.leftMargin: Theme.spacing
                    anchors.right: parent.right
                    anchors.rightMargin: Theme.spacing
                    anchors.verticalCenter: parent.verticalCenter
                    font.pixelSize: Theme.footnoteSize
                    color: Theme.textMuted
                    text: paramRow.model.description
                }
            }
        }
    }
}
