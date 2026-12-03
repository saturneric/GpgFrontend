// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtTest
import GpgFrontend.Mobile

// How a page scrolls (PageScroller): it stops at its ends rather than being
// pulled past them, a page that fits does not move, and its fling is the
// one every list has, not Qt's slower default.
Item {
    id: root

    // Both pages side by side.
    width: 720
    height: 640

    Item {
        id: tallPage

        width: 360
        height: 640

        PageScroller {
            id: tallScroller

            ColumnLayout {
                width: tallScroller.availableWidth
                spacing: 0

                Repeater {
                    model: 40
                    Label {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 56
                        text: "Row " + index
                    }
                }
            }
        }
    }

    Item {
        id: shortPage

        x: 360
        width: 360
        height: 640

        PageScroller {
            id: fitting

            ColumnLayout {
                width: fitting.availableWidth

                Label {
                    Layout.fillWidth: true
                    text: "One line"
                }
            }
        }
    }

    TestCase {
        name: "PageScroller"
        when: windowShown

        // Drags a page by a finger (touch, as on a phone) from one height
        // to another, a step a frame, and gives where its content went
        // while the finger was on it: the least and the most of contentY.
        function drag(page, flick, fromY, toY) {
            const step = toY > fromY ? 20 : -20
            let least = flick.contentY
            let most = flick.contentY
            touchEvent(page).press(0, page, 180, fromY).commit()
            for (let y = fromY + step; step > 0 ? y <= toY : y >= toY; y += step) {
                wait(16)
                touchEvent(page).move(0, page, 180, y).commit()
                least = Math.min(least, flick.contentY)
                most = Math.max(most, flick.contentY)
            }
            touchEvent(page).release(0, page, 180, toY).commit()
            tryVerify(() => !flick.moving)
            return {"least": least, "most": most}
        }

        function cleanup() {
            tallScroller.contentItem.contentY = tallScroller.contentItem.originY
        }

        function test_its_fling_is_the_shared_one() {
            const flick = tallScroller.contentItem
            compare(flick.boundsBehavior, Flickable.StopAtBounds)
            compare(flick.maximumFlickVelocity, Theme.flickVelocity)
            compare(flick.flickDeceleration, Theme.flickDeceleration)
            // Faster than Qt's own (2500), which a fast swipe outruns.
            verify(Theme.flickVelocity > 2500)
        }

        function test_it_is_not_pulled_past_its_top() {
            const flick = tallScroller.contentItem
            tryVerify(() => flick.contentHeight > flick.height)
            const went = drag(tallPage, flick, 100, 500)
            compare(went.least, flick.originY)
        }

        function test_it_is_not_pulled_past_its_end() {
            const flick = tallScroller.contentItem
            tryVerify(() => flick.contentHeight > flick.height)
            const end = flick.originY + flick.contentHeight - flick.height
            flick.contentY = end
            const went = drag(tallPage, flick, 500, 100)
            compare(went.most, end)
        }

        function test_a_page_that_fits_does_not_move() {
            const flick = fitting.contentItem
            verify(flick.contentHeight <= flick.height)
            const went = drag(shortPage, flick, 100, 500)
            compare(went.least, flick.originY)
            compare(went.most, flick.originY)
        }
    }
}
