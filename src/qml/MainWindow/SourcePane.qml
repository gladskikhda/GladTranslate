pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate

import GladUI
import "../Common"

Rectangle {
    id: root
    color: Theme.surfaceAlt

    property int viewMode: 0 // 0 = Text (MD), 1 = Preview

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

                GladLabel {
                    text: qsTr("From:")
                    font: Theme.bodySmall
                    color: Theme.textMuted
                }

                LanguageComboBox {
                    Layout.preferredWidth: 165
                    Layout.minimumWidth: 100
                    languages: Controller.sourceLanguages
                    currentCode: Controller.sourceLang
                    enabled: Controller.sourceLanguages.length > 1 && !Controller.busy
                    onLanguageSelected: (code) => {
                        Controller.sourceLang = code
                    }
                }

                Item { Layout.fillWidth: true }

                IconToolButton {
                    iconName: "clipboard-paste"
                    text: root.width >= 560 ? qsTr("Paste") : ""
                    enabled: !Controller.busy
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Paste from clipboard")
                    onClicked: Controller.pasteSource()
                }

                IconToolButton {
                    iconName: "trash-2"
                    text: root.width >= 560 ? qsTr("Clear") : ""
                    enabled: !Controller.busy && (Controller.sourceCharCount > 0 || Controller.hasSourceImage)
                    ToolTip.visible: hovered
                    ToolTip.text: Controller.hasSourceImage ? qsTr("Clear source image") : qsTr("Clear source text")
                    onClicked: Controller.clearSource()
                }

                SegmentedControl {
                    visible: !Controller.hasSourceImage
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
                visible: !Controller.hasSourceImage && root.viewMode === 0
                clip: true

                TextArea {
                    id: sourceEditor
                    placeholderText: Controller.visionSupported
                                     ? qsTr("Paste or type text, paste an image, or drop a .txt / .md / image file here…")
                                     : qsTr("Paste or type text, or drop a .txt / .md file here…")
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
                    Keys.onPressed: (event) => {
                        if (event.matches(StandardKey.Paste) && !Controller.busy && Controller.clipboardHasImage()) {
                            if (Controller.pasteImageFromClipboard())
                                event.accepted = true
                        }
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
                visible: !Controller.hasSourceImage && root.viewMode === 1
                clip: true

                TextArea {
                    readOnly: true
                    textFormat: TextEdit.MarkdownText
                    wrapMode: TextEdit.Wrap
                    selectByMouse: true
                    font: Theme.body
                    color: Theme.textPrimary
                    padding: Theme.spacingMedium
                    text: (!Controller.hasSourceImage && root.viewMode === 1) ? Controller.sourceText : ""

                    background: Rectangle {
                        color: Theme.surfaceAlt
                    }
                }
            }

            ColumnLayout {
                anchors.fill: parent
                visible: Controller.hasSourceImage
                spacing: 0

                Rectangle {
                    Layout.fillWidth: true
                    Layout.margins: Theme.spacing
                    Layout.preferredHeight: unsupportedBannerRow.implicitHeight + Theme.spacingSmall * 2
                    visible: Controller.imageUnsupportedByActiveModel
                    color: Theme.warningBg
                    border.color: Theme.warning
                    border.width: 1
                    radius: Theme.radius

                    RowLayout {
                        id: unsupportedBannerRow
                        anchors.fill: parent
                        anchors.margins: Theme.spacingSmall
                        anchors.leftMargin: Theme.spacing
                        anchors.rightMargin: Theme.spacing
                        spacing: Theme.spacing

                        Icon {
                            name: "info"
                            size: Theme.iconSizeMedium
                            color: Theme.warning
                        }

                        GladLabel {
                            Layout.fillWidth: true
                            text: qsTr("The active model (%1) does not support image translation. Switch to a vision-capable model or clear the image.")
                                  .arg(Controller.activeModelTitle)
                            font: Theme.bodySmall
                            color: Theme.textPrimary
                            wrapMode: Text.WordWrap
                        }
                    }
                }

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    Image {
                        anchors.fill: parent
                        anchors.margins: Theme.spacingMedium
                        source: Controller.sourceImageUrl
                        fillMode: Image.PreserveAspectFit
                        asynchronous: false
                        cache: false
                        smooth: true
                        mipmap: true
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

                GladLabel {
                    text: Controller.hasSourceImage
                          ? Controller.sourceImageLabel
                          : (Controller.sourceFileName.length > 0
                             ? Controller.sourceFileName
                             : qsTr("Untitled"))
                    font: Theme.caption
                    color: Theme.textMuted
                    wrapMode: Text.NoWrap
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                GladLabel {
                    text: Controller.hasSourceImage
                          ? qsTr("%1 × %2 px")
                            .arg(Controller.sourceImageWidth)
                            .arg(Controller.sourceImageHeight)
                          : qsTr("%1 chars · ~%2 tokens")
                            .arg(Controller.sourceCharCount)
                            .arg(Controller.sourceEstimatedTokens)
                    font: Theme.caption
                    color: Theme.textMuted
                }
            }
        }
    }
}
