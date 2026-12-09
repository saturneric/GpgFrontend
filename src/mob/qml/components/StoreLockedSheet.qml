// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import GpgFrontend.Mobile

// The profile key is sealed and the device's secure storage cannot answer
// right now, most often because the device is locked. Nothing is lost, so
// the only choices are to try again or to quit: never to reset, which would
// destroy a key that unlocking the device opens.
InteractionAlert {
    id: sheet

    readonly property bool storeLocked: request.kind === "store_locked"
    readonly property bool deviceLocked: request.device_locked === true

    visible: storeLocked
    title: deviceLocked ? qsTr("Unlock your device") : qsTr("Storage not responding")

    acceptName: "retryChoice"
    acceptText: qsTr("Retry")
    declineName: "quitChoice"
    declineText: qsTr("Quit")

    Label {
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        color: Material.secondaryTextColor
        text: (sheet.deviceLocked
               ? qsTr("The key that opens this profile is in the device's secure "
                      + "storage, which can only be used while the device is "
                      + "unlocked. Unlock your device, then tap Retry.")
               : qsTr("The key that opens this profile is in the device's secure "
                      + "storage, which is not responding right now. Tap Retry, or "
                      + "quit and try again later."))
              + "\n\n" + qsTr("Nothing has been lost.")
              // What the storage itself said, when it said anything.
              + ((sheet.request.detail || "").length > 0
                 ? "\n\n" + sheet.request.detail : "")
    }
}
