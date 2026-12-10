// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import GpgFrontend.Mobile

// A destructive choice the profile loader cannot make alone: forcing a lock
// another process holds, or discarding the application key. The safe choice
// is the default; the destructive one has to be picked.
InteractionAlert {
    id: sheet

    readonly property bool forceUnlock: request.kind === "confirm_force_unlock"
    readonly property bool keyReset: request.kind === "confirm_key_reset"

    visible: forceUnlock || keyReset
    title: forceUnlock ? qsTr("Profile already open") : qsTr("Reset the profile key?")

    acceptName: "destructiveChoice"
    acceptText: sheet.forceUnlock ? qsTr("Force open") : qsTr("Reset key")
    destructive: true
    // A reset is asked twice; the second time the safe choice takes the
    // place the reset had.
    acceptLeft: sheet.keyReset && sheet.request.again === true
    declineName: "safeChoice"
    // A forgotten PIN not reset goes back to the PIN.
    declineText: sheet.keyReset && sheet.request.reason === "pin_forgotten"
                 ? qsTr("Back") : qsTr("Quit")

    // The words come with the question, from the shell, the same as the
    // desktop's: why it usually happens, what to do instead, and what
    // forcing or resetting costs.
    Label {
        objectName: "confirmWords"
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        color: Material.secondaryTextColor
        text: (sheet.request.text || "").length > 0
              ? sheet.request.text
                + ((sheet.request.informative || "").length > 0
                   ? "\n\n" + sheet.request.informative : "")
                + ((sheet.request.detail || "").length > 0
                   ? "\n\n" + sheet.request.detail : "")
              // A forgotten PIN: asked for, so only the cost.
              : qsTr("The key that encrypts this profile cannot be unlocked. "
                     + "Resetting it makes everything it protected "
                     + "permanently unreadable.")
    }

    // The profile, and who holds it.
    Repeater {
        model: sheet.forceUnlock ? (sheet.request.rows || []) : []

        Fact {
            title: modelData.caption
            value: modelData.value
        }
    }

    Label {
        objectName: "confirmNote"
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        visible: text.length > 0
        color: Material.secondaryTextColor
        text: sheet.forceUnlock ? (sheet.request.note || "") : ""
    }
}
