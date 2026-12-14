// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtTest
import GpgFrontend.Mobile

// How much of the window the keyboard covers, which decides whether the
// sections' bar is shown.
TestCase {
    name: "Theme"

    function test_a_hidden_keyboard_covers_nothing() {
        compare(Theme.keyboardCover(false, Qt.rect(0, 1200, 1080, 1200), 800, 3), 0)
    }

    function test_a_docked_keyboard_covers_its_height() {
        // 2400 device pixels at 3x: an 800 high window, the lower 400 of it.
        compare(Theme.keyboardCover(true, Qt.rect(0, 1200, 1080, 1200), 800, 3), 400)
    }

    function test_no_keyboard_on_screen_covers_nothing() {
        // A hardware keyboard: the input method is visible, its rectangle
        // empty. Counted from y = 0 this used to cover the whole window.
        compare(Theme.keyboardCover(true, Qt.rect(0, 0, 0, 0), 800, 3), 0)
    }

    function test_never_more_than_the_keyboard_itself() {
        // A floating keyboard high up in the window.
        compare(Theme.keyboardCover(true, Qt.rect(0, 300, 900, 600), 800, 3), 200)
    }

    // The operations wear the desktop toolbar's icons.
    // A size reads as the desktop's: in 1024s, one decimal, not the
    // thousands the phone used to count in (2,000,000 bytes were "2.0 MB").
    function test_a_size_reads_as_on_the_desktop() {
        verify(/^1[.,]9 MB$/.test(Theme.fileSize(2000000)), Theme.fileSize(2000000))
        verify(/^1[.,]5 kB$/.test(Theme.fileSize(1536)), Theme.fileSize(1536))
        verify(/^3[.,]0 GB$/.test(Theme.fileSize(3 * 1024 * 1024 * 1024)),
               Theme.fileSize(3 * 1024 * 1024 * 1024))
        verify(Theme.fileSize(500).startsWith("500 "), Theme.fileSize(500))
    }

    // The tick on a chosen category colour stands out at least 3:1 on every
    // ready-made colour (KeyCategoryPresetColors), the light ones too.
    function test_a_swatch_s_mark_stands_out_on_every_preset() {
        const presets = ["#ef4444", "#f97316", "#f59e0b", "#eab308", "#84cc16",
                         "#22c55e", "#10b981", "#14b8a6", "#06b6d4", "#0ea5e9",
                         "#3b82f6", "#6366f1", "#8b5cf6", "#a855f7", "#d946ef",
                         "#ec4899", "#f43f5e", "#92400e", "#1e3a8a", "#78716c"]
        for (const color of presets) {
            const mark = Theme.markOn(color)
            verify(Theme.contrast(mark, color) >= 3, color + " " + mark)
        }
        // White stays where it already stood out, as on the dark ones.
        compare(Theme.markOn("#1e3a8a"), "white")
        compare(Theme.markOn("#ef4444"), "white")
        compare(Theme.markOn("#eab308"), "#212121")
        compare(Math.round(Theme.contrast("white", "black")), 21)
    }

    function test_operations_have_the_desktop_s_icons() {
        compare(Theme.operationIcon("encrypt"), "qrc:/icons/lock.png")
        compare(Theme.operationIcon("decrypt"), "qrc:/icons/unlock.png")
        compare(Theme.operationIcon("sign"), "qrc:/icons/signature.png")
        compare(Theme.operationIcon("verify"), "qrc:/icons/verify.png")
        compare(Theme.operationIcon("nothing"), "")
    }
}
