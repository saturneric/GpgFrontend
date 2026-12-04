// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Dialogs
import QtQuick.Layouts
import GpgFrontend.Mobile

// Importing keys: from a file, or from what was copied, each a tap that
// imports at once -- no text to paste into a field first. The clipboard is
// read only on that tap, and its text never comes to this page. A key block
// the Text page hands over is imported as the sheet opens.
BottomSheet {
    id: sheet

    // Open; with @p text (a key block from the Text page), import it at once.
    function begin(text) {
        outcome.text = ""
        open()
        if ((text || "").trim().length > 0) importer.importText(text)
    }

    // Open and import the file at @p url (one in the Files page's list).
    function beginFile(url) {
        outcome.text = ""
        open()
        importer.importFile(url)
    }

    // A key package was asked for: its own sheet takes over.
    signal keyPackageRequested()

    objectName: "importSheet"
    title: qsTr("Import keys")
    interactive: !importer.busy

    function finished(imported) {
        const r = importer.result
        if (r.problem === "unreadable") {
            outcome.text = qsTr("This file could not be opened. Pick it again, "
                                + "or save it to the device first.")
        } else if (r.problem === "too_large") {
            outcome.text = qsTr("This file is too large to be a key file.")
        } else if (r.problem === "cancelled") {
            // A key backup whose code was not given: nothing to say.
            outcome.text = ""
        } else if (r.message !== undefined) {
            // A key backup that brought no keys in, in the words for why.
            outcome.text = r.message
        } else if (r.considered === undefined) {
            outcome.text = qsTr("No key could be read from this.")
        } else {
            outcome.text = Wording.importOutcome(r, imported)
            if (imported) KeyListController.refresh()
        }
    }

    function importClipboard() {
        // One import at a time: a second is not refused as an empty clipboard.
        if (importer.busy) return
        outcome.text = ""
        if (!importer.importClipboard())
            outcome.text = qsTr("The clipboard has no text to import. Copy a "
                                + "key first.")
    }

    KeyImportController {
        id: importer
    }

    // Signals named Signal... have no on-handler in QML.
    Component.onCompleted: importer.SignalFinished.connect(sheet.finished)

    // No name filters: Android's picker filters by MIME type, and it has none
    // that covers .asc, so a filter greys out the very files it names. What a
    // file holds is checked when it is read.
    OpenDialog {
        id: keyFile
        onAccepted: {
            outcome.text = ""
            importer.importFile(selectedFile)
        }
    }

    ListRow {
        objectName: "importFromFile"
        Layout.fillWidth: true
        Layout.leftMargin: -Theme.sheetPad
        Layout.rightMargin: -Theme.sheetPad
        leftPadding: Theme.sheetPad
        enabled: !importer.busy
        symbol: "note_add"
        symbolColor: Material.accentColor
        text: qsTr("From a file")
        detail: qsTr("A .asc or .gpg file with one or more keys.")
        onClicked: keyFile.open()
    }

    ListRow {
        objectName: "importFromClipboard"
        Layout.fillWidth: true
        Layout.leftMargin: -Theme.sheetPad
        Layout.rightMargin: -Theme.sheetPad
        Layout.topMargin: -Theme.gapSmall
        leftPadding: Theme.sheetPad
        enabled: !importer.busy
        symbol: "content_paste"
        symbolColor: Material.accentColor
        text: qsTr("From the clipboard")
        detail: qsTr("A key block you copied from somewhere else.")
        onClicked: sheet.importClipboard()
    }

    ListRow {
        objectName: "importFromKeyPackage"
        Layout.fillWidth: true
        Layout.leftMargin: -Theme.sheetPad
        Layout.rightMargin: -Theme.sheetPad
        Layout.topMargin: -Theme.gapSmall
        leftPadding: Theme.sheetPad
        enabled: !importer.busy
        symbol: "lock"
        symbolColor: Material.accentColor
        text: qsTr("From a key package")
        detail: qsTr("A .gfpack file exported by GpgFrontend, with its key file.")
        onClicked: {
            sheet.close()
            sheet.keyPackageRequested()
        }
    }

    Label {
        id: outcome
        objectName: "importOutcome"
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        visible: text.length > 0
    }

    // Made only while it can be seen: an import goes on when the sheet is
    // put away, and a BusyIndicator switched off out of sight kept the window
    // drawing frame after frame for good (as GenerateSheet's did).
    Loader {
        objectName: "importBusy"
        Layout.alignment: Qt.AlignHCenter
        active: importer.busy && sheet.opened
        visible: active
        sourceComponent: BusyIndicator {}
    }

    // No Close of its own: Back, a tap beside it or pulling it down put it
    // away, as every sheet does.
}
