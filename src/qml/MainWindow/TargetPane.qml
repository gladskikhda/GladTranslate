pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate

import "../Common"

Rectangle {
    id: root
    color: Theme.surfaceAlt

    property int viewMode: 0 // 0 = Text (MD), 1 = Preview
    signal saveRequested()

    function indexOfCode(items, code) {
        for (let i = 0; i < items.length; ++i) {
            if (items[i].code === code)
                return i
        }
        return 0
    }

    function formatElapsed(ms) {
        const secs = (ms / 1000.0).toFixed(1)
        return qsTr("%1 s").arg(secs)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.panelMenuHeight
            color: Theme.panelHeaderBg

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.spacing
                anchors.rightMargin: Theme.spacing
                spacing: Theme.spacingSmall

                LLOButton {
                    visible: Controller.canSwapLanguages
                    subtle: true
                    text: "⇄"
                    enabled: !Controller.busy
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Swap languages")
                    onClicked: Controller.swapLanguages()
                }

                LLOLabel {
                    text: qsTr("To:")
                    font: Theme.bodySmall
                    color: Theme.textMuted
                }

                LLOComboBox {
                    id: targetLangCombo
                    Layout.preferredWidth: 145
                    Layout.minimumWidth: 100
                    model: Controller.targetLanguages
                    textRole: "label"
                    valueRole: "code"
                    enabled: Controller.targetLanguages.length > 0 && !Controller.busy
                    function syncIndex() {
                        currentIndex = root.indexOfCode(Controller.targetLanguages, Controller.targetLang)
                    }
                    Component.onCompleted: syncIndex()
                    onModelChanged: syncIndex()
                    onActivated: (index) => {
                        if (index >= 0 && index < Controller.targetLanguages.length)
                            Controller.targetLang = Controller.targetLanguages[index].code
                    }
                }

                Connections {
                    target: Controller
                    function onTargetLangChanged() { targetLangCombo.syncIndex() }
                    function onModelCapabilitiesChanged() { targetLangCombo.syncIndex() }
                }

                Item { Layout.fillWidth: true }

                IconToolButton {
                    iconName: "clipboard-copy"
                    text: root.width >= 660 ? qsTr("Copy") : ""
                    enabled: Controller.targetText.length > 0
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Copy translation to clipboard")
                    onClicked: Controller.copyTranslation()
                }

                IconToolButton {
                    iconName: "upload"
                    text: root.width >= 660 ? qsTr("Save") : ""
                    enabled: Controller.targetText.length > 0 && !Controller.busy
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Save translation to a file")
                    onClicked: root.saveRequested()
                }

                SegmentedControl {
                    currentIndex: root.viewMode
                    options: [
                        { label: qsTr("Text (MD)") },
                        { label: qsTr("Preview") }
                    ]
                    onActivated: (index) => root.viewMode = index
                }
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: Theme.divider
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ScrollView {
                anchors.fill: parent
                visible: root.viewMode === 0
                clip: true

                TextArea {
                    id: targetEditor
                    placeholderText: qsTr("Translation will appear here…")
                    textFormat: TextEdit.PlainText
                    wrapMode: TextEdit.Wrap
                    selectByMouse: true
                    font: Theme.body
                    color: Theme.textPrimary
                    placeholderTextColor: Theme.textMuted
                    padding: Theme.spacingMedium
                    readOnly: Controller.busy
                    Component.onCompleted: text = Controller.targetText
                    onTextChanged: {
                        if (!Controller.busy && Controller.targetText !== text)
                            Controller.targetText = text
                    }

                    Connections {
                        target: Controller
                        function onTargetTextChanged() {
                            if (targetEditor.text !== Controller.targetText)
                                targetEditor.text = Controller.targetText
                        }
                    }

                    background: Rectangle {
                        color: Theme.surfaceAlt
                    }
                }
            }

            ScrollView {
                anchors.fill: parent
                visible: root.viewMode === 1
                clip: true

                TextArea {
                    readOnly: true
                    textFormat: TextEdit.MarkdownText
                    wrapMode: TextEdit.Wrap
                    selectByMouse: true
                    font: Theme.body
                    color: Theme.textPrimary
                    padding: Theme.spacingMedium
                    text: Controller.targetText

                    background: Rectangle {
                        color: Theme.surfaceAlt
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.controlHeight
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
                anchors.leftMargin: Theme.spacingMedium
                anchors.rightMargin: Theme.spacingMedium
                spacing: Theme.spacingMedium

                BusyIndicator {
                    running: Controller.busy
                    visible: Controller.busy
                    Layout.preferredWidth: Theme.iconSizeMedium
                    Layout.preferredHeight: Theme.iconSizeMedium
                }

                LLOLabel {
                    text: {
                        if (Controller.totalChunks > 1 && Controller.busy)
                            return qsTr("Chunk %1 / %2").arg(Controller.currentChunk).arg(Controller.totalChunks)
                        return Controller.statusMessage
                    }
                    font: Theme.caption
                    color: Theme.textMuted
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                LLOLabel {
                    visible: Controller.elapsedMs > 0 || Controller.busy
                    text: root.formatElapsed(Controller.elapsedMs)
                    font: Theme.caption
                    color: Theme.textMuted
                }
            }
        }
    }
}
