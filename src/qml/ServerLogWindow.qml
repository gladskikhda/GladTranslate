pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate
import GladUI

ApplicationWindow {
    id: root
    title: qsTr("Runtime log")
    width: 720
    height: 560
    modality: Qt.NonModal

    property bool serverLogFileExists: false

    function bringToFront() {
        if (visibility === Window.Minimized)
            showNormal()
        show()
        raise()
        requestActivate()
    }

    Component.onCompleted: {
        root.serverLogFileExists = RuntimeLog.serverLogPath().length > 0
    }

    onVisibleChanged: {
        RuntimeLog.setLogViewVisible(visible)
        if (visible) {
            root.serverLogFileExists = RuntimeLog.serverLogPath().length > 0
            serverPane.resetAutoScroll()
            journalPane.resetAutoScroll()
        }
    }

    Connections {
        target: RuntimeLog
        enabled: root.visible
        function onServerLogChanged() {
            root.serverLogFileExists = RuntimeLog.serverLogPath().length > 0
        }
    }

    component LogPane: ColumnLayout {
        id: pane

        required property string headingText
        required property string headingObjectName
        required property string areaObjectName
        required property string emptyText
        required property bool empty

        signal documentReady(var textDocument)

        function resetAutoScroll() {
            scroll.autoScroll = true
            scroll.scrollToBottom()
        }

        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredHeight: 1
        spacing: Theme.spacingSmall

        GladLabel {
            objectName: pane.headingObjectName
            text: pane.headingText
            color: Theme.textMuted
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.surfaceAlt
            border.color: Theme.border
            border.width: 1
            radius: Theme.controlRadius

            Flickable {
                id: scroll
                anchors.fill: parent
                anchors.margins: Theme.spacing
                clip: true
                contentWidth: textArea.contentWidth
                contentHeight: textArea.contentHeight

                property bool autoScroll: true

                function isAtBottom() {
                    return contentHeight - height - contentY < 24
                }

                function snapToBottom() {
                    scroll.contentY = Math.max(0, scroll.contentHeight - scroll.height)
                }

                function scrollToBottom() {
                    Qt.callLater(scroll.snapToBottom)
                }

                onContentYChanged: {
                    if (dragging || moving)
                        autoScroll = isAtBottom()
                }
                onContentHeightChanged: {
                    if (autoScroll)
                        scrollToBottom()
                }
                onHeightChanged: {
                    if (autoScroll)
                        scrollToBottom()
                }

                TextArea.flickable: TextArea {
                    id: textArea
                    objectName: pane.areaObjectName
                    readOnly: true
                    wrapMode: TextEdit.NoWrap
                    font.family: Theme.monoFamily
                    font.pixelSize: Theme.captionSize
                    font.preferShaping: false
                    color: Theme.textPrimary
                    selectByMouse: true

                    background: Rectangle {
                        color: Theme.surfaceAlt
                    }

                    Component.onCompleted: pane.documentReady(textDocument)
                }

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }
            }

            GladLabel {
                anchors.centerIn: parent
                visible: pane.empty
                text: pane.emptyText
                color: Theme.textMuted
            }
        }
    }

    background: Rectangle {
        color: Theme.surface
    }

    footer: Rectangle {
        implicitHeight: footerRow.implicitHeight + 2 * Theme.spacingLarge
        color: Theme.surface

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: 1
            color: Theme.divider
        }

        RowLayout {
            id: footerRow
            anchors.fill: parent
            anchors.leftMargin: Theme.paddingWindow
            anchors.rightMargin: Theme.paddingWindow
            anchors.topMargin: Theme.spacingLarge
            anchors.bottomMargin: Theme.spacingLarge
            spacing: Theme.spacingSmall

            GladButton {
                text: qsTr("Copy log")
                onClicked: RuntimeLog.copyServerLog()
            }
            GladButton {
                visible: root.serverLogFileExists
                text: qsTr("Open directory")
                onClicked: RuntimeLog.openServerLogFolder()
            }
            GladButton {
                text: qsTr("Clear view")
                onClicked: RuntimeLog.clearServerLog()
            }
            Item { Layout.fillWidth: true }
            GladLabel {
                objectName: "serverLineCount"
                text: qsTr("Server: %n line(s)", "", RuntimeLog.lineCount)
                color: Theme.textMuted
            }
            GladLabel {
                objectName: "journalRequestCount"
                text: qsTr("Requests: %n request(s)", "", RuntimeLog.journalLineCount)
                color: Theme.textMuted
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingMedium
        spacing: Theme.spacing

        LogPane {
            id: serverPane
            headingObjectName: "serverOutputLabel"
            headingText: qsTr("Server output")
            areaObjectName: "serverLogArea"
            emptyText: qsTr("No log output yet.")
            empty: RuntimeLog.lineCount === 0
            onDocumentReady: (doc) => RuntimeLog.attachQuickLogView(doc)
        }

        LogPane {
            id: journalPane
            headingObjectName: "journalLabel"
            headingText: qsTr("Request journal")
            areaObjectName: "journalLogArea"
            emptyText: qsTr("No requests yet.")
            empty: RuntimeLog.journalLineCount === 0
            onDocumentReady: (doc) => RuntimeLog.attachQuickJournalView(doc)
        }
    }
}
