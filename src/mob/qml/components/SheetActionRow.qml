// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import GpgFrontend.Mobile

// One thing a sheet offers to do to what it shows: a row from edge to edge
// of the sheet, still while the sheet is busy, that closes the sheet once
// tapped.
ListRow {
    // The sheet the row is in: one with a busy flag.
    required property var host

    Layout.fillWidth: true
    Layout.leftMargin: -Theme.sheetPad
    Layout.rightMargin: -Theme.sheetPad
    leftPadding: Theme.sheetPad
    symbolColor: Material.foreground
    enabled: !host.busy
    onClicked: host.close()
}
