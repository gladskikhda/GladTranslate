pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import GladTranslate
import GladUI

Item {
    id: root

    property int choice: -1
    readonly property bool complete: root.choice >= 0

    onChoiceChanged: {
        if (root.choice >= 0)
            Settings.setRuntimeModeForAllRoles(root.choice === 1 ? "external" : "managed")
    }

    implicitHeight: contentColumn.implicitHeight + 40

    ColumnLayout {
        id: contentColumn
        anchors.fill: parent
        anchors.margins: 20
        spacing: Theme.spacingMedium

        GladLabel {
            Layout.fillWidth: true
            text: qsTr("Welcome to GladTranslate")
            font.pixelSize: Theme.headingSize3
            font.bold: true
            color: Theme.textPrimary
        }

        GladLabel {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Theme.textSecondary
            text: qsTr("Choose your interface settings and how you want to run the translation LLM.")
        }

        AppearanceSettings {
            Layout.fillWidth: true
            language: Settings.language
            themeMode: Settings.themeMode
            onLanguageActivated: (langId) => {
                Settings.language = langId
                I18n.setLanguage(langId)
            }
            onThemeActivated: (mode) => {
                UiController.mode = mode
            }
        }

        GladLabel {
            Layout.fillWidth: true
            text: qsTr("Server mode")
            font.bold: true
            color: Theme.textPrimary
        }

        Repeater {
            model: [
                {
                    title: qsTr("Managed local server (GladTranslate downloads llama.cpp)"),
                    hint: qsTr("A prebuilt llama.cpp and a translation model are downloaded and managed by the app.")
                },
                {
                    title: qsTr("External OpenAI-compatible server"),
                    hint: qsTr("Connect to an existing server you run yourself.")
                }
            ]

            delegate: Rectangle {
                id: choiceCard

                required property int index
                required property var modelData

                Layout.fillWidth: true
                Layout.preferredHeight: Math.max(78, cardContent.implicitHeight + Theme.spacingMedium * 2)
                radius: Theme.radius
                color: root.choice === choiceCard.index
                       ? Theme.surfaceSunken
                       : (mouse.containsMouse ? Theme.surfaceAlt : Theme.surface)
                border.color: root.choice === choiceCard.index
                              ? Theme.accent : Theme.border
                border.width: root.choice === choiceCard.index ? 2 : 1

                MouseArea {
                    id: mouse
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: root.choice = choiceCard.index
                }

                RowLayout {
                    id: cardContent
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: Theme.spacingMedium
                    anchors.rightMargin: 20
                    spacing: Theme.spacing

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: Theme.spacingSmall
                        GladLabel {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: choiceCard.modelData.title
                            font.bold: true
                            color: Theme.textPrimary
                        }
                        GladLabel {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            font.pixelSize: Theme.captionSize
                            color: Theme.helpColor
                            text: choiceCard.modelData.hint
                        }
                    }

                    Icon {
                        visible: root.choice === choiceCard.index
                        name: "check"
                        size: Theme.iconSizeMedium
                        color: Theme.accent
                    }
                }
            }
        }

        Item { Layout.fillHeight: true }
    }
}
