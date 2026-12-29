pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate
import "../Common"
import "../Settings"

Item {
    id: root

    readonly property bool complete: rtExternal.baseUrlText.trim().length > 0
    property bool valuesLoaded: false

    function saveValues() {
        if (!root.valuesLoaded)
            return
        rtExternal.saveValues()
        root.valuesLoaded = false
    }

    function revertValues() {
        root.valuesLoaded = false
        rtExternal.loadValues()
    }

    onVisibleChanged: {
        if (root.visible) {
            rtExternal.loadValues()
            root.valuesLoaded = true
        }
    }

    implicitHeight: contentColumn.implicitHeight + 40

    ColumnLayout {
        id: contentColumn
        anchors.fill: parent
        anchors.margins: 20
        spacing: Theme.spacingMedium

        LLOLabel {
            Layout.fillWidth: true
            text: qsTr("External server")
            font.pixelSize: Theme.headingSize3
            font.bold: true
            color: Theme.textPrimary
        }

        LLOLabel {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Theme.textSecondary
            text: qsTr("Configure the connection to your OpenAI-compatible server.")
        }

        RuntimeTabExternal {
            id: rtExternal
            Layout.fillWidth: true
            showRequestParams: false
        }

        Item { Layout.fillHeight: true }
    }
}
