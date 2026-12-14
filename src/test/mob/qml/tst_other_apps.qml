// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtTest
import GpgFrontend.Mobile

// Other apps' use of the keys: one switch for all of them, and the apps
// allowed, none to begin with. (Turning it off and taking an app back need a
// profile: OpenPgpApiAppsTest.)
Item {
    id: root

    width: 400
    height: 800

    OtherAppsPage {
        id: page
        anchors.fill: parent
    }

    OtherAppsController {
        id: apps
    }

    TestCase {
        name: "OtherApps"
        when: windowShown

        function findByName(parent, name) {
            for (let i = 0; i < parent.children.length; ++i) {
                const child = parent.children[i]
                if (child.objectName === name) return child
                const found = findByName(child, name)
                if (found) return found
            }
            return null
        }

        function test_none_allowed_says_how_one_is() {
            compare(apps.apps.length, 0)
            const none = findByName(page, "noOtherApps")
            verify(none !== null)
            verify(none.visible)
            verify(none.text.length > 0)
        }

        // On unless turned off, and said so beside its words.
        function test_the_switch_shows_what_is_in_effect() {
            const row = findByName(page, "otherAppsEnabled")
            verify(row !== null)
            verify(apps.enabled)
            verify(row.text.length > 0)
            verify(row.detail.length > 0)
        }

        // One control for TalkBack, its state said with its name: the row
        // is checkable and checked as the setting is, the switch beside it
        // only drawn. (A tap turning it over needs a profile, as above.)
        function test_the_row_is_the_switch() {
            const row = findByName(page, "otherAppsEnabled")
            verify(row.checkable)
            compare(row.checked, apps.enabled)
            const findSwitch = (item) => {
                for (let i = 0; i < item.children.length; ++i) {
                    const child = item.children[i]
                    if (child instanceof Switch) return child
                    const found = findSwitch(child)
                    if (found) return found
                }
                return null
            }
            const drawn = findSwitch(row)
            verify(drawn !== null)
            verify(drawn.Accessible.ignored)
        }
    }
}
