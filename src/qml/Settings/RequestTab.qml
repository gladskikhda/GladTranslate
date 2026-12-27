pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate
import "../Common"

Item {
    id: root

    property string profileId: ""
    readonly property bool hasParams: RequestProfiles.draftModel.count > 0
    readonly property real nameWidth: 0.24
    readonly property real valueWidth: 0.2
    readonly property real contentHeight: requestColumn.implicitHeight

    signal edited()

    function loadValues() {
        RequestProfiles.selectDraftProfile(root.profileId)
    }

    function saveValues() {
        RequestProfiles.saveDraft()
        return true
    }

    function resetValues() {
        RequestProfiles.loadDefaultDraft()
    }

    ColumnLayout {
        id: requestColumn
        anchors.fill: parent
        spacing: Theme.spacingSmall

        LLOLabel {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.footnoteSize
            color: Theme.helpColor
            text: qsTr("Sampling parameters sent with each translation request.")
        }

        ParamsTableEditor {
            visible: root.hasParams
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: RequestProfiles.draftModel
            nameWidth: root.nameWidth
            valueWidth: root.valueWidth
            setValue: (row, text) => {
                const written = RequestProfiles.setDraftValue(row, text)
                if (written)
                    root.edited()
                return written
            }
        }

        LLOLabel {
            Layout.fillWidth: true
            visible: !root.hasParams
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.footnoteSize
            color: Theme.textMuted
            text: qsTr("No editable request parameters are defined for this model.")
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            Item { Layout.fillWidth: true }
            LLOButton {
                subtle: true
                text: qsTr("Restore profile defaults")
                onClicked: {
                    root.resetValues()
                    root.edited()
                }
            }
        }

        Item {
            visible: !root.hasParams
            Layout.fillHeight: true
        }
    }
}
