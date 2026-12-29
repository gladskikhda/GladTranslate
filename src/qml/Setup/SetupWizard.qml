pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import GladTranslate
import "../Common"

Dialog {
    id: wizard
    modal: true
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 720
    height: {
        const maxH = Overlay.overlay ? Math.max(320, Overlay.overlay.height - 24) : 520
        return Math.min(maxH, Math.max(520, implicitHeight))
    }
    title: qsTr("Setup")
    closePolicy: (wizard.currentStep === stepCheck && stepCheck.chainBusy)
                 ? Popup.NoAutoClose
                 : (Popup.CloseOnEscape | Popup.CloseOnPressOutside)

    property int current: 0
    property bool completed: false
    property bool dismissed: false
    property string initialConnectionMode: ""
    property var initialRoleModes: ({})
    property list<Item> steps: []
    property var missingChoices: []

    readonly property int lastStep: steps.length - 1
    readonly property var currentStep: steps.length ? steps[current] : null
    readonly property bool canProceed: !!(currentStep && currentStep.complete)
    readonly property bool canGoBack: current > 0

    function rebuildSteps() {
        const choice = stepWelcome.choice
        if (choice === 1)
            steps = [stepWelcome, stepExternal]
        else
            steps = [stepWelcome, stepHardware, stepCheck]
    }

    function startWizard() {
        wizard.completed = false
        wizard.dismissed = false
        wizard.initialConnectionMode = Settings.connectionMode
        const roleModes = {}
        const roles = Settings.taskRoles
        for (let i = 0; i < roles.length; ++i)
            roleModes[roles[i]] = Settings.runtimeModeForRole(roles[i])
        wizard.initialRoleModes = roleModes
        wizard.missingChoices = []
        stepWelcome.choice = -1
        rebuildSteps()
        wizard.current = 0
        Settings.setupDismissed = false
        SelfTest.resetSelfTest()
        RuntimeInstaller.rescanInstalledBuilds()
        wizard.open()
    }

    function dismissWizard() {
        if (wizard.completed || wizard.dismissed)
            return
        wizard.dismissed = true
        if (wizard.initialConnectionMode.length > 0)
            Settings.connectionMode = wizard.initialConnectionMode
        const roleModes = wizard.initialRoleModes || {}
        const roles = Settings.taskRoles
        for (let i = 0; i < roles.length; ++i) {
            const role = roles[i]
            if (roleModes[role] !== undefined)
                Settings.setRuntimeModeForRole(role, roleModes[role])
        }
        stepExternal.revertValues()
        Settings.setupDismissed = true
        if (wizard.opened)
            wizard.close()
    }

    function finishWizard() {
        if (wizard.currentStep === stepExternal)
            stepExternal.saveValues()
        wizard.completed = true
        Settings.setupVersion = 1
        Settings.setupDismissed = false
        Settings.forceSave()
        wizard.accept()
    }

    onCurrentChanged: {
        if (stepScroll.ScrollBar.vertical)
            stepScroll.ScrollBar.vertical.position = 0
    }

    Component.onCompleted: rebuildSteps()

    contentItem: ScrollView {
        id: stepScroll
        implicitHeight: wizard.currentStep ? wizard.currentStep.implicitHeight : 0
        clip: true
        contentWidth: availableWidth
        contentHeight: Math.max(availableHeight, wizard.currentStep ? wizard.currentStep.implicitHeight : 0)
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

        Item {
            width: stepScroll.availableWidth
            height: stepScroll.contentHeight

            StepWelcome {
                id: stepWelcome
                anchors.fill: parent
                visible: wizard.currentStep === stepWelcome
            }
            StepHardware {
                id: stepHardware
                anchors.fill: parent
                visible: wizard.currentStep === stepHardware
            }
            StepExternal {
                id: stepExternal
                anchors.fill: parent
                visible: wizard.currentStep === stepExternal
            }
            StepCheck {
                id: stepCheck
                anchors.fill: parent
                visible: wizard.currentStep === stepCheck
                missingChoices: wizard.missingChoices
                onModelsInstalled: wizard.missingChoices = []
            }
        }
    }

    footer: Rectangle {
        implicitHeight: footerRow.implicitHeight + 2 * Theme.spacingLarge
        color: Theme.surface

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: 1
            color: Theme.divider
        }

        RowLayout {
            id: footerRow
            anchors.fill: parent
            anchors.leftMargin: Theme.paddingWindow
            anchors.rightMargin: Theme.paddingWindow
            anchors.topMargin: Theme.spacingLarge
            anchors.bottomMargin: Theme.spacingLarge
            spacing: Theme.spacing

            LLOLabel {
                text: qsTr("Step %1 of %2").arg(wizard.current + 1)
                                             .arg(wizard.steps.length)
                font.pixelSize: Theme.captionSize
                color: Theme.textSecondary
            }
            LLOButton {
                text: qsTr("Skip")
                subtle: true
                enabled: !(wizard.currentStep === stepCheck && stepCheck.chainBusy)
                onClicked: wizard.dismissWizard()
            }
            Item { Layout.fillWidth: true }
            LLOButton {
                text: qsTr("Back")
                visible: wizard.canGoBack
                enabled: !(wizard.currentStep === stepCheck && stepCheck.chainBusy)
                onClicked: {
                    if (wizard.currentStep === stepExternal)
                        stepExternal.revertValues()
                    wizard.current = Math.max(0, wizard.current - 1)
                }
            }
            LLOButton {
                text: wizard.current === wizard.lastStep ? qsTr("Finish") : qsTr("Next")
                emphasis: true
                enabled: wizard.canProceed
                onClicked: {
                    if (wizard.current === wizard.lastStep) {
                        wizard.finishWizard()
                    } else {
                        wizard.rebuildSteps()
                        if (wizard.currentStep === stepHardware)
                            wizard.missingChoices = stepHardware.applyChoices()
                        wizard.current += 1
                    }
                }
            }
        }
    }

    onClosed: wizard.dismissWizard()
}
