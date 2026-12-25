pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import QtQuick.Controls

import GladTranslate

Item {
    required property Window window

    // Suppress save-timer arming while saved geometry is being restored so it
    // does not overwrite the "never positioned" sentinel.
    property bool _restoring: true
    property rect lastWindowed: Qt.rect(0, 0, 0, 0)

    Component.onCompleted: {
        lastWindowed = Qt.rect(window.x, window.y, window.width, window.height)
        const rect = (Settings.windowWidth > 0 && Settings.windowHeight > 0)
            ? WindowPlacement.restore(window, Settings.windowX, Settings.windowY,
                                      Settings.windowWidth, Settings.windowHeight)
            : WindowPlacement.firstStart(window, window.width, window.height)
        window.x = rect.x
        window.y = rect.y
        window.width = rect.width
        window.height = rect.height
        window.visibility = Settings.windowState
        _restoring = false
    }

    Connections {
        target: window
        function onXChanged() { trackWindowed(); if (!_restoring) saveSettingsTimer.restart() }
        function onYChanged() { trackWindowed(); if (!_restoring) saveSettingsTimer.restart() }
        function onWidthChanged() { trackWindowed(); if (!_restoring) saveSettingsTimer.restart() }
        function onHeightChanged() { trackWindowed(); if (!_restoring) saveSettingsTimer.restart() }
        function onVisibilityChanged() { trackWindowed(); if (!_restoring) saveSettingsTimer.restart() }
    }

    Timer {
        id: saveSettingsTimer
        interval: 1000
        repeat: false
        onTriggered: saveSettings()
    }

    function trackWindowed() {
        if (window.visibility === ApplicationWindow.Windowed)
            lastWindowed = Qt.rect(window.x, window.y, window.width, window.height)
    }

    function saveSettings() {
        if (window.visibility === ApplicationWindow.Windowed) {
            lastWindowed = Qt.rect(window.x, window.y, window.width, window.height)
            if (WindowPlacement.isReachable(window)) {
                Settings.windowX = window.x
                Settings.windowY = window.y
            }
            Settings.windowWidth = window.width
            Settings.windowHeight = window.height
            Settings.windowState = window.visibility
        } else if (window.visibility === ApplicationWindow.FullScreen
                   || window.visibility === ApplicationWindow.Maximized) {
            if (lastWindowed.width > 0 && lastWindowed.height > 0) {
                Settings.windowX = lastWindowed.x
                Settings.windowY = lastWindowed.y
                Settings.windowWidth = lastWindowed.width
                Settings.windowHeight = lastWindowed.height
            }
            Settings.windowState = window.visibility
        }
    }
}
