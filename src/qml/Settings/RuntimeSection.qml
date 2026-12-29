pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate
import "../Common"

Item {
    id: root

    property bool windowVisible: true
    signal edited()
    signal saveConfirmed()

    property var applySnapshot: null

    function takeApplySnapshot() {
        root.applySnapshot = {
            connectionMode: Settings.connectionMode,
            channel: RuntimeInstaller.channel,
            backend: RuntimeInstaller.backend,
            selectedRelease: RuntimeInstaller.selectedRelease
        }
    }

    function restoreApplySnapshot() {
        if (!root.applySnapshot)
            return
        Settings.setRuntimeModeForAllRoles(root.applySnapshot.connectionMode)
        RuntimeInstaller.channel = root.applySnapshot.channel
        RuntimeInstaller.backend = root.applySnapshot.backend
        RuntimeInstaller.selectedRelease = root.applySnapshot.selectedRelease
        rtTab.syncControls()
    }

    function beginSession() {
        root.takeApplySnapshot()
    }

    function loadValues() {
        rtTab.loadValues()
        launchTab.loadValues()
        Runtime.refreshSingleInstanceLock()
    }

    function confirmSave() {
        return launchTab.confirmSave()
    }

    function saveValues() {
        launchTab.saveValues()
        rtTab.saveValues()
        return true
    }

    function cancelValues() {
        root.restoreApplySnapshot()
        rtTab.loadValues()
        launchTab.loadValues()
    }

    function resetValues() {
        Settings.resetRuntimeDefaults()
        LaunchProfiles.resetToDefaults()
        rtTab.loadValues()
        launchTab.resetValues()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.spacing

        SettingsTabBar {
            id: tabBar
            Layout.fillWidth: true
            titles: [qsTr("Runtime"), qsTr("Launch parameters")]
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ScrollView {
                anchors.fill: parent
                visible: tabBar.currentIndex === 0
                contentWidth: availableWidth
                contentHeight: rtTab.implicitHeight
                ScrollBar.vertical.policy: ScrollBar.AsNeeded
                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

                RuntimeTab {
                    id: rtTab
                    width: parent.width
                    onEdited: root.edited()
                }
            }

            LaunchTab {
                id: launchTab
                anchors.fill: parent
                visible: tabBar.currentIndex === 1
                activeVisible: root.windowVisible && root.visible && tabBar.currentIndex === 1
                mode: Settings.connectionMode
                onEdited: root.edited()
                onSaveConfirmed: root.saveConfirmed()
            }
        }
    }
}
