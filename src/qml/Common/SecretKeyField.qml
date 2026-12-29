pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate

RowLayout {
    id: root

    property bool keySet: false
    property string emptyHint: qsTr("the shared key")
    property bool revealed: false

    readonly property string maskText: "••••••••"

    signal committed(string plainText)
    signal typed(string plainText)

    property bool edited: false
    property alias text: keyField.text

    function plainText(typedValue) {
        if (typedValue.length === 0)
            return ""
        if (/^•+$/.test(typedValue))
            return ""
        return typedValue.replace(/•/g, "")
    }

    function load() {
        keyField.text = root.keySet ? root.maskText : ""
        root.edited = false
    }

    function save() {
        if (root.edited)
            root.committed(plainText(keyField.text))
        keyField.text = root.keySet ? root.maskText : ""
        root.edited = false
    }

    TextField {
        id: keyField
        Layout.fillWidth: true
        implicitHeight: Theme.controlHeight
        selectByMouse: true
        echoMode: root.revealed ? TextInput.Normal : TextInput.Password
        placeholderText: root.emptyHint
        onTextEdited: {
            root.edited = true
            keyField.text = root.plainText(keyField.text)
            root.typed(keyField.text)
        }
    }
}
