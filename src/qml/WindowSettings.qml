pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

import GladTranslate

Item {
    id: root

    required property Window window

    // Suppress save-timer arming while saved geometry is being restored so it
    // does not overwrite the "never positioned" sentinel.
    property bool _restoring: true
    property rect lastWindowed: Qt.rect(0, 0, 0, 0)

    Component.onCompleted: {
        root.lastWindowed = Qt.rect(root.window.x, root.window.y, root.window.width, root.window.height)
        const rect = (Settings.windowWidth > 0 && Settings.windowHeight > 0)
            ? WindowPlacement.restore(root.window, Settings.windowX, Settings.windowY,
                                      Settings.windowWidth, Settings.windowHeight)
            : WindowPlacement.firstStart(root.window, root.window.width, root.window.height)
        root.window.x = rect.x
        root.window.y = rect.y
        root.window.width = rect.width
        root.window.height = rect.height
        root.window.visibility = Settings.windowState
        root._restoring = false
    }

    Connections {
        target: root.window
        function onXChanged() { root.trackWindowed(); if (!root._restoring) saveSettingsTimer.restart() }
        function onYChanged() { root.trackWindowed(); if (!root._restoring) saveSettingsTimer.restart() }
        function onWidthChanged() { root.trackWindowed(); if (!root._restoring) saveSettingsTimer.restart() }
        function onHeightChanged() { root.trackWindowed(); if (!root._restoring) saveSettingsTimer.restart() }
        function onVisibilityChanged() { root.trackWindowed(); if (!root._restoring) saveSettingsTimer.restart() }
    }

    Timer {
        id: saveSettingsTimer
        interval: 1000
        repeat: false
        onTriggered: root.saveSettings()
    }

    function trackWindowed() {
        if (root.window.visibility === ApplicationWindow.Windowed)
            root.lastWindowed = Qt.rect(root.window.x, root.window.y, root.window.width, root.window.height)
    }

    function saveSettings() {
        if (root.window.visibility === ApplicationWindow.Windowed) {
            root.lastWindowed = Qt.rect(root.window.x, root.window.y, root.window.width, root.window.height)
            if (WindowPlacement.isReachable(root.window)) {
                Settings.windowX = root.window.x
                Settings.windowY = root.window.y
            }
            Settings.windowWidth = root.window.width
            Settings.windowHeight = root.window.height
            Settings.windowState = root.window.visibility
        } else if (root.window.visibility === ApplicationWindow.FullScreen
                   || root.window.visibility === ApplicationWindow.Maximized) {
            if (root.lastWindowed.width > 0 && root.lastWindowed.height > 0) {
                Settings.windowX = root.lastWindowed.x
                Settings.windowY = root.lastWindowed.y
                Settings.windowWidth = root.lastWindowed.width
                Settings.windowHeight = root.lastWindowed.height
            }
            Settings.windowState = root.window.visibility
        }
    }
}
