// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import GpgFrontend.Mobile

// A destructive choice the profile loader cannot make alone: forcing a lock
// another process holds, or discarding the application key. The safe choice
// is the default; the destructive one has to be picked.
Alert {
    id: sheet

    readonly property var request: InteractionBridge.current
    readonly property bool forceUnlock: request.kind === "confirm_force_unlock"
    readonly property bool keyReset: request.kind === "confirm_key_reset"

    closePolicy: Popup.NoAutoClose
    visible: forceUnlock || keyReset
    title: forceUnlock ? qsTr("Profile already open") : qsTr("Reset the profile key?")

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        // The words scroll when the window has no room for all of them
        // (large German text on a small phone): the dialog stops at the
        // window's edge, and the choices below stay inside it.
        Flickable {
            id: words

            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: body.implicitHeight
            contentHeight: body.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            maximumFlickVelocity: Theme.flickVelocity
            flickDeceleration: Theme.flickDeceleration
            interactive: contentHeight > height
            ScrollIndicator.vertical: ScrollIndicator {}

            ColumnLayout {
                id: body

                width: words.width
                spacing: 8

                // The words come with the question, from the shell, the same
                // as the desktop's: why it usually happens, what to do
                // instead, and what forcing or resetting costs.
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
        }

        // At the right, side by side while they fit, one under the other
        // when they do not (large text, German); never past the dialog's
        // edge. Laid out from the right: the first is the right one.
        Flow {
            id: actions

            Layout.fillWidth: true
            layoutDirection: Qt.RightToLeft

            ActionButton {
                objectName: "destructiveChoice"
                width: Math.min(implicitWidth, actions.width)
                kind: "text"
                text: sheet.forceUnlock ? qsTr("Force open") : qsTr("Reset key")
                onClicked: InteractionBridge.answer(sheet.request.id, true)
            }

            ActionButton {
                objectName: "safeChoice"
                width: Math.min(implicitWidth, actions.width)
                kind: "text"
                // A forgotten PIN not reset goes back to the PIN.
                text: sheet.keyReset && sheet.request.reason === "pin_forgotten"
                      ? qsTr("Back") : qsTr("Quit")
                onClicked: InteractionBridge.decline(sheet.request.id)
            }
        }
    }
}
