pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate
import "../Common"

ColumnLayout {
    id: extRoot

    spacing: Theme.spacing

    signal edited()

    property bool loading: false
    property bool showRequestParams: true
    readonly property alias baseUrlText: baseUrlField.text
    property bool revealKeys: false
    property bool sharedKeyPresent: false

    function loadValues() {
        extRoot.loading = true
        baseUrlField.text = Settings.baseUrl
        modelNameField.text = Settings.modelName
        sharedKeyPresent = Settings.apiKeySet
        sharedKey.load()
        Settings.refreshSecretState()
        extRoot.loading = false
        ConnectionProbe.reset()
    }

    function saveValues() {
        Settings.baseUrl = baseUrlField.text
        Settings.modelName = modelNameField.text.trim()
        sharedKey.save()
    }

    function storeError() {
        if (!Settings.secretStoreAvailable)
            return qsTr("No system secret store")
        if (Settings.secretStatus === "refused" || Settings.secretStatus === "failed")
            return qsTr("The system store did not answer")
        if (sharedKeyPresent && !Settings.lastKeyPersisted)
            return qsTr("The system store refused the key")
        return ""
    }

    function checkServer() {
        const key = (!sharedKey.edited && sharedKey.keySet)
                    ? ""
                    : sharedKey.plainText(sharedKey.text)
        ConnectionProbe.probe(baseUrlField.text, key)
    }

    function checkStatusText() {
        if (ConnectionProbe.running)
            return qsTr("Checking the server…")
        if (ConnectionProbe.ok) {
            let text = qsTr("Connected · %1 ms").arg(ConnectionProbe.latencyMs)
            if (ConnectionProbe.modelCount > 0)
                text += " · " + qsTr("%1 models").arg(ConnectionProbe.modelCount)
            return text
        }
        if (ConnectionProbe.errorText.length === 0)
            return ""
        return qsTr("No answer: %1").arg(ConnectionProbe.errorText)
    }

    Rectangle {
        id: sharedCard

        Layout.fillWidth: true
        implicitHeight: sharedColumn.implicitHeight + Theme.spacing * 2
        color: Theme.surfaceAlt
        border.color: Theme.border
        border.width: 1
        radius: Theme.controlRadius + 2

        ColumnLayout {
            id: sharedColumn
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: Theme.spacing
            spacing: Theme.spacingSmall

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacing

                LLOLabel {
                    text: qsTr("External server")
                    font.pixelSize: Theme.bodySize
                    font.bold: true
                    color: Theme.textPrimary
                }
                Item { Layout.fillWidth: true }

                IconToolButton {
                    visible: extRoot.showRequestParams
                    text: qsTr("Request parameters")
                    iconName: "settings"
                    onClicked: requestParamsPopup.openForProfile(
                                   RequestProfiles.externalProfileId(),
                                   qsTr("External server"))
                }

                IconToolButton {
                    text: qsTr("Check")
                    iconName: "rotate-cw"
                    enabled: !ConnectionProbe.running
                    onClicked: extRoot.checkServer()
                }
            }

            LLOLabel {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.footnoteSize
                color: Theme.helpColor
                text: qsTr("Used when the translation mode is set to External server.")
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingSmall
                visible: extRoot.checkStatusText().length > 0

                Icon {
                    name: ConnectionProbe.ok ? "circle-check" : "info"
                    size: Theme.iconSizeSmall
                    color: ConnectionProbe.ok ? Theme.success : Theme.error
                }
                LLOLabel {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    font.pixelSize: Theme.footnoteSize
                    color: ConnectionProbe.ok ? Theme.helpColor : Theme.error
                    text: extRoot.checkStatusText()
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: Theme.spacingMedium
                rowSpacing: Theme.spacingSmall

                LLOLabel {
                    text: qsTr("Endpoint base URL")
                    font.pixelSize: Theme.bodySmallSize
                    color: Theme.textPrimary
                    verticalAlignment: Text.AlignVCenter
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.spacing

                    LLOLabel {
                        Layout.fillWidth: true
                        text: qsTr("API key")
                        font.pixelSize: Theme.bodySmallSize
                        color: Theme.textPrimary
                        verticalAlignment: Text.AlignVCenter
                    }
                    LLOCheckBox {
                        text: qsTr("Show")
                        font.pixelSize: Theme.footnoteSize
                        checked: extRoot.revealKeys
                        onToggled: extRoot.revealKeys = checked
                    }
                }

                TextField {
                    id: baseUrlField
                    Layout.fillWidth: true
                    implicitHeight: Theme.controlHeight
                    font.pixelSize: Theme.bodySmallSize
                    placeholderText: "http://localhost:8080"
                    selectByMouse: true
                    onTextChanged: {
                        if (extRoot.loading)
                            return
                        ConnectionProbe.reset()
                        extRoot.edited()
                    }
                }
                SecretKeyField {
                    id: sharedKey
                    Layout.fillWidth: true
                    keySet: extRoot.sharedKeyPresent
                    revealed: extRoot.revealKeys
                    emptyHint: qsTr("optional API key")
                    commit: function(text) { Settings.setApiKey(text) }
                    onTyped: if (!extRoot.loading) extRoot.edited()
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingSmall

                LLOLabel {
                    text: qsTr("Model name (optional)")
                    font.pixelSize: Theme.bodySmallSize
                    color: Theme.textPrimary
                }
                TextField {
                    id: modelNameField
                    Layout.fillWidth: true
                    implicitHeight: Theme.controlHeight
                    font.pixelSize: Theme.bodySmallSize
                    placeholderText: qsTr("Leave empty to use the server's default model")
                    selectByMouse: true
                    onTextChanged: {
                        if (!extRoot.loading)
                            extRoot.edited()
                    }
                }
            }

            LLOLabel {
                id: plaintextKeyWarning
                Layout.fillWidth: true
                font.pixelSize: Theme.footnoteSize
                color: Theme.accentAttention
                visible: Settings.isPlaintextKeyEndpoint(baseUrlField.text)
                wrapMode: Text.WordWrap
                text: qsTr("The key will be sent in plain text (http outside the local machine).")
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacing

                Item { Layout.fillWidth: true }

                Rectangle {
                    visible: extRoot.storeError().length > 0
                    implicitWidth: storeErrorRow.implicitWidth + Theme.spacing * 2
                    implicitHeight: storeErrorRow.implicitHeight + Theme.spacingSmall * 2
                    radius: Theme.controlRadius
                    color: Theme.warningBg
                    border.color: Theme.warning
                    border.width: 1

                    RowLayout {
                        id: storeErrorRow
                        anchors.centerIn: parent
                        spacing: Theme.spacingSmall

                        Icon {
                            name: "info"
                            size: Theme.iconSizeSmall
                            color: Theme.accentAttention
                        }
                        LLOLabel {
                            text: extRoot.storeError()
                            font.pixelSize: Theme.footnoteSize
                            color: Theme.textPrimary
                        }
                        LLOButton {
                            text: qsTr("Retry")
                            flat: true
                            onClicked: Settings.refreshSecretState()
                        }
                    }
                }
            }
        }
    }

    RequestParamsPopup {
        id: requestParamsPopup
        onEdited: if (!extRoot.loading) extRoot.edited()
    }
}
