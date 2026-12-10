// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import GpgFrontend.Mobile

// What a profile needs from the person at hand: a new profile's name, the
// passphrase that seals an export (typed twice), the one that opens an
// import, or the name an import is added under.
BottomSheet {
    id: sheet

    property ProfilesController profiles
    // "create", "export", "import" or "name" (an import's).
    property string mode: "create"
    readonly property bool naming: mode === "create" || mode === "name"
    readonly property bool busy: profiles !== null && profiles.busy
    readonly property int minLength: profiles ? profiles.minPassphraseLength : 8

    // The name or the passphrase was taken: the page goes on.
    signal accepted(string value)
    // Closed without it.
    signal dismissed()

    property bool taken: false

    // A package's passphrase being typed: kept out of screenshots, as a
    // key's passphrase is.
    SecureWindowGuard {
        active: sheet.visible && !sheet.naming
    }

    function begin(how, error) {
        mode = how
        name.text = ""
        secret.text = ""
        confirm.text = ""
        problem.text = error || ""
        taken = false
        open()
    }

    // An import's name, @p offered already typed; @p error says why the
    // last one was not taken.
    function askName(offered, error) {
        begin("name", error)
        name.text = offered
    }

    // Ready to type once the sheet is up, not before (the focus went back
    // to the page as another sheet closed).
    onOpened: {
        if (naming) name.forceActiveFocus()
        else secret.forceActiveFocus()
    }

    // Says why the sheet cannot go on, here, or goes on.
    function submit() {
        // A second tap while it slides away: already done.
        if (taken) return
        let why = ""
        if (naming) {
            why = profiles.nameProblem(name.text)
        } else if (mode === "export") {
            // Characters, as the desktop counts them: an emoji is one.
            const length = profiles ? profiles.secretLength(secret.text)
                                    : secret.text.length
            if (length < minLength)
                why = qsTr("Use at least %n characters.", "", minLength)
            else if (secret.text !== confirm.text)
                why = qsTr("The two passphrases are not the same.")
        } else if (secret.text.length === 0) {
            why = qsTr("Enter the passphrase.")
        }
        problem.text = why
        if (why.length > 0) return
        const value = naming ? name.text : secret.text
        secret.text = ""
        confirm.text = ""
        taken = true
        close()
        accepted(value)
    }

    objectName: "profileSheet"
    interactive: !busy
    title: mode === "create" ? qsTr("New profile")
         : mode === "export" ? qsTr("Export this profile")
         : mode === "name" ? qsTr("Name the imported profile")
         : qsTr("Open the profile file")
    description: mode === "create"
                 ? qsTr("A profile has its own keys and settings. The new one "
                        + "starts empty.")
                 : mode === "export"
                   ? qsTr("The file holds your keys and settings, sealed with "
                          + "this passphrase. Without it, the file cannot be "
                          + "opened, and it cannot be recovered.")
                   : mode === "name"
                     ? qsTr("What should it be called on this phone?")
                     : qsTr("Enter the passphrase the file was sealed with.")

    // Typed secrets never stay behind in a closed sheet.
    onClosed: {
        secret.text = ""
        confirm.text = ""
        if (!taken) dismissed()
    }

    TextField {
        id: name
        objectName: "profileName"
        Layout.fillWidth: true
        visible: sheet.naming
        placeholderText: qsTr("Name, for example Work")
        maximumLength: 64
        onTextEdited: problem.text = ""
        onAccepted: sheet.submit()
    }

    SecretField {
        id: secret
        objectName: "profileSecret"
        Layout.fillWidth: true
        visible: !sheet.naming
        placeholderText: qsTr("Passphrase")
        onTextEdited: problem.text = ""
        onAccepted: sheet.mode === "export" ? confirm.forceActiveFocus()
                                            : sheet.submit()
    }

    SecretField {
        id: confirm
        objectName: "profileConfirm"
        Layout.fillWidth: true
        visible: sheet.mode === "export"
        placeholderText: qsTranslate("PassphraseSheet", "Repeat the passphrase")
        onTextEdited: problem.text = ""
        onAccepted: sheet.submit()
    }

    ProblemLabel {
        id: problem
        objectName: "profileProblem"
    }

    footer: [
        Item {
            Layout.fillWidth: true
        },
        ActionButton {
            kind: "text"
            text: qsTr("Cancel")
            onClicked: sheet.close()
        },
        ActionButton {
            objectName: "profileSubmit"
            text: sheet.mode === "create" ? qsTr("Create")
                : sheet.mode === "export" ? qsTr("Choose where")
                : qsTr("Import")
            enabled: !sheet.busy
            onClicked: sheet.submit()
        }
    ]
}
