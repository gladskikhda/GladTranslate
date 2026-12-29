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

    onViewModeChanged: {
        if (root.viewMode === 1)
            root.syncPreview(true)
    }

    function syncPreview(immediate) {
        if (root.viewMode !== 1) {
            previewSyncTimer.stop()
            return
        }
        if (immediate || !Controller.busy || Controller.targetText.length === 0) {
            previewSyncTimer.stop()
            if (targetPreview.text !== Controller.targetText)
                targetPreview.text = Controller.targetText
            if (Controller.targetText.length === 0)
                previewScroll.contentY = 0
            return
        }
        if (!previewSyncTimer.running)
            previewSyncTimer.start()
    }

    Timer {
        id: previewSyncTimer
        interval: 120
        repeat: false
        onTriggered: {
            if (root.viewMode === 1 && targetPreview.text !== Controller.targetText)
                targetPreview.text = Controller.targetText
        }
    }

    Connections {
        target: Controller
        function onBusyChanged() {
            if (!Controller.busy)
                root.syncPreview(true)
        }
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

                LanguageComboBox {
                    id: targetLangCombo
                    Layout.preferredWidth: 165
                    Layout.minimumWidth: 110
                    languages: Controller.targetLanguages
                    currentCode: Controller.targetLang
                    enabled: Controller.targetLanguages.length > 1 && !Controller.busy
                    onLanguageSelected: (code) => {
                        Controller.targetLang = code
                    }
                }

                Item { Layout.fillWidth: true }

                IconToolButton {
                    iconName: "copy"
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

            Flickable {
                id: textScroll
                anchors.fill: parent
                visible: root.viewMode === 0
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                contentWidth: width
                contentHeight: Math.max(height, targetEditor.implicitHeight)

                onContentHeightChanged: {
                    const maxY = Math.max(0, contentHeight - height)
                    if (contentY > maxY)
                        contentY = maxY
                }

                ScrollBar.vertical: ScrollBar {
                    id: textVBar
                    policy: ScrollBar.AsNeeded
                }

                TextArea {
                    id: targetEditor
                    width: textScroll.width
                    height: Math.max(textScroll.height, implicitHeight)
                    placeholderText: qsTr("Translation will appear here…")
                    textFormat: TextEdit.PlainText
                    wrapMode: TextEdit.Wrap
                    selectByMouse: true
                    font: Theme.body
                    color: Theme.textPrimary
                    placeholderTextColor: Theme.textMuted
                    padding: Theme.spacingMedium
                    rightPadding: Theme.spacingMedium + (textVBar.size < 1.0 ? textVBar.width : 0)
                    readOnly: Controller.busy

                    property bool syncingFromController: false
                    property bool pendingDeltaHandled: false

                    Component.onCompleted: {
                        syncingFromController = true
                        text = Controller.targetText
                        syncingFromController = false
                    }

                    onTextChanged: {
                        if (!syncingFromController && !Controller.busy && Controller.targetText !== text)
                            Controller.targetText = text
                    }

                    onCursorRectangleChanged: {
                        if (Controller.busy || !activeFocus)
                            return
                        const maxY = Math.max(0, textScroll.contentHeight - textScroll.height)
                        const topEdge = cursorRectangle.y - topPadding
                        const bottomEdge = cursorRectangle.y + cursorRectangle.height + bottomPadding
                        if (topEdge < textScroll.contentY)
                            textScroll.contentY = Math.max(0, topEdge)
                        else if (bottomEdge > textScroll.contentY + textScroll.height)
                            textScroll.contentY = Math.min(maxY, bottomEdge - textScroll.height)
                    }

                    Connections {
                        target: Controller
                        function onTargetTextDelta(delta) {
                            targetEditor.syncingFromController = true
                            targetEditor.pendingDeltaHandled = true
                            targetEditor.insert(targetEditor.length, delta)
                            targetEditor.syncingFromController = false
                            root.syncPreview(false)
                        }
                        function onTargetTextChanged() {
                            if (targetEditor.pendingDeltaHandled) {
                                targetEditor.pendingDeltaHandled = false
                                return
                            }
                            if (targetEditor.text !== Controller.targetText) {
                                targetEditor.syncingFromController = true
                                targetEditor.text = Controller.targetText
                                targetEditor.syncingFromController = false
                            }
                            if (Controller.targetText.length === 0)
                                textScroll.contentY = 0
                            root.syncPreview(true)
                        }
                    }

                    background: Rectangle {
                        color: Theme.surfaceAlt
                    }
                }
            }

            Flickable {
                id: previewScroll
                anchors.fill: parent
                visible: root.viewMode === 1
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                contentWidth: width
                contentHeight: Math.max(height, targetPreview.implicitHeight)

                onContentHeightChanged: {
                    const maxY = Math.max(0, contentHeight - height)
                    if (contentY > maxY)
                        contentY = maxY
                }

                ScrollBar.vertical: ScrollBar {
                    id: previewVBar
                    policy: ScrollBar.AsNeeded
                }

                TextArea {
                    id: targetPreview
                    width: previewScroll.width
                    height: Math.max(previewScroll.height, implicitHeight)
                    readOnly: true
                    textFormat: TextEdit.MarkdownText
                    wrapMode: TextEdit.Wrap
                    selectByMouse: true
                    font: Theme.body
                    color: Theme.textPrimary
                    padding: Theme.spacingMedium
                    rightPadding: Theme.spacingMedium + (previewVBar.size < 1.0 ? previewVBar.width : 0)

                    Component.onCompleted: {
                        if (root.viewMode === 1)
                            text = Controller.targetText
                    }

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

                Icon {
                    name: "loader-circle"
                    size: Theme.iconSizeMedium
                    color: Theme.textSecondary
                    visible: Controller.busy
                    Layout.preferredWidth: Theme.iconSizeMedium
                    Layout.preferredHeight: Theme.iconSizeMedium

                    RotationAnimation on rotation {
                        from: 0
                        to: 360
                        duration: 900
                        loops: Animation.Infinite
                        running: Controller.busy
                    }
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
