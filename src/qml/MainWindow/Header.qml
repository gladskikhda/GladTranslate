pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate

import GladUI

ToolBar {
    id: headerRoot

    property bool shortcutsEnabled: true

    signal openFileRequested()
    signal saveTranslationRequested()
    signal openSettingsRequested()

    leftPadding: Theme.spacing
    rightPadding: Theme.spacing
    topPadding: Theme.spacingSmall
    bottomPadding: Theme.spacingSmall
    implicitHeight: headerRow.implicitHeight + topPadding + bottomPadding

    function glossaryOptions() {
        const items = [{ id: "", label: qsTr("No glossary") }]
        const model = Glossaries.listModel
        for (let i = 0; i < model.count; ++i) {
            const idx = model.index(i, 0)
            items.push({
                id: model.data(idx, Qt.UserRole + 1),
                label: model.data(idx, Qt.UserRole + 2)
            })
        }
        return items
    }

    function indexOfField(items, key, value) {
        for (let i = 0; i < items.length; ++i) {
            if (items[i][key] === value)
                return i
        }
        return 0
    }

    property var glossaryModel: headerRoot.glossaryOptions()

    Connections {
        target: Glossaries
        function onGlossariesChanged() {
            headerRoot.glossaryModel = headerRoot.glossaryOptions()
        }
    }

    Connections {
        target: I18n
        function onLanguageApplied() {
            headerRoot.glossaryModel = headerRoot.glossaryOptions()
        }
    }

    background: Rectangle {
        color: Theme.surface

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: Theme.divider
        }
    }

    component ToolGroup: ColumnLayout {
        id: groupRoot

        property string title: ""
        property bool captionLine: true

        spacing: Theme.spacingTiny
        Layout.fillWidth: false
        Layout.alignment: groupRoot.captionLine ? Qt.AlignTop : Qt.AlignBottom

        GladLabel {
            visible: groupRoot.captionLine
            leftPadding: Theme.spacingSmall
            text: groupRoot.title
            font: Theme.captionUpper
            color: Theme.textMuted
        }
    }

    component ToolDivider: Rectangle {
        Layout.fillHeight: true
        implicitWidth: 1
        color: Theme.divider
    }

    RowLayout {
        id: headerRow
        anchors.fill: parent
        spacing: Theme.spacing

        ToolGroup {
            title: qsTr("File")

            RowLayout {
                spacing: Theme.spacingSmall

                IconToolButton {
                    text: qsTr("Open")
                    iconName: "folder"
                    enabled: !Controller.busy
                    ToolTip.visible: hovered
                    ToolTip.text: Controller.visionSupported
                                  ? qsTr("Open a text or image file")
                                  : qsTr("Open a .txt or .md file")
                    onClicked: headerRoot.openFileRequested()
                }

                IconToolButton {
                    text: qsTr("Save")
                    iconName: "upload"
                    enabled: Controller.hasTargetText && !Controller.busy
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Save translation to a file")
                    onClicked: headerRoot.saveTranslationRequested()
                }
            }
        }

        ToolDivider {}

        ToolGroup {
            title: qsTr("Model")

            RowLayout {
                spacing: Theme.spacing

                Rectangle {
                    visible: Controller.installedModels.length <= 1
                    implicitHeight: Theme.controlHeight
                    implicitWidth: Math.min(280, Math.max(120, modelLabel.implicitWidth + Theme.spacingMedium * 2))
                    Layout.minimumWidth: 120
                    Layout.maximumWidth: 280
                    radius: Theme.controlRadius
                    color: Theme.surfaceAlt
                    border.color: Theme.border
                    border.width: 1

                    GladLabel {
                        id: modelLabel
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: Theme.spacingMedium
                        anchors.rightMargin: Theme.spacingMedium
                        anchors.verticalCenter: parent.verticalCenter
                        horizontalAlignment: Text.AlignHCenter
                        text: Controller.activeModelTitle.length > 0
                              ? Controller.activeModelTitle
                              : qsTr("No model selected")
                        font: Theme.bodySmall
                        color: Theme.textPrimary
                        wrapMode: Text.NoWrap
                        elide: Text.ElideRight
                    }
                }

                GladComboBox {
                    id: modelCombo
                    visible: Controller.installedModels.length > 1
                    Layout.minimumWidth: 120
                    Layout.maximumWidth: 280
                    model: Controller.installedModels
                    textRole: "label"
                    displayText: currentIndex >= 0
                                 ? currentText
                                 : (Controller.activeModelTitle.length > 0
                                    ? Controller.activeModelTitle
                                    : qsTr("No model selected"))
                    enabled: !Controller.busy
                    function syncIndex() {
                        currentIndex = Controller.activeInstalledModelIndex
                    }
                    Component.onCompleted: syncIndex()
                    onModelChanged: syncIndex()
                    onActivated: (index) => {
                        if (index >= 0 && index < Controller.installedModels.length) {
                            const item = Controller.installedModels[index]
                            Controller.selectInstalledModel(item.key, item.quantId)
                        }
                    }
                }

                GladComboBox {
                    id: styleCombo
                    visible: Controller.stylesSupported
                    Layout.minimumWidth: 120
                    Layout.maximumWidth: 280
                    model: Controller.styles
                    textRole: "label"
                    valueRole: "id"
                    enabled: !Controller.busy
                    function syncIndex() {
                        currentIndex = headerRoot.indexOfField(Controller.styles, "id", Controller.styleId)
                    }
                    Component.onCompleted: syncIndex()
                    onModelChanged: syncIndex()
                    onActivated: (index) => {
                        if (index >= 0 && index < Controller.styles.length)
                            Controller.styleId = Controller.styles[index].id
                    }
                }

                GladComboBox {
                    id: glossaryCombo
                    visible: Controller.glossarySupported
                    Layout.minimumWidth: 110
                    Layout.maximumWidth: 220
                    model: headerRoot.glossaryModel
                    textRole: "label"
                    valueRole: "id"
                    enabled: !Controller.busy
                    function syncIndex() {
                        currentIndex = headerRoot.indexOfField(headerRoot.glossaryModel, "id", Controller.glossaryId)
                    }
                    Component.onCompleted: syncIndex()
                    onModelChanged: syncIndex()
                    onActivated: (index) => {
                        if (index >= 0 && index < headerRoot.glossaryModel.length)
                            Controller.glossaryId = headerRoot.glossaryModel[index].id
                    }
                }

                Connections {
                    target: Controller
                    function onInstalledModelsChanged() { modelCombo.syncIndex() }
                    function onStyleIdChanged() { styleCombo.syncIndex() }
                    function onGlossaryIdChanged() { glossaryCombo.syncIndex() }
                    function onModelCapabilitiesChanged() {
                        styleCombo.syncIndex()
                        glossaryCombo.syncIndex()
                    }
                }
            }
        }

        Item { Layout.fillWidth: true }

        ToolGroup {
            captionLine: false

            RowLayout {
                spacing: Theme.spacing

                GladButton {
                    emphasis: !Controller.busy
                    implicitWidth: Math.max(120, implicitContentWidth + Theme.spacingLarge * 2)
                    text: Controller.busy ? qsTr("Stop") : qsTr("Translate")
                    enabled: Controller.busy || Controller.hasTranslatableSource
                    ToolTip.visible: hovered
                    ToolTip.text: Controller.busy
                                  ? qsTr("Stop translation")
                                  : (Controller.hasSourceImage
                                     ? qsTr("Translate image (%1)").arg(
                                         Qt.platform.os === "osx" ? "⌘↵" : "Ctrl+Enter")
                                     : qsTr("Translate text (%1)").arg(
                                         Qt.platform.os === "osx" ? "⌘↵" : "Ctrl+Enter"))
                    onClicked: Controller.busy ? Controller.stop() : Controller.translate()
                }

                IconToolButton {
                    text: qsTr("Settings")
                    iconName: "settings"
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Open Settings")
                    onClicked: headerRoot.openSettingsRequested()
                }
            }
        }
    }

    Shortcut {
        sequences: [StandardKey.Open]
        context: Qt.WindowShortcut
        enabled: headerRoot.shortcutsEnabled && !Controller.busy
        onActivated: headerRoot.openFileRequested()
    }

    Shortcut {
        sequences: [StandardKey.Save]
        context: Qt.WindowShortcut
        enabled: headerRoot.shortcutsEnabled && !Controller.busy && Controller.hasTargetText
        onActivated: headerRoot.saveTranslationRequested()
    }

    Shortcut {
        sequences: ["Ctrl+Return", "Ctrl+Enter"]
        context: Qt.WindowShortcut
        enabled: headerRoot.shortcutsEnabled
        onActivated: {
            if (Controller.busy)
                Controller.stop()
            else if (Controller.hasTranslatableSource)
                Controller.translate()
        }
    }
}
