// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import GpgFrontend.Mobile

// A page that scrolls as a whole: settings, facts, a form. It fills the
// page and scrolls only up and down; it stops at its ends rather than being
// pulled past them, and a page that fits does not move at all. Its fling
// is the one every list has (Theme.flickVelocity).
ScrollView {
    id: scroller

    anchors.fill: parent
    // Under the bar, which takes the page's colour, nothing shows.
    clip: true
    contentWidth: availableWidth
    // Sized by the page, never the other way round: Material's Page takes
    // its implicit width from its content.
    implicitWidth: 0

    // The Flickable the ScrollView makes for its content.
    Binding {
        target: scroller.contentItem
        property: "boundsBehavior"
        value: Flickable.StopAtBounds
    }
    Binding {
        target: scroller.contentItem
        property: "maximumFlickVelocity"
        value: Theme.flickVelocity
    }
    Binding {
        target: scroller.contentItem
        property: "flickDeceleration"
        value: Theme.flickDeceleration
    }
}
