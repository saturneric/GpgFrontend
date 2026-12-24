// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtTest
import GpgFrontend.Mobile

Item {
    id: root

    width: 400
    height: 800

    KeyPickerSheet {
        id: picker
    }

    // Keys in place of the core's (the tests have none).
    ListModel {
        id: pickerKeys

        ListElement { name: "Alice"; nickname: ""; email: "alice@example.org"; keyId: "AAAA"
                      secretState: ""; capabilities: "ESC"
                      status: "ok"; statusText: "" }
        ListElement { name: "Bob"; nickname: ""; email: "bob@example.org"; keyId: "BBBB"
                      secretState: ""; capabilities: "ESC"
                      status: "expiring_soon"; statusText: "Expires soon" }
    }

    KeysPage {
        id: keys
        anchors.fill: parent
    }

    KeyDetailPage {
        id: detail
        visible: false
    }

    // No profile is open here, so there is nowhere real to keep a note: the
    // box on the real store is tested in KeyModelsTest.
    QtObject {
        id: noteStore
        readonly property int maxLength: 60
        property string databaseId: "one"
        property bool away: false
        property var kept: ({})
        readonly property int maxNicknameLength: 20
        property var names: ({})
        function nicknameOf(fingerprint) {
            return names[databaseId + fingerprint] || ""
        }
        function setNickname(fingerprint, nickname, database) {
            if (away) return false
            names[database + fingerprint] = nickname.trim()
            return true
        }
        function noteOf(fingerprint) {
            return kept[databaseId + fingerprint] || ""
        }
        function setNote(fingerprint, text, database) {
            if (away) return false
            kept[database + fingerprint] = text.trim() === "" ? "" : text
            return true
        }
    }

    // What a user ID must be, as the real key maker says.
    KeyActionsController {
        id: identityRules
    }

    // The key maker as Quick key sees it, run by hand.
    QtObject {
        id: fakeMaker
        property bool busy: false
        property var profiles: []
        property var validities: []
        property var made: []
        function reloadProfiles() {}
        // Why Quick Generate cannot run here; empty when it can.
        property string quickRefusal: ""
        function quickProblem() { return quickRefusal }
        function checkIdentity(name, email, comment) {
            return identityRules.checkIdentity(name, email, comment)
        }
        function generate(name, email, profile, protect, comment) {
            made = made.concat([[name, email, profile, protect, comment]])
            busy = true
        }
    }

    GenerateSheet {
        id: maker
        actions: fakeMaker
    }

    CategorySheet {
        id: categorySheet
    }

    Component {
        id: keyRowComponent
        KeyRow {
            width: 400
            name: "Alice Example"
            email: "a.very.long.address.that.goes.on@example.invalid"
            nickname: ""
            keyId: "0123456789ABCDEF"
            usable: true
            status: "ok"
            statusText: ""
            fingerprint: "AB".repeat(20)
            secretState: "partial"
            capabilities: "ES"
            isKey: true
            members: []
        }
    }

    SubkeySheet {
        id: subkeySheet
    }

    UidSheet {
        id: uidSheet
    }

    GeneratedKeySheet {
        id: generated
    }

    Component {
        id: factsComponent
        KeyFacts {
            width: 360
        }
    }

    Component {
        id: revokeComponent
        RevokeSubkeySheet {}
    }

    Component {
        id: faceComponent
        KeyChoiceFace {
            width: 360
            name: "Alice"
            email: "alice@example.org"
            keyId: "AAAA"
            isKey: true
        }
    }

    Component {
        id: fingerprintComponent
        FingerprintView {
        }
    }

    Component {
        id: addUidComponent
        AddUidSheet {}
    }

    AddSubkeySheet {
        id: addSubkey
        validities: [{"id": "1y", "name": "1 year"}, {"id": "2y", "name": "2 years"},
                     {"id": "forever", "name": "Never"}]
        // As the key detail page hands them over, from the shell.
        defaultValidity: identityRules.defaultValidity
        noPassphraseWarning: identityRules.noPassphraseWarning
    }

    TestCase {
        name: "KeysPage"
        when: windowShown

        function findByName(parent, name) {
            for (var i = 0; i < parent.children.length; ++i) {
                var child = parent.children[i]
                if (child.objectName === name)
                    return child
                var found = findByName(child, name)
                if (found)
                    return found
            }
            return null
        }

        // Categories: one button says which is shown and opens the list of
        // them, one under the other; no strip of chips to scroll sideways.
        function test_the_category_is_chosen_from_a_list() {
            const button = findByName(keys, "categoryButton")
            verify(button !== null)
            compare(button.text, "All keys")
            compare(findByName(keys, "categoryChips"), null)
            compare(findByName(keys, "categoryChip_new"), null)

            // Only a colour and an arrow, as narrow whatever the category is
            // called; its name is said aloud. All keys: an empty ring.
            const width = button.width
            const mark = findByName(button, "categoryMark")
            verify(Qt.colorEqual(mark.color, "transparent"))
            verify(mark.border.width > 0)
            verify(button.Accessible.name.indexOf("All keys") >= 0)
            button.category = {"id": "x", "color": "#d32f2f",
                               "name": "A category with a very long name indeed"}
            compare(button.width, width)
            verify(Qt.colorEqual(mark.color, "#d32f2f"))
            compare(mark.border.width, 0)
            verify(button.Accessible.name.indexOf("very long name") >= 0)
            button.category = {"id": "", "name": "All keys", "color": ""}

            // The search beside it takes the rest; both drawn 44 high, both
            // still a full touch target.
            const search = findByName(keys, "keySearch")
            verify(search.width > 3 * button.width)
            compare(search.background.height, 44)
            compare(button.background.height, 44)
            verify(search.height >= 48 && button.height >= 48)
        }

        // Switching databases: choosing is one sheet, the switch another,
        // never both at once; one switch at a time; the name at the top is
        // the one whose keys are listed, never the new one before it worked;
        // a switch that fails says why and lets go.
        function test_switching_a_database_is_apart_from_choosing_it() {
            const choose = keys.databaseSheet
            const progress = keys.databaseSwitch
            const before = keys.databaseName
            // The choice keeps no room for progress.
            compare(findByName(choose.contentItem, "keyDatabaseBusy"), null)

            verify(progress.start("Elsewhere", false))
            verify(progress.switching)
            compare(progress.targetName, "Elsewhere")
            // A second switch while one runs is refused.
            verify(!progress.start("Third", false))
            compare(progress.targetName, "Elsewhere")
            compare(keys.databaseName, before)
            // Not at once: a switch done quickly never flashes the sheet.
            verify(!progress.opened)
            tryVerify(() => progress.opened, progress.showAfter + 1000)
            // Asking to choose meanwhile shows the switch, not the choice.
            choose.begin()
            verify(!choose.visible)
            // It cannot be put away while it runs.
            verify(!progress.interactive)
            progress.back()
            verify(progress.opened)

            progress.switched(false, "It is gone.")
            verify(!progress.switching)
            verify(progress.opened)
            verify(progress.interactive)
            compare(findByName(progress.contentItem, "keyDatabaseSwitchProblem").text,
                    "It is gone.")
            compare(keys.databaseName, before)
            // A late answer for nothing begun here changes nothing.
            progress.switched(true, "")
            verify(!progress.awaitingKeys)
            progress.close()
            tryVerify(() => !progress.visible)
        }

        // A key to choose that expires soon says so in the list, as on the
        // Keys page: the row hands its status to the face.
        function test_a_choice_row_shows_the_keys_status() {
            const row = choiceRowComponent.createObject(root, {
                "name": "Carol", "email": "carol@example.org", "keyId": "CCCC",
                "nickname": "", "secretState": "", "capabilities": "ESC",
                "keyStatus": "expiring_soon", "keyStatusText": "Expires soon"})
            verify(row)
            const chip = findByName(row.contentItem, "keyStatus")
            verify(chip)
            tryVerify(() => chip.visible)
            compare(chip.text, "Expires soon")
            row.keyStatus = "ok"
            tryVerify(() => !chip.visible)
            row.destroy()
        }

        Component {
            id: choiceRowComponent
            KeyChoiceRow {}
        }

        // The switch listens to one controller at a time: the one it was
        // given before is let go, so its late answers reach nothing.
        function test_the_switch_listens_to_its_own_controller_only() {
            const component = Qt.createComponent(
                "qrc:/qt/qml/GpgFrontend/Mobile/qml/components/KeyDatabaseSwitchSheet.qml")
            compare(component.status, Component.Ready, component.errorString())
            // A controller's two signals, as far as the sheet uses them; what
            // is connected kept in the closure, so a copy of the object (QML
            // may make one) hears the same.
            const signalOf = () => {
                const heard = []
                return {
                    "connect": f => heard.push(f),
                    // One reference to a method need not be the same object
                    // as another: what was connected goes, whichever it is.
                    "disconnect": f => heard.pop(),
                    "count": () => heard.length,
                    "emit": (ok, error) => { for (const f of heard.slice()) f(ok, error) }
                }
            }
            const standIn = () => ({"SignalSwitched": signalOf(), "SignalCreated": signalOf()})
            const first = standIn()
            const second = standIn()
            const sheet = component.createObject(root, {"databases": first})
            compare(first.SignalSwitched.count(), 1)
            sheet.databases = second
            compare(first.SignalSwitched.count(), 0)
            compare(first.SignalCreated.count(), 0)
            compare(second.SignalSwitched.count(), 1)

            verify(sheet.start("Elsewhere", false))
            first.SignalSwitched.emit(false, "From the old one.")
            verify(sheet.switching)
            second.SignalSwitched.emit(false, "From this one.")
            verify(!sheet.switching)
            sheet.close()
            sheet.destroy()
            // Gone, it is let go of too.
            tryVerify(() => second.SignalSwitched.count() === 0)
        }

        // A key database this app cannot open is listed with its type and
        // why, not to be chosen; one that opened says its type.
        function test_a_database_of_another_engine_is_shown_disabled() {
            const choose = keys.databaseSheet
            const fake = {"databases": [
                {"id": "a", "name": "Phone", "backend": "rPGP", "available": true,
                 "reason": "", "current": true},
                {"id": "b", "name": "Desktop", "backend": "GnuPG", "available": false,
                 "reason": "Uses GnuPG, which this app does not have.", "current": false}],
                "busy": false}
            const before = choose.databases
            choose.databases = fake
            choose.open()
            tryVerify(() => choose.opened)
            const phone = findByName(choose.contentItem, "keyDatabase_Phone")
            const desktop = findByName(choose.contentItem, "keyDatabase_Desktop")
            verify(phone.enabled)
            verify(!desktop.enabled)
            compare(phone.detail, "rPGP")
            verify(desktop.detail.indexOf("GnuPG") === 0)
            verify(desktop.detail.indexOf("does not have") > 0)
            compare(desktop.Accessible.description, desktop.detail)
            choose.close()
            tryVerify(() => !choose.visible)
            choose.databases = before
        }

        // A management page: the title is always Keys, and nothing on it
        // chooses keys for an operation.
        function test_the_keys_page_chooses_nothing_for_an_operation() {
            compare(keys.header.title, "Keys")
            compare(findByName(keys, "clearRecipients"), null)
            const before = WorkSelection.revision
            const row = createTemporaryObject(keyRowComponent, keys)
            verify(row !== null)
            verify(row.recipientToggled === undefined)
            mouseClick(row, 20, row.height / 2)
            mouseClick(row, row.width / 2, row.height / 2)
            compare(WorkSelection.revision, before)
            compare(WorkSelection.recipientCount, 0)
        }

        // GnuPG's marks, from what of the secret is here.
        function test_a_key_is_marked_as_gnupg_marks_it() {
            compare(Wording.keyTag("none"), "pub")
            compare(Wording.keyTag("full"), "sec")
            compare(Wording.keyTag("partial"), "sec#")
            compare(Wording.keyTag("card"), "sec>")
            compare(Wording.keyTag(""), "")
            compare(Wording.subkeyTag(true, false), "ssb")
            compare(Wording.subkeyTag(false, false), "sub")
            compare(Wording.subkeyTag(true, true), "ssb>")
            const row = createTemporaryObject(keyRowComponent, keys)
            compare(findByName(row, "keyTag").text, "sec#")
            // Read out once, by the row, as something to activate; its parts
            // are not read out again one by one.
            compare(row.Accessible.role, Accessible.Button)
            verify(row.Accessible.description.indexOf("Encrypt, Sign") >= 0)
            for (const part of ["keyTitle", "keyTag", "keyAddress", "keyId",
                                "keyCapabilities"])
                verify(findByName(row, part).Accessible.ignored, part + " read out")
            verify(row.Accessible.description.indexOf("0123456789ABCDEF") >= 0)
            // A key group's internal id is not read out.
            const group = createTemporaryObject(keyRowComponent, keys,
                                                {"isKey": false, "keyId": "#&CE7238BD",
                                                 "email": "", "capabilities": ""})
            verify(group.Accessible.description.indexOf("Key group") >= 0)
            verify(group.Accessible.description.indexOf("#&") < 0,
                   "id read out: " + group.Accessible.description)
            // What it can do: GnuPG's letters, apart from the mark.
            const can = findByName(row, "keyCapabilities")
            verify(can.visible)
            compare(can.Accessible.name, "Encrypt, Sign")
            // The letters as quiet text, nothing that looks pressable.
            compare(can.text, "ES")
            compare(can.font.family, Theme.mono)
            verify(can.tone === undefined, "not a Chip")
            compare(Wording.capabilityWords("CESA"),
                    "Certify, Encrypt, Sign, Authenticate")
            // Once the key ID has a line of its own, the letters go beside
            // it and leave the name its room.
            verify(!findByName(row, "keyCapabilitiesBelow").visible)
            const face = findByName(row, "keyTitle").parent.parent.parent
            face.idBelow = true
            verify(!can.visible)
            verify(findByName(row, "keyCapabilitiesBelow").visible)
            // The key ID keeps its place however long the address is.
            verify(findByName(row, "keyId").visible)
            // The list shows the short key ID; it is read out whole.
            compare(findByName(row, "keyId").text, "89ABCDEF")
            // A key group shows people, from the icons every page uses.
            compare(findByName(group, "groupMark").symbol, "group")
        }

        function test_a_picker_takes_many_keys_and_keeps_those_already_in() {
            picker.begin("Add keys", ["AAAA", "BBBB"])
            verify(picker.alreadySet["AAAA"] === true)
            compare(picker.pickedCount, 0)
            picker.toggle("CCCC")
            picker.toggle("DDDD")
            picker.toggle("CCCC")
            compare(picker.pickedCount, 1)
            let got = null
            let times = 0
            picker.accepted.connect(ids => { got = ids; ++times })
            // Tapped twice before it has slid away: taken once.
            findByName(picker.contentItem, "keyPickerAccept").clicked()
            findByName(picker.contentItem, "keyPickerAccept").clicked()
            compare(got, ["DDDD"])
            compare(times, 1)
            // Begun again, nothing is ticked.
            picker.begin("Add keys", [])
            compare(picker.pickedCount, 0)
            picker.close()
        }

        // The rows, as the person taps them: one tap one change, the mark
        // following what the sheet holds; keys already in ticked and not to
        // be taken out; the mark never over the key's words; rows a touch
        // target tall.
        function test_a_picker_row_ticks_what_the_sheet_holds() {
            picker.begin("Add keys", ["AAAA"])
            tryVerify(() => picker.opened)
            const list = findByName(picker.contentItem, "keyPickerList")
            list.model = pickerKeys
            waitForRendering(list)
            const fixed = findByName(list, "keyPick_AAAA")
            const free = findByName(list, "keyPick_BBBB")
            verify(fixed && free)
            // The sheet grows to its new rows before they can be tapped.
            tryVerify(() => free.mapToItem(null, 0, free.height).y
                             <= list.mapToItem(null, 0, list.height).y + 0.5, 2000,
                      "the row is in sight")
            verify(fixed.checked && !fixed.enabled)
            verify(!free.checked)
            // A key about to expire says so, as in the key toolbox.
            const chip = findByName(free, "keyStatus")
            verify(chip && chip.visible)
            compare(chip.text, "Expires soon")
            verify(!findByName(fixed, "keyStatus").visible)
            mouseClick(free)
            compare(picker.pickedCount, 1)
            verify(free.checked)
            mouseClick(free)
            compare(picker.pickedCount, 0)
            verify(!free.checked)
            mouseClick(fixed)
            compare(picker.pickedCount, 0)
            verify(free.height >= 48)
            // The mark at the end, after the key's words, inside the row.
            const mark = findByName(free, "keyChoiceMark")
            const at = mark.mapToItem(free, 0, 0).x
            const words = findByName(free, "keyTitle")
            verify(at >= words.mapToItem(free, words.width, 0).x - 0.5,
                   "mark at " + at + " over the words")
            verify(at + mark.width <= free.width + 0.5)
            compare(free.Accessible.name, "Bob")
            picker.close()
            tryVerify(() => !picker.visible)
            list.model = undefined
        }

        // A user ID is revoked for one of the two reasons OpenPGP gives it,
        // as the desktop offers them: none, or no longer valid (4, the
        // first choice); a subkey for one of its four.
        function test_a_user_id_is_revoked_for_its_own_reasons() {
            const sheet = createTemporaryObject(revokeComponent, keys)
            let sent = -1
            sheet.accepted.connect((item, reason, text) => sent = reason)
            sheet.beginForUid({"uid": "Alice <alice@example.org>"})
            tryVerify(() => sheet.opened)
            verify(findByName(sheet.contentItem, "revokeReason_0"))
            verify(findByName(sheet.contentItem, "revokeReason_4").checked)
            compare(findByName(sheet.contentItem, "revokeReason_3"), null)
            findByName(sheet.contentItem, "revokeRun").clicked()
            compare(sent, 4)

            sheet.begin({"keyId": "0123456789ABCDEF"})
            tryVerify(() => sheet.opened)
            verify(findByName(sheet.contentItem, "revokeReason_3").checked)
            compare(findByName(sheet.contentItem, "revokeReason_4"), null)
            compare(findByName(sheet.contentItem, "revokeReason_2").text,
                    "A newer subkey replaces it")
            sheet.close()
            tryVerify(() => !sheet.visible)

            // A whole key is replaced by a newer key, not a subkey.
            sheet.beginForKey({"keyId": "0123456789ABCDEF"}, false)
            tryVerify(() => sheet.opened)
            verify(findByName(sheet.contentItem, "revokeReason_3").checked)
            compare(findByName(sheet.contentItem, "revokeReason_2").text,
                    "A newer key replaces it")
            sheet.close()
        }

        // A choice row is checkable (TalkBack says which is chosen), and a
        // tap never leaves it with a state of its own: it follows the sheet.
        function test_a_tapped_choice_still_follows_the_sheet() {
            const sheet = createTemporaryObject(revokeComponent, keys)
            sheet.begin({"keyId": "0123456789ABCDEF"})
            tryVerify(() => sheet.opened)
            const zero = findByName(sheet.contentItem, "revokeReason_0")
            const three = findByName(sheet.contentItem, "revokeReason_3")
            verify(zero.checkable)
            mouseClick(zero)
            verify(zero.checked)
            verify(!three.checked)
            sheet.reason = 3
            verify(!zero.checked, "the tapped row kept a state of its own")
            verify(three.checked)
            sheet.close()
        }

        // A note given to a key's row after it was made shows (a picker
        // learns which keys are already in after its rows are there).
        function test_a_note_given_later_shows() {
            const face = createTemporaryObject(faceComponent, keys)
            const note = findByName(face, "keyNote")
            verify(!note.visible)
            face.note = "Already in"
            verify(note.visible, "the note shows")
            face.note = ""
            verify(!note.visible)
        }

        // Before the keys are read, the page says it is reading them, never
        // that there are none; once read, an empty database says so.
        function test_an_empty_list_says_so_only_once_read() {
            var empty = findByName(keys, "emptyKeys")
            verify(empty !== null)
            // Still loading (nothing is ever read in these tests).
            keys.loading = true
            verify(!empty.visible)
            verify(findByName(keys, "keysLoading").active)
            keys.loading = false
            tryVerify(() => empty.visible)
            compare(empty.text, "No keys yet.")
            verify(empty.detail.indexOf("+") >= 0)
            // Nothing failed: nothing to try again.
            verify(!findByName(keys, "retryKeys").visible)
        }

        // Reading that ends while the page is out of sight (another tab)
        // leaves the window idle: a progress switched off unseen kept it
        // drawing frame after frame, and every tap then waited for one.
        function test_reading_ended_out_of_sight_leaves_the_window_idle() {
            const window = root.Window.window
            keys.loading = true
            wait(100)
            keys.visible = false
            wait(100)
            keys.loading = false
            // What was drawing settles first.
            wait(400)
            let frames = 0
            const count = () => { ++frames }
            window.frameSwapped.connect(count)
            wait(1000)
            window.frameSwapped.disconnect(count)
            keys.visible = true
            verify(frames < 10, frames + " frames drawn with nothing moving")
        }

        // The refresh room: rows sit under it (the list's top margin), the
        // progress in its middle, never over a row; closed, nothing shows.
        function test_the_refresh_shows_in_the_room_it_opens() {
            const list = findByName(keys, "keyList")
            const busy = findByName(keys, "keysRefreshing")
            list.refreshRoom = list.refreshRoomFull
            compare(list.topMargin, list.refreshRoomFull)
            fuzzyCompare(list.revealed, list.refreshRoomFull, 0.5)
            verify(busy.active)
            // In the room's middle, all of it inside the room.
            fuzzyCompare(busy.y + busy.height / 2, list.refreshRoomFull / 2, 0.5)
            verify(busy.y >= 0 && busy.y + busy.height <= list.refreshRoomFull)
            verify(!findByName(keys, "keysPullHint").visible)
            list.refreshRoom = 0
            fuzzyCompare(list.revealed, 0, 0.5)
            // Gone with the room: nothing left that keeps the window drawing.
            verify(!busy.active)
        }

        // Unlike the other lists it can be pulled past its top (how it is
        // refreshed), and flings as fast as they do.
        function test_the_key_list_is_pulled_to_refresh_and_flings_fast() {
            const list = findByName(keys, "keyList")
            compare(list.boundsBehavior, Flickable.DragAndOvershootBounds)
            compare(list.maximumFlickVelocity, Theme.flickVelocity)
            compare(list.flickDeceleration, Theme.flickDeceleration)
        }

        // In the desktop's order: an empty keyring is said first, a search
        // typed or not. What a search with no match says is the model's
        // reason (KeyModelsTest).
        function test_an_empty_keyring_is_said_while_searching() {
            keys.loading = false
            var search = findByName(keys, "keySearch")
            var empty = findByName(keys, "emptyKeys")
            compare(empty.reason, "keyring_empty")
            search.text = "nobody"
            compare(empty.reason, "keyring_empty")
            verify(empty.text.indexOf("nobody") < 0)
            search.clear()
        }
    }

    TestCase {
        name: "CategoryColours"

        // Any colour, typed as HEX: six digits, kept as the desktop keeps it.
        function test_a_hex_colour_is_read_and_kept_lowercase() {
            compare(categorySheet.parseHex("#2A82DA"), "#2a82da")
            compare(categorySheet.parseHex("2a82da"), "#2a82da")
            compare(categorySheet.parseHex(" #ABCDEF "), "#abcdef")
            compare(categorySheet.parseHex("#2A82D"), "")
            compare(categorySheet.parseHex("#GGGGGG"), "")
            compare(categorySheet.parseHex("#2A82DA00"), "")
        }
    }

    TestCase {
        name: "QuickKey"
        when: windowShown

        function findByName(parent, name) {
            for (var i = 0; i < parent.children.length; ++i) {
                var child = parent.children[i]
                if (child.objectName === name)
                    return child
                var found = findByName(child, name)
                if (found)
                    return found
            }
            return null
        }

        function init() {
            fakeMaker.made = []
            fakeMaker.busy = false
        }

        // The default profile named in Settings, or no key: never another
        // in its place. Said as a failure, nothing made.
        function test_quick_key_refused_without_its_profile() {
            let said = ""
            const heard = error => { said = error }
            maker.quickFailed.connect(heard)
            fakeMaker.quickRefusal = "No such profile here."
            maker.quick()
            fakeMaker.quickRefusal = ""
            maker.quickFailed.disconnect(heard)
            compare(fakeMaker.made.length, 0)
            compare(said, "No such profile here.")
            verify(!maker.working)
        }

        // Quick key shows no form: only the passphrase is asked (by the
        // engine), once however often it is tapped.
        function test_quick_key_shows_no_form_and_runs_once() {
            maker.quick()
            maker.quick()
            compare(fakeMaker.made.length, 1)
            verify(fakeMaker.made[0][0].length > 0)
            compare(fakeMaker.made[0][2], 0)
            compare(fakeMaker.made[0][3], true)
            verify(!maker.opened)
            verify(maker.working)
        }

        // The sheet's progress exists only while it can be seen: Quick key
        // runs with the sheet closed, and an indicator switched on and off
        // out of sight kept the window drawing frames for good.
        function test_no_hidden_progress_while_a_quick_key_is_made() {
            const busy = findByName(maker.contentItem, "generateBusy")
            verify(busy !== null)
            maker.quick()
            fakeMaker.busy = true
            verify(!maker.opened)
            verify(!busy.active)
            fakeMaker.busy = false
            maker.finished("generate", false, {"reason": "cancelled"})

            maker.begin()
            tryVerify(() => maker.opened)
            fakeMaker.busy = true
            verify(busy.active)
            fakeMaker.busy = false
            verify(!busy.active)
            maker.close()
            tryVerify(() => !maker.visible)
        }

        // A user ID is made as the desktop makes it: a name is required, an
        // email only if wanted, a comment too; what is wrong is said under
        // the field it is in, and a name not typed yet is not yet wrong.
        function test_a_new_key_s_user_id_follows_the_desktop() {
            maker.begin()
            const name = findByName(maker.contentItem, "generateName")
            const email = findByName(maker.contentItem, "generateEmail")
            const comment = findByName(maker.contentItem, "generateComment")
            const run = findByName(maker.contentItem, "generateRun")
            const nameProblem = findByName(maker.contentItem, "generateNameProblem")
            const emailProblem = findByName(maker.contentItem, "generateEmailProblem")
            const commentProblem = findByName(maker.contentItem, "generateCommentProblem")
            verify(comment !== null)
            verify(!run.enabled)
            compare(nameProblem.text, "")
            name.text = "Alice"
            verify(run.enabled)
            email.text = "not an address"
            verify(!run.enabled)
            verify(emailProblem.text.length > 0)
            email.text = "alice@example.org"
            verify(run.enabled)
            compare(emailProblem.text, "")
            comment.text = "work <x>"
            verify(!run.enabled)
            verify(commentProblem.text.length > 0)
            comment.text = "work"
            name.text = "Alice (A)"
            verify(!run.enabled)
            verify(nameProblem.text.length > 0)
            name.text = "Alice"
            verify(run.enabled)
            maker.close()
            tryVerify(() => !maker.visible)
        }

        // Quick key gives the key the comment of its made-up user ID.
        function test_quick_key_passes_the_comment_on() {
            fakeMaker.made = []
            maker.quick()
            compare(fakeMaker.made.length, 1)
            compare(typeof fakeMaker.made[0][4], "string")
            fakeMaker.busy = false
            maker.finished("generate", false, {"reason": "cancelled"})
        }

        // Add a user ID asks what a new key asks, by the same rule.
        function test_an_added_user_id_follows_the_desktop() {
            const sheet = createTemporaryObject(addUidComponent, this)
            sheet.begin()
            const name = findByName(sheet.contentItem, "uidName")
            const email = findByName(sheet.contentItem, "uidEmail")
            const comment = findByName(sheet.contentItem, "uidComment")
            const run = findByName(sheet.contentItem, "addUidRun")
            verify(!run.enabled)
            compare(findByName(sheet.contentItem, "uidNameProblem").text, "")
            name.text = "Alice"
            verify(run.enabled)
            email.text = "alice@"
            verify(!run.enabled)
            verify(findByName(sheet.contentItem, "uidEmailProblem").text.length > 0)
            email.text = ""
            comment.text = "a)b"
            verify(!run.enabled)
            verify(findByName(sheet.contentItem, "uidCommentProblem").text.length > 0)
            comment.text = "b"
            let got = []
            sheet.accepted.connect((n, e, c) => got = [n, e, c])
            mouseClick(run)
            compare(got, ["Alice", "", "b"])
        }

        // Cancelled: nothing said, nothing left open, nothing announced.
        function test_a_cancelled_quick_key_leaves_nothing() {
            let generated = 0
            let failed = 0
            const g = () => ++generated
            const f = () => ++failed
            maker.generated.connect(g)
            maker.quickFailed.connect(f)
            maker.quick()
            fakeMaker.busy = false
            maker.finished("generate", false, {"reason": "cancelled", "error": "Cancelled."})
            compare(generated, 0)
            compare(failed, 0)
            verify(!maker.opened)
            verify(!maker.working)
            // A failure is said; success is announced once.
            maker.quick()
            fakeMaker.busy = false
            maker.finished("generate", false, {"reason": "failed", "error": "No."})
            compare(failed, 1)
            maker.quick()
            fakeMaker.busy = false
            maker.finished("generate", true, {"fingerprint": "AB"})
            compare(generated, 1)
            maker.generated.disconnect(g)
            maker.quickFailed.disconnect(f)
        }
    }

    TestCase {
        name: "KeyDetailPage"

        function findByName(parent, name) {
            for (var i = 0; i < parent.children.length; ++i) {
                var child = parent.children[i]
                if (child.objectName === name)
                    return child
                var found = findByName(child, name)
                if (found)
                    return found
            }
            return null
        }

        // Grouped as the desktop groups it: a v4 key's 40 hex digits in
        // fours, a v6 key's 64 in fives.
        function test_a_fingerprint_is_shown_whole_in_the_desktop_s_groups() {
            compare(KeyListController.fingerprintGroups("0123456789ABCDEF01234567"),
                    ["0123", "4567", "89AB", "CDEF", "0123", "4567"])
            compare(KeyListController.fingerprintGroups("AB12".repeat(10)).length, 10)
            const v6 = KeyListController.fingerprintGroups("0123456789".repeat(6) + "ABCD")
            compare(v6.length, 13)
            compare(v6[0], "01234")
            compare(v6[12], "ABCD")
            compare(KeyListController.fingerprintGroups("0123 4567 89"), ["0123", "4567", "89"])
            compare(KeyListController.fingerprintGroups(""), [])
        }

        // One's own key can be backed up, to a file, after a warning; a key
        // with no secret part here has nothing to back up.
        function test_only_an_own_key_is_backed_up() {
            const row = findByName(detail, "backupSecretKey")
            verify(row !== null)
            // Shown, so that what is visible on it is.
            detail.visible = true
            detail.details = {"fingerprint": "AB".repeat(20), "hasSecret": false}
            verify(!row.visible)
            detail.details = {"fingerprint": "AB".repeat(20), "hasSecret": true}
            verify(row.visible)
            row.clicked()
            const ask = detail.backupQuestion
            tryVerify(() => ask.opened)
            verify(ask.message.indexOf("passphrase") >= 0)
            // Then what it is and the file it goes to, before the place is
            // chosen: saved, never shared or copied.
            ask.accept()
            const sheet = detail.backupSheet
            tryVerify(() => sheet.opened)
            verify(findByName(sheet.contentItem, "backupSaveFile").visible)
            compare(findByName(sheet.contentItem, "shareKeyFile"), null)
            compare(findByName(sheet.contentItem, "copyKeyText"), null)
            compare(findByName(sheet.contentItem, "backupSaveFile").detail, sheet.fileName)
            sheet.close()
            tryVerify(() => !ask.visible && !sheet.visible)
            detail.details = {}
            detail.visible = false
        }

        // One's own key is revoked, after its reason and a last word that
        // it cannot be undone, or a certificate saved for later; another's,
        // or a revoked one, offers neither.
        function test_an_own_key_is_revoked_after_a_last_word() {
            const revoke = findByName(detail, "revokeKey")
            const save = findByName(detail, "saveRevocation")
            verify(revoke !== null && save !== null)
            detail.visible = true
            detail.details = {"fingerprint": "AB".repeat(20), "can": {}}
            verify(!revoke.visible)
            verify(!save.visible)
            detail.details = {"fingerprint": "AB".repeat(20),
                              "can": {"revokeKey": true, "saveRevocation": true}}
            verify(revoke.visible)
            verify(save.visible)

            revoke.clicked()
            const sheet = detail.revokeReasons
            tryVerify(() => sheet.opened)
            compare(sheet.title, "Revoke this key")
            verify(findByName(sheet.contentItem, "revokeReason_3").checked)
            findByName(sheet.contentItem, "revokeReason_1").clicked()
            findByName(sheet.contentItem, "revokeRun").clicked()
            const ask = detail.revokeQuestion
            tryVerify(() => ask.opened)
            compare(ask.reason, 1)
            ask.close()
            tryVerify(() => !ask.visible && !sheet.visible)

            save.clicked()
            tryVerify(() => sheet.opened)
            compare(sheet.title, "Save a revocation certificate")
            compare(findByName(sheet.contentItem, "revokeRun").text, "Choose where")
            sheet.close()
            tryVerify(() => !sheet.visible)
            detail.details = {}
            detail.visible = false
        }

        // A note on the key is typed and that is all: it is kept in a moment,
        // and shown again when the page comes back to the key. Deleting the
        // key says the note goes too.
        function test_a_note_is_kept_without_a_tap() {
            const noted = "CD".repeat(20)
            const other = "EF".repeat(20)
            detail.visible = true
            detail.key = {"fingerprint": noted}
            const area = findByName(detail, "keyNote")
            const box = findByName(detail, "keyNoteBox")
            verify(area !== null && box !== null)
            box.store = noteStore
            box.load()
            tryVerify(() => area.visible)
            compare(area.text, "")
            verify(!box.hasNote)

            area.forceActiveFocus()
            area.insert(0, "met at the fair")
            verify(box.unsaved)
            tryVerify(() => !box.unsaved, 5000)
            compare(noteStore.noteOf(noted), "met at the fair")
            verify(box.hasNote)

            // Left before the moment is over: kept, and on the right key.
            area.insert(area.length, " in May")
            detail.key = {"fingerprint": other}
            compare(area.text, "")
            compare(noteStore.noteOf(noted), "met at the fair in May")
            compare(noteStore.noteOf(other), "")

            detail.key = {"fingerprint": noted}
            compare(area.text, "met at the fair in May")

            // No more than fits, and it says so.
            const tooLong = findByName(detail, "keyNoteTooLong")
            verify(!tooLong.visible)
            area.insert(area.length, "x".repeat(noteStore.maxLength))
            compare(area.length, noteStore.maxLength)
            verify(area.text.startsWith("met at the fair in May"))
            verify(tooLong.visible)

            area.clear()
            box.save()
            compare(noteStore.noteOf(noted), "")
            detail.key = {}
            detail.visible = false
        }

        // A nickname takes the title and leaves the key's own name in sight,
        // in the lists and on the key's page.
        function test_a_nickname_leads_and_the_name_stays() {
            compare(Wording.keyTitle("Alice", "a@b.c", "AAAA", ""), "Alice")
            compare(Wording.keyTitle("Alice", "a@b.c", "AAAA", "Ally"), "Ally")
            compare(Wording.keyName({"name": "Alice", "nickname": "Ally"}), "Ally")

            const row = createTemporaryObject(keyRowComponent, keys, {"nickname": "Ally"})
            compare(findByName(row, "keyTitle").text, "Ally")
            verify(findByName(row, "keyAddress").text.startsWith("Alice Example"))
            compare(row.Accessible.name, "Ally")
            verify(row.Accessible.description.indexOf("Alice Example") >= 0)
            // Shown as typed, never read as markup.
            compare(findByName(row, "keyTitle").textFormat, Text.PlainText)
            compare(findByName(row, "keyAddress").textFormat, Text.PlainText)
            compare(findByName(detail, "keyName").textFormat, Text.PlainText)

            const named = "BE".repeat(20)
            detail.visible = true
            const box = findByName(detail, "keyNoteBox")
            box.store = noteStore
            detail.key = {"fingerprint": named, "name": "Alice Example"}
            box.load()
            const field = findByName(detail, "keyNickname")
            const own = findByName(detail, "keyOwnName")
            tryVerify(() => field.visible)
            // The placeholder is read out already.
            compare(field.Accessible.name, "")
            compare(findByName(detail, "keyName").text, "Alice Example")
            verify(!own.visible)

            field.forceActiveFocus()
            keyClick(Qt.Key_B)
            keyClick(Qt.Key_O)
            keyClick(Qt.Key_B)
            verify(box.nicknameUnsaved)
            tryVerify(() => !box.nicknameUnsaved, 5000)
            compare(noteStore.nicknameOf(named), "bob")
            box.readAgain()
            compare(findByName(detail, "keyName").text, "bob")
            verify(own.visible)
            compare(own.text, "Alice Example")

            // Put in by a tool that types for the person, with no key pressed.
            field.text = "Bobby"
            verify(box.nicknameUnsaved)
            box.save()
            compare(noteStore.nicknameOf(named), "Bobby")
            // Changed elsewhere, it is shown, and nothing is there to save.
            findByName(detail, "keyNote").forceActiveFocus()
            noteStore.names["one" + named] = "Rob"
            box.readAgain()
            compare(field.text, "Rob")
            verify(!box.nicknameUnsaved)

            // Not a key group's: that has a name already.
            box.onGroup = true
            verify(!field.visible)
            box.onGroup = false
            detail.key = {}
            detail.visible = false
        }

        // What is typed belongs to the key database it was typed in, also when
        // another one comes into use before it is kept; and a note that could
        // not be kept is not forgotten.
        function test_a_note_stays_in_its_key_database() {
            const noted = "AC".repeat(20)
            detail.visible = true
            detail.key = {"fingerprint": noted}
            const area = findByName(detail, "keyNote")
            const box = findByName(detail, "keyNoteBox")
            box.store = noteStore
            box.load()

            area.insert(0, "at home")
            noteStore.databaseId = "two"
            box.readAgain()
            compare(area.text, "")
            verify(!box.unsaved)
            compare(noteStore.noteOf(noted), "")
            area.insert(0, "at work")
            box.save()
            noteStore.databaseId = "one"
            box.readAgain()
            compare(area.text, "at home")

            noteStore.away = true
            area.insert(area.length, ", still")
            box.save()
            verify(box.unsaved)
            compare(area.text, "at home, still")
            noteStore.away = false
            box.readAgain()
            verify(!box.unsaved)
            compare(noteStore.noteOf(noted), "at home, still")
            detail.key = {}
            detail.visible = false
        }

        function test_dates_read_one_way() {
            compare(Theme.date(new Date(2026, 10, 3)), "2026-11-03")
            compare(Theme.date(new Date(NaN)), "")
            compare(Theme.date(undefined), "")
        }

        // Each part of a key says its own algorithm and what it does: the
        // signing primary key never seems to be what encrypts.
        function test_a_key_s_parts_each_say_what_they_do() {
            const facts = createTemporaryObject(factsComponent, keys, {
                "key": {"keyId": "0123456789ABCDEF", "fingerprint": "AB".repeat(20),
                        "capabilities": "CES", "algorithm": "EdDSA"},
                "parts": [{"primary": true, "algorithmDetail": "ED25519",
                           "capabilities": "CS"},
                          {"primary": false, "algorithmDetail": "CV25519",
                           "capabilities": "E"},
                          {"primary": false, "algorithmDetail": "RSA2048",
                           "capabilities": "E", "revoked": true}]})
            compare(findByName(facts, "keyCan").value, "Certify, Encrypt, Sign")
            const parts = []
            for (const child of facts.children) {
                if (child.objectName === "keyPart") parts.push([child.label, child.value])
            }
            compare(parts, [["Primary key", "ED25519 · CS"],
                            ["Subkey", "CV25519 · E"],
                            ["Subkey", "RSA2048 · E · Revoked"]])
            // Before the parts are read: the primary key alone, said as such.
            facts.parts = []
            const alone = []
            for (const child of facts.children) {
                if (child.objectName === "keyPart") alone.push([child.label, child.value])
            }
            compare(alone, [["Primary key", "EdDSA"]])
        }

        // A fingerprint in GnuPG's rows of five groups where they fit, fewer
        // in even rows where they do not; copied whole all the same.
        function test_a_fingerprint_is_laid_out_in_even_rows() {
            const view = createTemporaryObject(fingerprintComponent, keys,
                                               {"width": 380, "fingerprint": "AB12".repeat(10)})
            compare(view.groups.length, 10)
            compare(view.perRow, 5)
            view.width = 150
            // Never four: a v4 key's last row would hold two.
            verify(view.perRow === 2 || view.perRow === 1)
            view.fingerprint = "CD34".repeat(16)
            // A v6 key's thirteen groups of five in two rows, seven and six
            // as on the desktop, on a phone in a smaller type, never below
            // the label size; at the text's own size where a wide screen has
            // room.
            compare(view.groups.length, 13)
            view.width = 380
            compare(view.perRow, 7)
            verify(view.groupSize < Theme.bodySize && view.groupSize >= Theme.labelSize)
            view.width = 700
            compare(view.perRow, 7)
            compare(view.groupSize, Theme.bodySize)
            // No room even so: the text's own size, more rows.
            view.width = 200
            compare(view.groupSize, Theme.bodySize)
            verify(view.perRow < 7)
            // A v4 key is never made smaller.
            view.fingerprint = "AB12".repeat(10)
            view.width = 380
            compare(view.groupSize, Theme.bodySize)
            // Whatever the width, the groups and the copy button beside
            // them stay inside it.
            const copy = findByName(view, "copyFingerprint")
            for (const w of [160, 220, 260, 300, 340, 380]) {
                for (const fpr of ["AB12".repeat(10), "CD34".repeat(16)]) {
                    view.fingerprint = fpr
                    view.width = w
                    waitForRendering(view)
                    verify(copy.mapToItem(view, copy.width, 0).x <= w + 0.5,
                           "copy button out at " + w + " (" + view.perRow + " per row)")
                }
            }
            // At the right edge, apart from the groups, whatever their count.
            view.width = 380
            waitForRendering(view)
            fuzzyCompare(copy.mapToItem(view, copy.width, 0).x, 380, 0.5)
        }

        // Copying says so for a moment, and the saying goes by itself (it
        // stayed for good before).
        function test_copying_a_fingerprint_says_so_for_a_moment() {
            const view = createTemporaryObject(fingerprintComponent, keys,
                                               {"width": 380, "fingerprint": "AB12".repeat(10)})
            const copy = findByName(view, "copyFingerprint")
            const said = copy.resources.find(o => o.objectName === "fingerprintCopied")
            verify(said, "the copied tip")
            verify(!said.visible)
            copy.clicked()
            tryVerify(() => said.visible)
            tryVerify(() => !said.visible, 3000)
        }

        // A key's state is worded once: the list's status decides where
        // there is one (a revoked key the shell lists as disabled reads
        // "Disabled" on its page too); a subkey has only its flags.
        function test_a_key_s_state_follows_its_row() {
            compare(Wording.keyState({"status": "disabled", "revoked": true}), "Disabled")
            compare(Wording.keyState({"status": "revoked"}), "Revoked")
            compare(Wording.keyState({"revoked": true, "disabled": true}), "Revoked")
            compare(Wording.keyState({"expired": true, "expires": new Date(NaN)}), "Expired")
            compare(Wording.keyState({"status": "ok", "expires": new Date(NaN)}),
                    "Does not expire")
        }

        function test_the_key_s_state_and_delete_apart() {
            detail.key = {"name": "Alice", "fingerprint": "AAAA".repeat(10),
                          "status": "ok", "canEncrypt": true, "usable": true,
                          "expires": new Date(NaN)}
            const flow = findByName(detail, "fingerprint")
            verify(flow !== null)
            verify(findByName(detail, "deleteKey") !== null)
            // The expiry is said once, as a fact; the state line only for
            // what must be seen at once.
            verify(!findByName(detail, "keyState").visible)
            // Key management chooses nothing for an operation.
            compare(findByName(detail, "toggleRecipient"), null)
            compare(findByName(detail, "useForSigning"), null)
        }
    }

    TestCase {
        name: "Subkeys"
        when: windowShown

        function findByName(parent, name) {
            for (var i = 0; i < parent.children.length; ++i) {
                var child = parent.children[i]
                if (child.objectName === name)
                    return child
                var found = findByName(child, name)
                if (found)
                    return found
            }
            return null
        }

        function subkey(primary, revoked) {
            return {"index": primary ? 0 : 1, "primary": primary, "revoked": revoked,
                    "keyId": "0123456789ABCDEF", "fingerprint": "AB".repeat(20),
                    "usage": {"encrypt": !primary, "certify": primary},
                    "expires": new Date(NaN)}
        }

        function test_a_subkey_offers_what_its_key_allows() {
            const all = {"setExpiration": true, "revokeSubkey": true, "deleteSubkey": true}
            subkeySheet.begin(subkey(false, false), all)
            tryVerify(() => subkeySheet.opened)
            compare(subkeySheet.title, "Subkey 89ABCDEF")
            verify(findByName(subkeySheet.contentItem, "subkeyExpiration").visible)
            verify(findByName(subkeySheet.contentItem, "subkeyRevoke").visible)
            verify(findByName(subkeySheet.contentItem, "subkeyDelete").visible)
            // Its expiry is a fact, not a second line at the top.
            verify(!findByName(subkeySheet.contentItem, "subkeyState").visible)
            subkeySheet.close()

            // The primary key is the whole key's: not revoked, deleted or
            // given a new date here (the key's page has its expiration).
            subkeySheet.begin(subkey(true, false), all)
            compare(subkeySheet.title, "Primary key")
            verify(!findByName(subkeySheet.contentItem, "subkeyRevoke").visible)
            verify(!findByName(subkeySheet.contentItem, "subkeyDelete").visible)
            verify(!findByName(subkeySheet.contentItem, "subkeyExpiration").visible)
            subkeySheet.close()

            // While the key is being changed it is not let go.
            subkeySheet.busy = true
            verify(!subkeySheet.interactive)
            subkeySheet.busy = false

            // Revoked, it is not revoked again nor given a new date.
            subkeySheet.begin(subkey(false, true), all)
            verify(!findByName(subkeySheet.contentItem, "subkeyRevoke").visible)
            verify(!findByName(subkeySheet.contentItem, "subkeyExpiration").visible)
            compare(findByName(subkeySheet.contentItem, "subkeyState").text, "Revoked")
            subkeySheet.close()

            // A key that is not one's own: only to look at.
            subkeySheet.begin(subkey(false, false), {})
            verify(!findByName(subkeySheet.contentItem, "subkeyExpiration").visible)
            verify(!findByName(subkeySheet.contentItem, "subkeyDelete").visible)
            subkeySheet.close()
        }

        // The new key's sheet comes where Create was: a second tap on
        // Create does not close it before it is up.
        function test_the_new_key_sheet_takes_taps_once_up() {
            generated.key = {"name": "New", "fingerprint": "AB".repeat(20),
                             "secretState": "full"}
            generated.open()
            const open = findByName(generated.contentItem, "generatedOpen")
            verify(!generated.opened)
            verify(!open.enabled)
            tryVerify(() => generated.opened)
            verify(open.enabled)
            // Nothing but its own action: put away as every sheet is.
            generated.back()
            tryVerify(() => !generated.visible)
        }

        function test_a_new_subkey_starts_from_sensible_choices() {
            let got = null
            addSubkey.accepted.connect(function(purpose, validity, passphrase) {
                got = [purpose, validity, passphrase]
            })
            addSubkey.begin()
            tryVerify(() => addSubkey.opened)
            // The duration is shown, not an empty box.
            compare(findByName(addSubkey.contentItem, "subkeyValidity").currentText, "2 years")
            const run = findByName(addSubkey.contentItem, "addSubkeyRun")
            run.clicked()
            compare(got, ["encrypt", "2y", true])

            // It stays while the key is changed, and cannot be asked twice.
            verify(addSubkey.opened)
            addSubkey.busy = true
            verify(!run.enabled)
            // A wrong passphrase: said in the sheet, as it was filled in,
            // for another try.
            addSubkey.busy = false
            addSubkey.settle(false, {"reason": "bad_passphrase",
                                     "error": "The passphrase was wrong. Try again with the right one."})
            verify(addSubkey.opened)
            const problem = findByName(addSubkey.contentItem, "addSubkeyProblem")
            verify(problem.visible)
            compare(problem.text, "The passphrase was wrong. Try again with the right one.")
            verify(run.enabled)
            // Tried again from the same button, asked for the passphrase anew.
            compare(run.text, "Try again")
            // Another choice: the old failure no longer applies.
            addSubkey.changed()
            verify(!problem.visible)
            compare(run.text, "Add")
            addSubkey.settle(false, {"reason": "bad_passphrase",
                                     "error": "The passphrase was wrong. Try again with the right one."})
            // Any other failure is said as it is, not as a passphrase one.
            addSubkey.settle(false, {"reason": "failed", "error": "Not supported."})
            compare(problem.text, "Not supported.")
            compare(run.text, "Add")
            // Cancelled at the passphrase: nothing went wrong.
            addSubkey.settle(false, {"reason": "cancelled", "error": "Cancelled."})
            verify(!problem.visible)
            verify(addSubkey.opened)
            // Done: it goes.
            addSubkey.settle(true, {})
            tryVerify(() => !addSubkey.opened)
        }

        // Without a passphrase the secret part is open to whoever has the
        // file: said while the switch is off, as the desktop says it.
        function test_no_passphrase_is_warned_of() {
            addSubkey.begin()
            tryVerify(() => addSubkey.opened)
            const warning = findByName(addSubkey.contentItem, "subkeyNoPassphrase")
            verify(warning)
            verify(!warning.visible)
            const toggle = findByName(addSubkey.contentItem, "subkeyPassphrase")
            toggle.toggle()
            verify(!toggle.checked)
            verify(warning.visible)
            verify(warning.text.indexOf("passphrase") >= 0)
            compare(warning.text, identityRules.noPassphraseWarning)
            toggle.toggle()
            verify(!warning.visible)
            addSubkey.close()
            tryVerify(() => !addSubkey.visible)
        }

        function test_a_user_id_offers_what_its_key_allows() {
            const all = {"setPrimaryUid": true, "revokeUid": true, "deleteUid": true}
            const other = {"uid": "Al <al@example.org>", "name": "Al",
                           "email": "al@example.org", "primary": false}
            uidSheet.begin(other, all)
            tryVerify(() => uidSheet.opened)
            verify(findByName(uidSheet.contentItem, "uidPrimary").visible)
            verify(findByName(uidSheet.contentItem, "uidRevoke").visible)
            verify(findByName(uidSheet.contentItem, "uidDelete").visible)
            uidSheet.close()

            // The primary one is the key's name: only replaced.
            uidSheet.begin(Object.assign({}, other, {"primary": true}), all)
            verify(!findByName(uidSheet.contentItem, "uidPrimary").visible)
            verify(!findByName(uidSheet.contentItem, "uidRevoke").visible)
            verify(!findByName(uidSheet.contentItem, "uidDelete").visible)
            uidSheet.close()

            // Revoked: neither made primary nor revoked again.
            uidSheet.begin(Object.assign({}, other, {"revoked": true}), all)
            verify(!findByName(uidSheet.contentItem, "uidPrimary").visible)
            verify(!findByName(uidSheet.contentItem, "uidRevoke").visible)
            compare(findByName(uidSheet.contentItem, "uidState").text, "Revoked")
            uidSheet.close()
        }
    }

    // A key group's or a category's page, with something tall above its rows.
    Component {
        id: memberPage

        MemberListPage {
            property alias above: above
            anchors.fill: parent
            emptyName: "nothingInIt"
            emptyText: "No keys in it yet"
            emptyDetail: "Use + to add keys."
            listHeader: Item {
                width: ListView.view.width
                height: above.height
            }

            QtObject {
                id: above
                property real height: 0
            }
        }
    }

    TestCase {
        name: "MemberListPage"
        when: windowShown

        // A long note on an empty group: what says it is empty stays below.
        function test_the_empty_text_keeps_clear_of_what_is_above_it() {
            const page = createTemporaryObject(memberPage, root)
            verify(page !== null)
            const list = page.contentItem.children[0]
            const empty = list.children.find(c => c.objectName === "nothingInIt")
            verify(empty !== undefined && empty.visible)
            tryVerify(() => list.height > 0 && empty.height > 0)
            // With nothing above it, in the middle.
            fuzzyCompare(empty.y + empty.height / 2, list.height / 2, 1)
            for (const height of [100, 400, 700, 1500]) {
                page.above.height = height
                tryVerify(() => list.headerItem.height === height)
                tryVerify(() => empty.y >= list.headerItem.y + height - list.contentY, 1000,
                          "clear of " + height)
            }
        }
    }
}
