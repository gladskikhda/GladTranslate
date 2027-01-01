pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

import GladTranslate

import GladUI
FocusScope {
    id: root

    property var languages: []
    property string currentCode: ""

    signal languageSelected(string code)

    implicitHeight: Theme.controlHeight
    implicitWidth: 165

    property bool editing: false
    property string filterText: ""
    property int highlightedIndex: -1

    function labelForCode(code) {
        const list = root.languages || []
        for (let i = 0; i < list.length; ++i) {
            if (list[i].code === code)
                return list[i].label || code
        }
        return ""
    }

    function indexInList(list, code) {
        if (!list)
            return -1
        for (let i = 0; i < list.length; ++i) {
            if (list[i].code === code)
                return i
        }
        return -1
    }

    function findExactMatch(query) {
        const q = (query || "").trim().toLowerCase()
        if (q.length === 0)
            return ""
        const list = root.languages || []
        for (let i = 0; i < list.length; ++i) {
            const item = list[i]
            const label = (item.label || "").toLowerCase()
            const code = (item.code || "").toLowerCase()
            if (label === q || code === q)
                return item.code
        }
        let aliasMatch = ""
        let aliasCount = 0
        for (let i = 0; i < list.length; ++i) {
            const item = list[i]
            const enName = (item.englishName || "").toLowerCase()
            const ruName = (item.russianName || "").toLowerCase()
            if ((enName.length > 0 && enName === q) || (ruName.length > 0 && ruName === q)) {
                aliasMatch = item.code
                aliasCount += 1
            }
        }
        return aliasCount === 1 ? aliasMatch : ""
    }

    function openPopup(clearFilter) {
        if (!root.enabled)
            return
        if (clearFilter) {
            root.editing = false
            root.filterText = ""
        }
        const items = root.filteredLanguages
        if (root.editing && root.filterText.trim().length > 0)
            root.highlightedIndex = items.length > 0 ? 0 : -1
        else
            root.highlightedIndex = root.indexInList(items, root.currentCode)
        if (!langPopup.opened)
            langPopup.open()
        if (root.highlightedIndex >= 0 && root.highlightedIndex < items.length)
            langList.positionViewAtIndex(root.highlightedIndex, ListView.Contain)
    }

    function selectLanguage(code) {
        const label = root.labelForCode(code)
        root.editing = false
        root.filterText = ""
        input.text = label
        langPopup.close()
        input.focus = false
        if (code !== root.currentCode)
            root.languageSelected(code)
    }

    function revertToCurrent() {
        root.editing = false
        root.filterText = ""
        input.text = root.labelForCode(root.currentCode)
        langPopup.close()
    }

    function commitFromKeyboard() {
        if (!root.editing) {
            langPopup.close()
            return
        }
        const items = root.filteredLanguages
        if (items.length > 0) {
            const idx = (root.highlightedIndex >= 0 && root.highlightedIndex < items.length)
                        ? root.highlightedIndex : 0
            root.selectLanguage(items[idx].code)
        } else {
            root.revertToCurrent()
        }
    }

    function commitFromBlur() {
        if (!root.editing) {
            input.text = root.labelForCode(root.currentCode)
            return
        }
        const exact = root.findExactMatch(root.filterText)
        if (exact.length > 0)
            root.selectLanguage(exact)
        else
            root.revertToCurrent()
    }

    readonly property var filteredLanguages: {
        const list = root.languages || []
        if (!root.editing)
            return list
        const q = root.filterText.trim().toLowerCase()
        if (q.length === 0)
            return list

        const prefixLabel = []
        const prefixOther = []
        const substring = []

        for (let i = 0; i < list.length; ++i) {
            const item = list[i]
            const label = (item.label || "").toLowerCase()
            const code = (item.code || "").toLowerCase()
            const search = (item.searchText || (label + " " + code)).toLowerCase()

            if (label.startsWith(q)) {
                prefixLabel.push(item)
            } else if (code.startsWith(q)) {
                prefixOther.push(item)
            } else {
                const words = search.split(/[\s(),/-]+/)
                let wordMatch = false
                for (let w = 0; w < words.length; ++w) {
                    if (words[w].startsWith(q)) {
                        wordMatch = true
                        break
                    }
                }
                if (wordMatch)
                    prefixOther.push(item)
                else if (search.indexOf(q) >= 0)
                    substring.push(item)
            }
        }
        return prefixLabel.concat(prefixOther, substring)
    }

    FontMetrics {
        id: fontMetrics
        font: Theme.body
    }

    readonly property real widestLabelWidth: {
        const list = root.languages || []
        let maxW = 0
        for (let i = 0; i < list.length; ++i) {
            const label = list[i].label || ""
            if (label.length > 0)
                maxW = Math.max(maxW, Math.ceil(Math.max(fontMetrics.advanceWidth(label), fontMetrics.boundingRect(label).width)))
        }
        return maxW > 0 ? maxW + 4 : 0
    }

    onCurrentCodeChanged: {
        if (!root.editing)
            input.text = root.labelForCode(root.currentCode)
        else
            root.revertToCurrent()
    }

    onLanguagesChanged: {
        root.revertToCurrent()
    }

    onEnabledChanged: {
        if (!root.enabled) {
            root.revertToCurrent()
            input.focus = false
        }
    }

    Component.onCompleted: {
        input.text = root.labelForCode(root.currentCode)
    }

    Rectangle {
        anchors.fill: parent
        radius: Theme.controlRadius
        color: langPopup.opened ? Theme.surfaceAlt
                                : (hoverHandler.hovered && root.enabled ? Theme.surfaceSunken : Theme.surfaceAlt)
        border.color: input.activeFocus ? Theme.cardAccent : Theme.border
        border.width: 1

        HoverHandler {
            id: hoverHandler
        }

        TextInput {
            id: input
            anchors.left: parent.left
            anchors.leftMargin: Theme.spacing
            anchors.right: chevronArea.left
            anchors.verticalCenter: parent.verticalCenter
            clip: true
            font: Theme.body
            color: input.activeFocus ? Theme.textPrimary : "transparent"
            selectionColor: Theme.selected
            selectedTextColor: Theme.textPrimary
            selectByMouse: true
            readOnly: !root.enabled
            verticalAlignment: TextInput.AlignVCenter

            onTextEdited: {
                root.editing = true
                root.filterText = input.text
                root.highlightedIndex = root.filteredLanguages.length > 0 ? 0 : -1
                if (!langPopup.opened)
                    langPopup.open()
                if (root.highlightedIndex >= 0)
                    langList.positionViewAtIndex(root.highlightedIndex, ListView.Contain)
            }

            onActiveFocusChanged: {
                if (!input.activeFocus)
                    root.commitFromBlur()
            }

            Keys.onDownPressed: (event) => {
                if (!root.enabled)
                    return
                event.accepted = true
                const items = root.filteredLanguages
                if (!langPopup.opened) {
                    root.openPopup(false)
                    return
                }
                if (items.length === 0)
                    return
                root.highlightedIndex = Math.min(items.length - 1, root.highlightedIndex + 1)
                langList.positionViewAtIndex(root.highlightedIndex, ListView.Contain)
            }

            Keys.onUpPressed: (event) => {
                if (!root.enabled)
                    return
                event.accepted = true
                const items = root.filteredLanguages
                if (items.length === 0)
                    return
                root.highlightedIndex = Math.max(0, root.highlightedIndex - 1)
                langList.positionViewAtIndex(root.highlightedIndex, ListView.Contain)
            }

            Keys.onReturnPressed: (event) => {
                if (event.modifiers & (Qt.ControlModifier | Qt.MetaModifier)) {
                    root.commitFromBlur()
                    event.accepted = false
                    return
                }
                event.accepted = true
                root.commitFromKeyboard()
                input.focus = false
            }

            Keys.onEnterPressed: (event) => {
                if (event.modifiers & (Qt.ControlModifier | Qt.MetaModifier)) {
                    root.commitFromBlur()
                    event.accepted = false
                    return
                }
                event.accepted = true
                root.commitFromKeyboard()
                input.focus = false
            }

            Keys.onEscapePressed: (event) => {
                event.accepted = true
                root.revertToCurrent()
                input.focus = false
            }
        }

        Text {
            anchors.left: parent.left
            anchors.leftMargin: Theme.spacing
            anchors.right: chevronArea.left
            anchors.verticalCenter: parent.verticalCenter
            visible: !input.activeFocus
            text: root.labelForCode(root.currentCode)
            textFormat: Text.PlainText
            font: Theme.body
            color: root.enabled ? Theme.textPrimary : Theme.textMuted
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }

        MouseArea {
            anchors.left: parent.left
            anchors.right: chevronArea.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            visible: root.enabled && !input.activeFocus
            cursorShape: Qt.IBeamCursor
            onClicked: {
                input.forceActiveFocus()
                input.text = root.labelForCode(root.currentCode)
                input.selectAll()
                root.openPopup(true)
            }
        }

        MouseArea {
            id: chevronArea
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: Theme.iconSizeSmall + Theme.spacing * 2
            enabled: root.enabled
            onClicked: {
                if (langPopup.opened) {
                    root.commitFromBlur()
                    langPopup.close()
                    input.focus = false
                } else {
                    input.forceActiveFocus()
                    input.text = root.labelForCode(root.currentCode)
                    input.selectAll()
                    root.openPopup(true)
                }
            }

            Icon {
                anchors.centerIn: parent
                name: "chevron-down"
                size: Theme.iconSizeSmall
                color: root.enabled ? Theme.textSecondary : Theme.textMuted
            }
        }
    }

    Popup {
        id: langPopup
        y: root.height + 2
        width: Math.min(Math.max(root.width, root.widestLabelWidth + Theme.spacing * 2 + padding * 2),
                        Overlay.overlay ? Overlay.overlay.width - Theme.spacingLarge
                                        : Math.max(root.width, root.widestLabelWidth + Theme.spacing * 2 + padding * 2))
        height: Math.min(Math.max(Theme.controlHeight, langList.contentHeight) + padding * 2, 320)
        padding: 4
        focus: false
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        onClosed: {
            if (root.editing)
                root.commitFromBlur()
        }

        background: Rectangle {
            radius: Theme.controlRadius
            color: Theme.surfaceAlt
            border.color: Theme.border
            border.width: 1
        }

        contentItem: Item {
            ListView {
                id: langList
                anchors.fill: parent
                clip: true
                visible: root.filteredLanguages.length > 0
                model: root.filteredLanguages
                currentIndex: root.highlightedIndex
                highlightMoveDuration: 0

                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                }

                delegate: ItemDelegate {
                    id: entry
                    required property var modelData
                    required property int index

                    focusPolicy: Qt.NoFocus
                    width: langList.width
                    implicitHeight: Theme.controlHeight
                    padding: 0
                    leftPadding: Theme.spacing
                    rightPadding: Theme.spacing
                    highlighted: root.highlightedIndex === entry.index
                    hoverEnabled: true

                    onHoveredChanged: {
                        if (entry.hovered)
                            root.highlightedIndex = entry.index
                    }

                    onClicked: root.selectLanguage(entry.modelData.code)

                    background: Rectangle {
                        color: entry.highlighted ? Theme.selected
                                                 : (entry.hovered ? Theme.surfaceSunken : "transparent")
                    }

                    contentItem: Text {
                        text: entry.modelData.label || ""
                        textFormat: Text.PlainText
                        font: Theme.body
                        color: Theme.textPrimary
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                }
            }

            GladLabel {
                anchors.fill: parent
                visible: root.filteredLanguages.length === 0
                leftPadding: Theme.spacing
                verticalAlignment: Text.AlignVCenter
                text: qsTr("No matching languages")
                font: Theme.bodySmall
                color: Theme.textMuted
            }
        }
    }
}
