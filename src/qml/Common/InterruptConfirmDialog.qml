pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

import GladTranslate

import GladUI
Dialog {
    id: root

    property string prompt: ""
    property string confirmText: qsTr("Continue")
    property color promptColor: Theme.textPrimary

    signal confirmed()

    parent: Overlay.overlay
    modal: true
    anchors.centerIn: parent
    implicitWidth: 420
    standardButtons: Dialog.NoButton

    background: Rectangle {
        color: Theme.surface
        radius: Theme.dialogRadius
        border.color: Theme.border
        border.width: 1
    }

    contentItem: GladLabel {
        width: root.availableWidth
        wrapMode: Text.WordWrap
        color: root.promptColor
        text: root.prompt
    }

    footer: DialogButtons {
        cancelText: qsTr("Cancel")
        acceptText: root.confirmText
        onAccepted: root.accept()
        onRejected: root.reject()
    }

    onAccepted: root.confirmed()
}
