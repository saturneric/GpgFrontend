// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import GpgFrontend.Mobile

// The person's own note on a key or a key group, the desktop's Notes tab: a box to type in,
// and nothing to press. Above it, for a key, the person's nickname for it; a
// key group has a name of theirs already. Both are kept shortly after the typing stops, and at the
// latest when a box is left, the page goes or the application is put away.
ColumnLayout {
    id: box

    // The key's, or a key group's id.
    property string fingerprint: ""
    property bool onGroup: false
    // The nickname as it is kept.
    property string nickname: ""
    // Where the notes are kept.
    property var store: KeyNotesController {}
    readonly property bool hasNote: area.text.trim().length > 0

    // Typed since it was last saved.
    property bool unsaved: false
    property bool nicknameUnsaved: false
    property bool loading: false
    // Whose note the box holds, and in which key database: until it is
    // saved, not the next key's.
    property string shownFor: ""
    property string shownIn: ""

    function load() {
        save()
        unsaved = false
        nicknameUnsaved = false
        loading = true
        shownFor = fingerprint
        shownIn = store.databaseId
        area.text = store.noteOf(fingerprint)
        area.cursorPosition = area.length
        nickname = onGroup ? "" : store.nicknameOf(fingerprint)
        nameField.text = nickname
        tooLong.visible = false
        loading = false
    }

    // Changed elsewhere: shown, unless something is being typed here.
    function readAgain() {
        if (shownIn !== store.databaseId) {
            load()
            return
        }
        // Not kept when it was due: the database was away.
        if ((unsaved || nicknameUnsaved) && !timer.running) save()
        if (!nicknameUnsaved && !onGroup) {
            nickname = store.nicknameOf(fingerprint)
            // Not under the fingers: a space just typed at the end is no part
            // of the name yet.
            if (!nameField.activeFocus) showNickname()
        }
        if (!unsaved) {
            const note = store.noteOf(fingerprint)
            const text = field.textIn(area.textDocument)
            // Blank text is kept as no note, and stays as it was typed.
            if (note !== text && (note !== "" || text.trim() !== "")) {
                loading = true
                area.text = note
                area.cursorPosition = area.length
                tooLong.visible = false
                loading = false
            }
        }
    }

    // As it was kept: nothing to save again.
    function showNickname() {
        loading = true
        nameField.text = nickname
        loading = false
    }

    function save() {
        timer.stop()
        // Each before its call: that tells every box, this one too, to read
        // again.
        if (unsaved) {
            unsaved = false
            if (!store.setNote(shownFor, field.textIn(area.textDocument), shownIn))
                unsaved = true
        }
        if (nicknameUnsaved) {
            nicknameUnsaved = false
            if (!store.setNickname(shownFor, nameField.text, shownIn))
                nicknameUnsaved = true
        }
    }

    spacing: 4

    onFingerprintChanged: load()
    Component.onCompleted: {
        store.SignalChanged.connect(box.readAgain)
        load()
    }
    Component.onDestruction: save()
    onVisibleChanged: if (!visible) save()

    // What a text field cannot do itself, whatever the store.
    KeyNotesController {
        id: field
    }

    Timer {
        id: timer
        interval: 1000
        onTriggered: box.save()
    }

    Connections {
        target: Qt.application
        function onStateChanged() {
            if (Qt.application.state === Qt.ApplicationActive) return
            // What the keyboard still holds back counts as typed.
            if (area.activeFocus || nameField.activeFocus) Qt.inputMethod.commit()
            box.save()
        }
    }

    TextField {
        id: nameField
        objectName: "keyNickname"
        Layout.fillWidth: true
        Layout.bottomMargin: 4
        visible: !box.onGroup
        maximumLength: box.store.maxNicknameLength
        // Read out by itself: with a name as well, TalkBack says it twice.
        placeholderText: qsTranslate("GpgFrontend::Shell::KeyPresentation", "Nickname")

        // Not textEdited: a tool that types for the person sets the text.
        onTextChanged: {
            if (box.loading) return
            box.nicknameUnsaved = true
            timer.restart()
        }
        onActiveFocusChanged: {
            if (activeFocus) return
            box.save()
            // As it was kept, once it is left.
            if (!box.nicknameUnsaved) box.showNickname()
        }
        onAccepted: focus = false
    }

    TextArea {
        id: area
        objectName: "keyNote"
        Layout.fillWidth: true
        wrapMode: TextEdit.Wrap
        // Plain text, whatever it looks like.
        textFormat: TextEdit.PlainText
        placeholderText: box.onGroup
                         ? qsTranslate("GpgFrontend::UI::KeyPairNotesTab",
                                       "What is this group for?")
                         : qsTranslate("GpgFrontend::UI::KeyPairNotesTab",
                                       "Who is this key from?")
        Accessible.name: qsTranslate("GpgFrontend::UI::KeyPairNotesTab", "Notes")

        onTextChanged: {
            if (box.loading) return
            // What was just put in ends at the cursor. Cutting changes the
            // text, which comes back here with one that fits.
            if (field.cutToLimit(textDocument, cursorPosition,
                                 box.store.maxLength)) {
                tooLong.visible = true
                return
            }
            if (length < box.store.maxLength - 1) tooLong.visible = false
            box.unsaved = true
            timer.restart()
        }
        onActiveFocusChanged: if (!activeFocus) box.save()
    }

    Label {
        id: tooLong
        objectName: "keyNoteTooLong"
        Layout.fillWidth: true
        visible: false
        wrapMode: Text.Wrap
        font.pixelSize: Theme.secondarySize
        color: Theme.warning
        text: qsTranslate("GpgFrontend::UI::KeyPairNotesTab",
                          "A note can have up to %1 characters. The rest was left out.")
              .arg(box.store.maxLength)
    }

    // What becomes of it, while there is nothing yet.
    Label {
        Layout.fillWidth: true
        visible: area.length === 0
        wrapMode: Text.Wrap
        font.pixelSize: Theme.secondarySize
        color: Material.secondaryTextColor
        text: box.onGroup
              ? qsTranslate("GpgFrontend::UI::KeyPairNotesTab",
                            "Notes stay in this profile.")
              : qsTranslate("GpgFrontend::UI::KeyPairNotesTab",
                            "Notes stay in this profile and are never part of the key.")
    }
}
