// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtTest
import GpgFrontend.Mobile

// The facts pages (build, engine, profile status): a row's sentence shows
// under it, a fallback is marked, a path is set in the mono face.
Item {
    id: root

    width: 360
    height: 640

    FactsPage {
        id: facts

        anchors.fill: parent
        title: "Status"
        sections: [{"title": "Needs Attention", "rows": [
                        {"id": "credential_store", "label": "System Credential Store",
                         "value": "Unavailable", "detail": "No D-Bus session.",
                         "degraded": true}]},
                    {"title": "At a Glance", "rows": [
                        {"id": "secure_level", "label": "Sicherheitsstufe",
                         "value": "Strong"},
                        {"id": "workspace", "label": "Workspace", "value": "None",
                         "dimmed": true},
                        {"label": "Profile ID", "value": "1b4e28ba", "mono": true}]}]
    }

    TestCase {
        name: "Facts"
        when: windowShown

        function find(parent, name) {
            for (let i = 0; i < parent.children.length; ++i) {
                const child = parent.children[i]
                if (child.objectName === name) return child
                const found = find(child, name)
                if (found) return found
            }
            return null
        }

        // A row by which fact it is; by its label where it has no id.
        function rowOf(id) {
            return find(facts, "fact_" + id)
        }

        function test_a_row_is_found_by_its_fact_not_its_words() {
            verify(rowOf("secure_level"))
            verify(!rowOf("Sicherheitsstufe"))
            compare(find(rowOf("secure_level"), "infoValue").text, "Strong")
            verify(rowOf("Profile ID"))
        }

        function test_a_rows_sentence_shows_under_it() {
            const row = rowOf("credential_store")
            verify(row)
            const detail = find(row, "infoDetail")
            verify(detail.visible)
            compare(detail.text, "No D-Bus session.")
            // Under the value, not beside it.
            verify(detail.y > find(row, "infoValue").y)
            // A row without one keeps its height.
            verify(!find(rowOf("secure_level"), "infoDetail").visible)
        }

        function test_a_fallback_is_marked_and_nothing_is_quiet() {
            compare(find(rowOf("credential_store"), "infoValue").color,
                    Theme.warning)
            compare(find(rowOf("workspace"), "infoValue").color,
                    facts.Material.secondaryTextColor)
            compare(find(rowOf("secure_level"), "infoValue").color,
                    facts.Material.foreground)
            verify(find(rowOf("Profile ID"), "infoValue").font.family === Theme.mono)
        }

        // The page scrolls as every page does (PageScroller): never past
        // its ends.
        function test_the_page_stops_at_its_ends() {
            let scroller = null
            for (let i = 0; i < facts.contentChildren.length && !scroller; ++i) {
                const child = facts.contentChildren[i]
                if (child instanceof ScrollView) scroller = child
            }
            verify(scroller)
            compare(scroller.contentItem.boundsBehavior, Flickable.StopAtBounds)
            compare(scroller.contentItem.maximumFlickVelocity, Theme.flickVelocity)
        }

    }
}
