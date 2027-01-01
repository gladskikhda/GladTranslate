pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

import GladTranslate

import GladUI
import "MainWindow"

ApplicationWindow {
    id: mainWindow
    width: 1200
    height: 760
    minimumWidth: 960
    minimumHeight: 520
    visible: true
    title: {
        const name = Controller.hasSourceImage ? Controller.sourceImageLabel : Controller.sourceFileName
        return name !== "" ? qsTr("GladTranslate — %1").arg(name) : qsTr("GladTranslate")
    }

    color: Theme.background

    Binding {
        target: Theme
        property: "dark"
        value: UiController.dark
    }
    Binding {
        target: Theme
        property: "language"
        value: UiController.language
    }

    property bool wizardOpen: false

    WindowSettings {
        window: mainWindow
    }

    onClosing: Qt.quit()

    function callOnLoader(loader, methodName) {
        if (!loader.active)
            loader.active = true
        if (loader.status !== Loader.Ready || !loader.item)
            return
        const target = loader.item
        if (typeof target[methodName] === "function")
            target[methodName]()
    }

    function showWindow(loader) {
        callOnLoader(loader, "bringToFront")
    }

    function openSetupWizard() {
        mainWindow.wizardOpen = true
        callOnLoader(setupWizardLoader, "startWizard")
    }

    header: Header {
        shortcutsEnabled: !mainWindow.wizardOpen
        onOpenFileRequested: openFileDialog.open()
        onSaveTranslationRequested: saveFileDialog.open()
        onOpenSettingsRequested: mainWindow.showWindow(settingsLoader)
    }

    SplitView {
        anchors.fill: parent
        orientation: Qt.Horizontal

        handle: Rectangle {
            implicitWidth: 5
            color: SplitHandle.pressed || SplitHandle.hovered
                   ? Theme.border : Theme.background

            Rectangle {
                anchors.centerIn: parent
                width: 1
                height: parent.height
                color: Theme.divider
            }
        }

        SourcePane {
            SplitView.preferredWidth: parent.width * 0.5
            SplitView.minimumWidth: 460
        }

        TargetPane {
            SplitView.minimumWidth: 460
            onSaveRequested: saveFileDialog.open()
        }
    }

    DropArea {
        id: dropArea
        anchors.fill: parent
        enabled: !Controller.busy

        onEntered: (drag) => {
            if (!Controller.busy && drag.hasUrls)
                drag.accept()
        }
        onDropped: (drop) => {
            if (Controller.busy)
                return
            if (drop.urls.length > 0)
                Controller.openFile(drop.urls[0])
            drop.accept()
        }
    }

    Rectangle {
        anchors.fill: parent
        z: 100
        visible: dropArea.containsDrag
        color: "transparent"
        border.color: Theme.accent
        border.width: 2
        radius: Theme.radius

        Rectangle {
            anchors.fill: parent
            anchors.margins: 2
            radius: Theme.radius - 1
            color: Theme.accent
            opacity: 0.08
        }

        GladLabel {
            anchors.centerIn: parent
            text: Controller.visionSupported
                  ? qsTr("Drop .txt, .md, or image file to open")
                  : qsTr("Drop .txt or .md file to open")
            font.pixelSize: Theme.headingSize2
            color: Theme.accent
        }
    }

    FileDialog {
        id: openFileDialog
        title: Controller.visionSupported
               ? qsTr("Open text or image file")
               : qsTr("Open text file")
        fileMode: FileDialog.OpenFile
        nameFilters: Controller.visionSupported
                     ? [
                         qsTr("Supported files (*.txt *.md *.png *.jpg *.jpeg *.webp *.bmp)"),
                         qsTr("Text and Markdown (*.txt *.md)"),
                         qsTr("Images (*.png *.jpg *.jpeg *.webp *.bmp)"),
                         qsTr("All files (*)")
                     ]
                     : [
                         qsTr("Text and Markdown (*.txt *.md)"),
                         qsTr("All files (*)")
                     ]
        onAccepted: Controller.openFile(selectedFile)
    }

    Shortcut {
        sequences: [StandardKey.Paste]
        context: Qt.WindowShortcut
        enabled: !mainWindow.wizardOpen && !Controller.busy && Controller.hasSourceImage
        onActivated: Controller.pasteSource()
    }

    FileDialog {
        id: saveFileDialog
        title: qsTr("Save translation")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "md"
        nameFilters: [
            qsTr("Markdown (*.md)"),
            qsTr("Plain text (*.txt)"),
            qsTr("All files (*)")
        ]
        onAccepted: Controller.saveTranslation(selectedFile)
    }

    footer: Footer {
        onOpenLogRequested: mainWindow.showWindow(serverLogLoader)
    }

    Loader {
        id: settingsLoader
        active: false
        source: "qrc:/qt/qml/GladTranslate/Settings/SettingsWindow.qml"
    }

    Connections {
        target: settingsLoader.item
        ignoreUnknownSignals: true
        function onWizardRequested() {
            mainWindow.openSetupWizard()
        }
    }

    Loader {
        id: serverLogLoader
        active: false
        sourceComponent: ServerLogWindow {}
    }

    Loader {
        id: setupWizardLoader
        active: false
        source: "qrc:/qt/qml/GladTranslate/Setup/SetupWizard.qml"
    }

    Connections {
        target: setupWizardLoader.item
        ignoreUnknownSignals: true
        function onClosed() {
            mainWindow.wizardOpen = false
            Qt.callLater(mainWindow.unloadSetupWizard)
        }
    }

    function unloadSetupWizard() {
        if (mainWindow.wizardOpen)
            return
        setupWizardLoader.active = false
    }

    Timer {
        id: setupTrigger
        interval: 400
        repeat: false
        onTriggered: {
            if (Settings.setupVersion === 0 && !Settings.setupDismissed)
                mainWindow.openSetupWizard()
        }
    }

    Component.onCompleted: {
        setupTrigger.start()
    }
}
