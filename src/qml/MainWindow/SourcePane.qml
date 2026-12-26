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

    function indexOfCode(items, code) {
        for (let i = 0; i < items.length; ++i) {
            if (items[i].code === code)
                return i
        }
        return 0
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

                LLOLabel {
                    text: qsTr("From:")
                    font: Theme.bodySmall
                    color: Theme.textMuted
                }

                LLOComboBox {
                    id: sourceLangCombo
                    Layout.preferredWidth: 145
                    Layout.minimumWidth: 100
                    model: Controller.sourceLanguages
                    textRole: "label"
                    valueRole: "code"
                    enabled: Controller.sourceLanguages.length > 1 && !Controller.busy
                    function syncIndex() {
                        currentIndex = root.indexOfCode(Controller.sourceLanguages, Controller.sourceLang)
                    }
                    Component.onCompleted: syncIndex()
                    onModelChanged: syncIndex()
                    onActivated: (index) => {
                        if (index >= 0 && index < Controller.sourceLanguages.length)
                            Controller.sourceLang = Controller.sourceLanguages[index].code
                    }
                }

                Connections {
                    target: Controller
                    function onSourceLangChanged() { sourceLangCombo.syncIndex() }
                    function onModelCapabilitiesChanged() { sourceLangCombo.syncIndex() }
                }

                Item { Layout.fillWidth: true }

                IconToolButton {
                    iconName: "clipboard-copy"
                    text: root.width >= 560 ? qsTr("Paste") : ""
                    enabled: !Controller.busy
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Paste from clipboard")
                    onClicked: Controller.pasteSource()
                }

                IconToolButton {
                    iconName: "trash-2"
                    text: root.width >= 560 ? qsTr("Clear") : ""
                    enabled: !Controller.busy && Controller.sourceText.length > 0
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Clear source text")
                    onClicked: Controller.clearSource()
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
                    id: sourceEditor
                    placeholderText: qsTr("Paste or type text, or drop a .txt / .md file here…")
                    textFormat: TextEdit.PlainText
                    wrapMode: TextEdit.Wrap
                    selectByMouse: true
                    font: Theme.body
                    color: Theme.textPrimary
                    placeholderTextColor: Theme.textMuted
                    padding: Theme.spacingMedium
                    readOnly: Controller.busy
                    Component.onCompleted: text = Controller.sourceText
                    onTextChanged: {
                        if (Controller.sourceText !== text)
                            Controller.sourceText = text
                    }

                    Connections {
                        target: Controller
                        function onSourceTextChanged() {
                            if (sourceEditor.text !== Controller.sourceText)
                                sourceEditor.text = Controller.sourceText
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
                    text: Controller.sourceText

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

                LLOLabel {
                    text: Controller.sourceFileName.length > 0
                          ? Controller.sourceFileName
                          : qsTr("Untitled")
                    font: Theme.caption
                    color: Theme.textMuted
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                LLOLabel {
                    text: qsTr("%1 chars · ~%2 tokens")
                          .arg(Controller.sourceCharCount)
                          .arg(Controller.sourceEstimatedTokens)
                    font: Theme.caption
                    color: Theme.textMuted
                }
            }
        }
    }
}
