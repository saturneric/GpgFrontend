// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import GpgFrontend.Mobile

// A question the profile loader asks (InteractionBridge's current request)
// that only its two answers close. What is put inside is its words, in a
// column; the answers are the two buttons at its foot.
Alert {
    id: alert

    readonly property var request: InteractionBridge.current
    // The words, laid out one under the other.
    default property alias words: body.data
    // The answer that goes ahead (InteractionBridge.answer()), and its name.
    property string acceptText
    property string acceptName
    // The one that does not (InteractionBridge.decline()), and its name.
    property string declineText
    property string declineName

    closePolicy: Popup.NoAutoClose

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        // The words scroll when the window has no room for all of them
        // (large German text on a small phone): the dialog stops at the
        // window's edge, and the choices below stay inside it.
        Flickable {
            id: scroller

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

                width: scroller.width
                spacing: 8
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
                objectName: alert.acceptName
                width: Math.min(implicitWidth, actions.width)
                kind: "text"
                text: alert.acceptText
                onClicked: InteractionBridge.answer(alert.request.id, true)
            }

            ActionButton {
                objectName: alert.declineName
                width: Math.min(implicitWidth, actions.width)
                kind: "text"
                text: alert.declineText
                onClicked: InteractionBridge.decline(alert.request.id)
            }
        }
    }
}
