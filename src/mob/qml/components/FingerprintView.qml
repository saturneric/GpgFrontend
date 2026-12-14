// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import GpgFrontend.Mobile

// A whole fingerprint, in the groups the desktop shows (fours for a v4 key,
// fives for a v6 one), in rows as even as they can be: five groups to a row
// for a v4 key (its two halves, as `gpg --fingerprint` splits it), seven and
// six for a v6 key's thirteen, as the desktop splits it -- two rows on a
// phone too, in a smaller type, never smaller than identifiers are shown
// elsewhere; more rows only where the width or the text size leaves no room
// even so -- never a row cut off or scrolled sideways. A button copies it
// whole, without the spaces.
ColumnLayout {
    id: view

    property string fingerprint
    property string title: qsTr("Fingerprint")

    readonly property var groups: KeyListController.fingerprintGroups(fingerprint)
    // The room beside the copy button, and a gap each side of the spacer
    // before it.
    readonly property real room: view.width - copyButton.implicitWidth
                                 - 2 * groupRow.spacing
    // How wide k groups are at the pixel size s: the type is monospaced, so
    // a group's width grows with the size (measured as a label is laid out,
    // a pixel more for each column's rounding); the gap between groups is
    // 0.6 of the size.
    function rowWidth(k, s) {
        const group = Math.ceil(groupWidth.implicitWidth * s / Theme.bodySize) + 1
        return k * group + (k - 1) * Math.round(s * 0.6)
    }
    // How many groups a row takes for a fingerprint in @p rows rows: as
    // even as they can be, the first the longest.
    function rowsOf(rows) {
        return Math.ceil(groups.length / rows)
    }
    // The groups' size: the text's own, unless a v6 key's two rows need
    // smaller -- then the largest that fits, down to the label size; below
    // that, the text's own again, and more rows.
    readonly property int groupSize: {
        if (groups.length <= 10) return Theme.bodySize
        for (let s = Theme.bodySize; s >= Theme.labelSize; --s) {
            if (rowWidth(rowsOf(2), s) <= room) return s
        }
        return Theme.bodySize
    }
    // How many groups a row takes: the most of these that fits, tried in
    // order -- a v4 key's ten in two rows of five (four would leave two
    // alone), else the fewest rows that fit (a v6 key's thirteen: seven and
    // six, then five, five and three).
    readonly property int perRow: {
        const n = groups.length
        const tried = []
        if (n === 10) tried.push(5, 2, 1)
        else for (let rows = 2; rows <= n; ++rows) tried.push(rowsOf(rows))
        for (const k of tried) {
            if (rowWidth(k, groupSize) <= room) return k
        }
        return 1
    }

    spacing: 2

    OutputActions {
        id: output
    }

    Label {
        Layout.fillWidth: true
        text: view.title
        color: Material.secondaryTextColor
        font.pixelSize: Theme.labelSize
    }

    // The longest group as the grid lays it out, at the text's own size:
    // measured, never shown.
    Label {
        id: groupWidth
        visible: false
        Layout.preferredWidth: 0
        Layout.preferredHeight: 0
        font.family: Theme.mono
        font.pixelSize: Theme.bodySize
        text: "0".repeat(Math.max(4, view.groups.length > 0 ? view.groups[0].length : 4))
    }

    // The groups, and beside them the button that copies them: no row of
    // its own for the button.
    RowLayout {
        id: groupRow

        Layout.fillWidth: true
        spacing: Theme.gapSmall

        GridLayout {
            id: grid

            objectName: "fingerprint"
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            columns: view.perRow
            columnSpacing: Math.round(view.groupSize * 0.6)
            rowSpacing: 2
            Accessible.role: Accessible.StaticText
            Accessible.name: qsTr("Fingerprint %1").arg(view.groups.join(" "))

            Repeater {
                model: view.groups

                Label {
                    required property string modelData
                    Layout.alignment: Qt.AlignLeft
                    text: modelData
                    font.family: Theme.mono
                    font.pixelSize: view.groupSize
                }
            }
        }

        // The button at the right edge, apart from the groups: a layout
        // whose children do not fill is no wider than they are.
        Item {
            Layout.fillWidth: true
        }

        BarButton {
            id: copyButton

            objectName: "copyFingerprint"
            Layout.alignment: Qt.AlignVCenter
            text: qsTr("Copy the fingerprint")
            icon.source: Theme.icon("content_copy")
            onClicked: {
                output.copy(view.fingerprint.replace(/\s+/g, ""), false)
                copiedTip.open()
            }

            // Said for a moment, then gone by itself.
            ToolTip {
                id: copiedTip

                objectName: "fingerprintCopied"
                text: qsTr("Copied.")
                timeout: 1500
            }
        }
    }
}
