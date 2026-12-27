pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate
import "../Common"

Item {
    id: root

    property bool complete: root.selectedKey.length > 0 && root.selectedQuantId.length > 0
    property var missingChoices: []

    property string selectedKey: ""
    property string selectedQuantId: ""
    property string recommendedNote: ""
    property var modelChoices: []

    function fmtBytes(bytes) {
        if (!bytes || bytes <= 0)
            return ""
        if (bytes >= 1073741824)
            return (bytes / 1073741824).toFixed(1) + " GiB"
        if (bytes >= 1048576)
            return (bytes / 1048576).toFixed(1) + " MiB"
        return (bytes / 1024).toFixed(1) + " KiB"
    }

    function applyChoices() {
        if (root.selectedKey.length === 0 || root.selectedQuantId.length === 0)
            return []
        root.missingChoices = ModelInstaller.applyTaskChoices([{
            task: "translate",
            key: root.selectedKey,
            quantId: root.selectedQuantId
        }])
        return root.missingChoices
    }

    function refreshRecommendations() {
        ModelInstaller.refreshInstalled()
        ModelInstaller.reloadPresets()
        ModelInstaller.rescanRegistry()

        const defaults = ModelInstaller.defaultTaskChoices()
        let pickedKey = ""
        let pickedQuant = ""
        for (const c of defaults) {
            if (c.task === "translate") {
                pickedKey = c.key || ""
                pickedQuant = c.quantId || ""
                break
            }
        }

        const qm = ModelInstaller.quantModel("translate")
        const list = []
        if (qm) {
            for (let i = 0; i < qm.count; ++i) {
                const idx = qm.index(i, 0)
                const key = qm.data(idx, 256 + 1) || ""
                const row = qm.rowFor(key)
                if (!row || !row.key)
                    continue
                const quants = row.quants || []
                let qId = ""
                let qSize = 0
                let qInstalled = false
                if (key === pickedKey && pickedQuant.length > 0) {
                    qId = pickedQuant
                    for (const q of quants) {
                        if (q.id === pickedQuant) {
                            qSize = q.size || 0
                            qInstalled = !!q.installed
                            break
                        }
                    }
                } else if (quants.length > 0) {
                    const sel = (row.selected >= 0 && row.selected < quants.length) ? row.selected : 0
                    qId = quants[sel].id
                    qSize = quants[sel].size || 0
                    qInstalled = !!quants[sel].installed
                }
                list.push({
                    key: row.key,
                    title: row.title || row.key,
                    subtitle: row.subtitle || "",
                    quantId: qId,
                    size: qSize,
                    installed: qInstalled,
                    recommended: row.key === pickedKey
                })
            }
        }
        root.modelChoices = list
        root.selectedKey = pickedKey.length > 0 ? pickedKey : (list.length > 0 ? list[0].key : "")
        root.selectedQuantId = pickedQuant.length > 0 ? pickedQuant : (list.length > 0 ? list[0].quantId : "")
        root.recommendedNote = pickedKey.length > 0
                ? qsTr("Auto-selected based on your available memory.")
                : ""
    }

    implicitHeight: contentColumn.implicitHeight + 40

    onVisibleChanged: {
        if (visible)
            root.refreshRecommendations()
    }

    ColumnLayout {
        id: contentColumn
        anchors.fill: parent
        anchors.margins: 20
        spacing: Theme.spacingMedium

        LLOLabel {
            Layout.fillWidth: true
            text: qsTr("Hardware and model")
            font.pixelSize: Theme.headingSize3
            font.bold: true
            color: Theme.textPrimary
        }

        LLOLabel {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Theme.textSecondary
            text: qsTr("GladTranslate detected your hardware and picked the best translation model that fits in memory.")
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingSmall

            LLOLabel {
                text: qsTr("Detected hardware")
                font.bold: true
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacing

                LLOLabel {
                    Layout.fillWidth: true
                    text: HardwareInfo.gpuName.length > 0 ? HardwareInfo.gpuName : qsTr("CPU (no GPU detected)")
                }
                LLOLabel {
                    text: (HardwareInfo.gpuName.length > 0 ? qsTr("VRAM") : qsTr("RAM"))
                          + ": " + HardwareInfo.memoryLabel
                    color: Theme.textSecondary
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingSmall

            LLOLabel {
                text: qsTr("Runtime backend")
                font.bold: true
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacing

                LLOComboBox {
                    id: backendBox
                    Layout.preferredWidth: 220
                    model: RuntimeInstaller.availableBackends
                    displayText: RuntimeInstaller.backendDisplayName(RuntimeInstaller.backend)

                    delegate: MenuItem {
                        required property string modelData
                        required property int index
                        font: Theme.button
                        width: backendBox.width
                        height: Theme.controlHeight
                        highlighted: backendBox.highlightedIndex === index
                        text: RuntimeInstaller.backendDisplayName(modelData)
                        onTriggered: RuntimeInstaller.backend = modelData
                    }

                    function sync() {
                        currentIndex = RuntimeInstaller.availableBackends.indexOf(RuntimeInstaller.backend)
                    }

                    Component.onCompleted: sync()
                    onActivated: (index) => {
                        RuntimeInstaller.backend = RuntimeInstaller.availableBackends[index]
                    }
                    Connections {
                        target: RuntimeInstaller
                        function onBackendChanged() { backendBox.sync() }
                    }
                }

                LLOLabel {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    font.pixelSize: Theme.captionSize
                    color: Theme.textSecondary
                    text: RuntimeInstaller.recommendationReason
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingSmall

            LLOLabel {
                text: qsTr("Translation model")
                font.bold: true
            }

            LLOLabel {
                Layout.fillWidth: true
                visible: root.recommendedNote.length > 0
                font.pixelSize: Theme.footnoteSize
                color: Theme.helpColor
                text: root.recommendedNote
            }

            Repeater {
                model: root.modelChoices

                delegate: Rectangle {
                    id: card

                    required property var modelData
                    readonly property bool selected: root.selectedKey === card.modelData.key

                    Layout.fillWidth: true
                    implicitHeight: cardCol.implicitHeight + Theme.spacing * 2
                    radius: Theme.radius
                    color: card.selected ? Theme.surfaceSunken : Theme.surface
                    border.color: card.selected ? Theme.accent : Theme.border
                    border.width: card.selected ? 2 : 1

                    TapHandler {
                        onTapped: {
                            root.selectedKey = card.modelData.key
                            root.selectedQuantId = card.modelData.quantId
                        }
                    }

                    ColumnLayout {
                        id: cardCol
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: Theme.spacing
                        spacing: Theme.spacingTiny

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spacingSmall

                            LLOLabel {
                                text: card.modelData.title
                                font.bold: true
                                color: Theme.textPrimary
                            }
                            LLOLabel {
                                visible: card.modelData.recommended
                                text: qsTr("recommended")
                                font.pixelSize: Theme.captionSize
                                color: Theme.accent
                            }
                            LLOLabel {
                                visible: card.modelData.installed
                                text: qsTr("installed")
                                font.pixelSize: Theme.captionSize
                                color: Theme.success
                            }
                            Item { Layout.fillWidth: true }
                            LLOLabel {
                                text: card.modelData.quantId
                                      + (card.modelData.size > 0
                                         ? " · " + root.fmtBytes(card.modelData.size) : "")
                                font.pixelSize: Theme.bodySmallSize
                                color: Theme.textSecondary
                            }
                        }

                        LLOLabel {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            wrapMode: Text.NoWrap
                            font.pixelSize: Theme.footnoteSize
                            color: Theme.textMuted
                            text: card.modelData.subtitle
                        }
                    }
                }
            }
        }

        Item { Layout.fillHeight: true }
    }
}
