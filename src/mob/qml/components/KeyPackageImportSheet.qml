// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import GpgFrontend.Mobile

// Importing a key package, in the desktop wizard's steps: the files, the
// PIN, then which of the keys inside. The package and its key file are
// picked together (a phone's picker cannot look beside a file for the
// other); a plain package opens with its key instead of a PIN, and one of
// public keys only with nothing, skipping that step. Nothing is imported
// before the last step, and Back goes one step back.
BottomSheet {
    id: sheet

    // 0 the files, 1 the PIN, 2 the keys, 3 what was imported.
    property int step: 0
    readonly property bool busy: importer.busy
    readonly property bool plain: !importer.needsKeyFile
    // Opens with nothing: Next opens it, and the PIN step is skipped.
    readonly property bool publicOnly: !importer.needsUnlock

    // Open at the first step, nothing chosen.
    function begin() {
        importer.reset()
        step = 0
        clearSecret()
        unlockProblem.text = ""
        importProblem.text = ""
        outcome.text = ""
        open()
    }

    // Open with files already at hand (the Files page's), read at once.
    function beginWith(urls) {
        begin()
        importer.choose(urls)
    }

    function clearSecret() {
        secret.text = ""
    }

    function unlock() {
        if (!canUnlock) return
        unlockProblem.text = ""
        importer.open(secret.text)
    }

    readonly property bool canUnlock: !busy && importer.filesReady
        && (secret.text.length > 0 || (plain && importer.plainKeyPicked))

    function packageOpened() {
        clearSecret()
        importProblem.text = ""
        step = 2
    }

    function openFailed(message, retryPin) {
        unlockProblem.text = message
        if (retryPin) {
            clearSecret()
            secret.forceActiveFocus()
        }
    }

    function importFinished(imported, error) {
        if (error.length > 0) {
            importProblem.text = error
            return
        }
        outcome.text = Wording.importOutcome(importer.result, imported)
        if (imported) KeyListController.refresh()
        step = 3
    }

    objectName: "keyPackageImportSheet"
    title: qsTr("Import a key package")
    description: step === 0
                 ? (sheet.publicOnly
                    ? qsTr("Step 1 of 2. This package holds public keys only. "
                           + "It needs no key file and no PIN.")
                    : qsTr("Step 1 of 3. Choose the key package and the key file "
                           + "that came with it. You can pick both at once."))
                 : step === 1
                   ? (sheet.plain
                      ? qsTr("Step 2 of 3. Enter the key that was shown when "
                             + "the package was exported. It starts with gfkp3:.")
                      : qsTr("Step 2 of 3. Enter the PIN that protects the key "
                             + "file. It was chosen when the package was "
                             + "exported. Nothing is imported yet."))
                   : step === 2
                     ? (sheet.publicOnly
                        ? qsTr("Step 2 of 2. These keys are in the package. "
                               + "Untick any you do not want to import.")
                        : qsTr("Step 3 of 3. These keys are in the package. "
                               + "Untick any you do not want to import."))
                     : ""
    interactive: !busy
    expandable: step === 2
    listMode: step === 2

    stepBack: function() {
        if (step === 1) {
            clearSecret()
            unlockProblem.text = ""
            step = 0
            return true
        }
        if (step === 2) {
            importer.closePackage()
            importProblem.text = ""
            step = sheet.publicOnly ? 0 : 1
            return true
        }
        return false
    }

    // Whichever way it goes, nothing typed or opened stays behind.
    onClosed: {
        clearSecret()
        importer.reset()
    }

    // A PIN or key being typed: kept out of screenshots, as a passphrase is.
    SecureWindowGuard {
        active: sheet.visible && sheet.step === 1
    }

    KeyPackageImportController {
        id: importer
    }

    // Signals named Signal... have no on-handler in QML.
    Component.onCompleted: {
        importer.SignalOpened.connect(sheet.packageOpened)
        importer.SignalOpenFailed.connect(sheet.openFailed)
        importer.SignalFinished.connect(sheet.importFinished)
        InteractionBridge.SignalWipeSecretInputs.connect(sheet.clearSecret)
    }
    // The bridge outlives the sheet: let go of it with the sheet.
    Component.onDestruction: InteractionBridge.SignalWipeSecretInputs.disconnect(sheet.clearSecret)

    // Several at once: the package and its key file. No name filters: the
    // picker filters by MIME type, and has none for these files.
    OpenDialog {
        id: picker
        multiple: true
        onAccepted: importer.choose(selectedFiles)
    }

    // ---- Step 1: the files

    ListRow {
        objectName: "keyPackageFile"
        Layout.fillWidth: true
        Layout.leftMargin: -Theme.sheetPad
        Layout.rightMargin: -Theme.sheetPad
        leftPadding: Theme.sheetPad
        visible: sheet.step === 0
        enabled: !sheet.busy
        symbol: "key"
        symbolColor: Material.accentColor
        text: qsTr("Key package")
        detail: importer.packageName.length > 0 ? importer.packageName
                                                : qsTr("Not chosen yet")
        onClicked: picker.open()
    }

    ListRow {
        objectName: "keyPackageKeyFile"
        Layout.fillWidth: true
        Layout.leftMargin: -Theme.sheetPad
        Layout.rightMargin: -Theme.sheetPad
        Layout.topMargin: -Theme.gapSmall
        leftPadding: Theme.sheetPad
        visible: sheet.step === 0 && importer.packageName.length > 0
                 && !sheet.publicOnly
        enabled: !sheet.busy
        symbol: "lock"
        symbolColor: Material.accentColor
        text: qsTr("Key file")
        detail: importer.keyFileName.length > 0
                ? importer.keyFileName
                : sheet.plain ? qsTr("Not needed: you can type the key next")
                              : qsTr("Not chosen yet")
        onClicked: picker.open()
    }

    ProblemLabel {
        objectName: "keyPackageFilesProblem"
        visible: sheet.step === 0 && text.length > 0
        text: importer.problem
    }

    // ---- Step 2: the PIN, or a plain package's key

    SecretField {
        id: secret
        objectName: "keyPackageSecret"
        Layout.fillWidth: true
        visible: sheet.step === 1
        placeholderText: sheet.plain ? "gfkp3:..." : qsTr("PIN")
        onTextEdited: unlockProblem.text = ""
        onAccepted: sheet.unlock()
    }

    Label {
        Layout.fillWidth: true
        visible: sheet.step === 1 && sheet.plain && importer.plainKeyPicked
        wrapMode: Text.Wrap
        color: Material.secondaryTextColor
        text: qsTr("The key file you picked opens it. To use another key, "
                   + "enter it here.")
    }

    ProblemLabel {
        id: unlockProblem
        objectName: "keyPackageUnlockProblem"
        // On the files step too for a package that opens from there.
        visible: (sheet.step === 1 || (sheet.step === 0 && sheet.publicOnly))
                 && text.length > 0
    }

    // ---- Step 3: the keys

    Label {
        objectName: "keyPackageUnprotected"
        Layout.fillWidth: true
        visible: sheet.step === 2 && importer.unprotected
        wrapMode: Text.Wrap
        color: Theme.warning
        text: qsTr("The private keys in this package have no passphrase. Set "
                   + "one after importing them, in each key's details.")
    }

    // Keys the header counts and nobody could read: said, not dropped quietly.
    Label {
        objectName: "keyPackageUnreadable"
        Layout.fillWidth: true
        visible: sheet.step === 2 && text.length > 0
        wrapMode: Text.Wrap
        color: Theme.warning
        text: importer.unreadableText
    }

    RowLayout {
        Layout.fillWidth: true
        visible: sheet.step === 2
        spacing: Theme.gapSmall

        Label {
            objectName: "keyPackageSelection"
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: Material.secondaryTextColor
            text: importer.selectionText
        }

        ActionButton {
            kind: "text"
            text: importer.selectedCount < importer.keys.length
                  ? qsTr("Select all") : qsTr("Select none")
            enabled: !sheet.busy
            onClicked: importer.selectAll(importer.selectedCount < importer.keys.length)
        }
    }

    // Only the rows in view are made: a package may hold many keys.
    ListView {
        id: keyList

        objectName: "keyPackageKeys"
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.leftMargin: -Theme.sheetPad
        Layout.rightMargin: -Theme.sheetPad
        Layout.preferredHeight: Math.max(contentHeight, Theme.touch * 2) + bottomMargin
        Layout.minimumHeight: Theme.touch * 2
        visible: sheet.step === 2
        model: sheet.step === 2 ? importer.keys : []
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        maximumFlickVelocity: Theme.flickVelocity
        flickDeceleration: Theme.flickDeceleration
        bottomMargin: Theme.gapSmall
        ScrollIndicator.vertical: ScrollIndicator {}

        delegate: ListRow {
            id: keyRow

            required property var modelData

            width: ListView.view.width
            leftPadding: Theme.sheetPad
            enabled: !sheet.busy
            // What importing it would bring here, first, never cut off; then
            // the address and key ID, which tell two keys of one name apart.
            text: modelData.name || modelData.email || modelData.id
            detail: modelData.status + "\n"
                    + [modelData.email, modelData.id].filter(s => s.length > 0).join(" · ")
            detailLines: 3
            onClicked: importer.setSelected(modelData.fpr, !modelData.selected)

            leading: CheckBox {
                objectName: "keyPackageKey_" + keyRow.modelData.id
                checked: keyRow.modelData.selected
                onToggled: importer.setSelected(keyRow.modelData.fpr, checked)
                Accessible.name: qsTr("Import %1").arg(keyRow.text)
            }
        }
    }

    // ---- Done

    Label {
        id: outcome
        objectName: "keyPackageOutcome"
        Layout.fillWidth: true
        visible: sheet.step === 3 && text.length > 0
        wrapMode: Text.Wrap
    }

    // Made only while it can be seen (ImportSheet's reason).
    Loader {
        objectName: "keyPackageBusy"
        Layout.alignment: Qt.AlignHCenter
        active: sheet.busy && sheet.opened
        visible: active
        sourceComponent: BusyIndicator {}
    }

    // Why the import did not run, in sight above the buttons.
    status: ProblemLabel {
        id: importProblem
        objectName: "keyPackageImportProblem"
        visible: sheet.step === 2 && text.length > 0
    }

    footer: [
        Item {
            Layout.fillWidth: true
        },
        ActionButton {
            objectName: "keyPackageBack"
            kind: "text"
            visible: sheet.step === 1 || sheet.step === 2
            enabled: !sheet.busy
            text: qsTr("Back")
            onClicked: sheet.stepBack()
        },
        ActionButton {
            objectName: "keyPackageNext"
            visible: sheet.step === 0
            enabled: !sheet.busy && importer.filesReady
            text: qsTr("Next")
            onClicked: {
                unlockProblem.text = ""
                if (sheet.publicOnly) {
                    importer.open("")
                    return
                }
                sheet.step = 1
                secret.forceActiveFocus()
            }
        },
        ActionButton {
            objectName: "keyPackageOpen"
            visible: sheet.step === 1
            enabled: sheet.canUnlock
            text: qsTr("Open")
            onClicked: sheet.unlock()
        },
        ActionButton {
            objectName: "keyPackageImport"
            visible: sheet.step === 2
            enabled: !sheet.busy && importer.selectedCount > 0
            text: qsTr("Import")
            onClicked: {
                importProblem.text = ""
                importer.importSelected()
            }
        },
        ActionButton {
            objectName: "keyPackageDone"
            visible: sheet.step === 3
            text: qsTr("Done")
            onClicked: sheet.close()
        }
    ]
}
