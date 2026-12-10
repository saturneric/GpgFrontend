// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Dialogs
import QtQuick.Layouts
import GpgFrontend.Mobile

// The profiles on this phone: which one is open, opening another (the app
// starts again), a new one, and a profile to a file and back. Renaming and
// deleting profiles are the desktop's.
Page {
    id: page

    // Not a stop for a screen reader: a page has no name of its own, only
    // its parts do (Qt gives a Page the role of an unnamed tab).
    Accessible.ignored: true

    signal back()

    // What the page last said in passing (a pop-up, not in the item tree).
    readonly property alias notice: done
    readonly property alias sheet: profileSheet

    header: AppBar {
        title: qsTr("Profiles")
        canGoBack: true
        raised: scroller.contentItem.contentY > 0
        onBack: page.back()
    }

    ProfilesController {
        id: profileStore
    }

    // Signals named Signal... have no handler property in QML.
    Component.onCompleted: {
        profileStore.SignalFailed.connect(function(error) { done.show(error) })
        profileStore.SignalExported.connect(function(ok, error) {
            done.show(ok ? qsTr("The profile is exported. Keep the "
                                + "passphrase safe.")
                         : error)
        })
        profileStore.SignalPassphraseNeeded.connect(function(error) {
            profileSheet.begin("import", error)
        })
        profileStore.SignalNameNeeded.connect(function(name, error) {
            profileSheet.askName(name, error)
        })
        profileStore.SignalImported.connect(function(ok, error, id, name, note) {
            if (!ok) {
                done.show(error)
                return
            }
            confirmOpen.profileId = id
            confirmOpen.profileName = name
            confirmOpen.note = note || ""
            confirmOpen.title = qsTr("“%1” is imported").arg(name)
            confirmOpen.open()
        })
    }

    PageScroller {
        id: scroller

        ColumnLayout {
            width: scroller.availableWidth
            spacing: 0

            SectionHeader {
                Layout.fillWidth: true
                topPadding: 8
                text: qsTr("On this phone")
            }

            Repeater {
                model: profileStore.profiles

                ListRow {
                    id: profileRow

                    required property var modelData

                    objectName: "profile_" + modelData.id
                    Layout.fillWidth: true
                    text: modelData.name
                    detail: modelData.current ? qsTr("In use") : ""
                    selected: modelData.current
                    enabled: !profileStore.busy
                    onClicked: {
                        if (modelData.current) return
                        confirmOpen.profileId = modelData.id
                        confirmOpen.profileName = modelData.name
                        confirmOpen.title = qsTr("Open “%1”?").arg(modelData.name)
                        confirmOpen.open()
                    }

                    Icon {
                        visible: profileRow.modelData.current
                        symbol: "check_circle"
                        color: Material.accentColor
                    }
                }
            }

            ListRow {
                objectName: "newProfile"
                Layout.fillWidth: true
                symbol: "add"
                text: qsTr("New profile")
                enabled: !profileStore.busy
                onClicked: profileSheet.begin("create")
            }

            SectionHeader {
                Layout.fillWidth: true
                text: qsTr("Backup")
            }

            ListRow {
                objectName: "exportProfile"
                Layout.fillWidth: true
                symbol: "save"
                text: qsTr("Export this profile")
                detail: qsTr("One file with its keys and settings, sealed with "
                             + "a passphrase. The desktop opens it too.")
                enabled: !profileStore.busy
                onClicked: profileSheet.begin("export")
            }

            ListRow {
                objectName: "importProfile"
                Layout.fillWidth: true
                symbol: "note_add"
                text: qsTr("Import a profile")
                detail: qsTr("From a profile file (.gfp), made here or on the "
                             + "desktop. It is added beside this one.")
                enabled: !profileStore.busy
                onClicked: importDialog.open()
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.margins: Theme.gap
                visible: profileStore.busy
                spacing: Theme.gap

                // Made only while seen: switched off out of sight (the
                // page left while the file was worked on), it kept the
                // window drawing frame after frame.
                Loader {
                    active: profileStore.busy && page.visible
                    Layout.preferredWidth: 32
                    Layout.preferredHeight: 32
                    sourceComponent: BusyIndicator {}
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    text: qsTr("Working on the profile file…")
                }
            }
        }
    }

    ProfileSheet {
        id: profileSheet
        profiles: profileStore

        onAccepted: function(value) {
            if (mode === "create") {
                const id = profileStore.create(value)
                if (id.length === 0) return
                confirmOpen.profileId = id
                confirmOpen.profileName = value.trim()
                confirmOpen.title = qsTr("“%1” is ready").arg(value.trim())
                confirmOpen.open()
            } else if (mode === "export") {
                // Held by the controller, in secure memory, until the
                // picker answers: not in a property of the page.
                profileStore.holdExportPassphrase(value)
                exportDialog.currentFile = profileStore.exportFileName()
                exportDialog.open()
            } else if (mode === "name") {
                profileStore.importAs(value)
            } else {
                profileStore.importWith(value)
            }
        }
        onDismissed: if (mode === "import" || mode === "name") profileStore.cancelImport()
    }

    FileDialog {
        id: exportDialog
        fileMode: FileDialog.SaveFile
        onAccepted: profileStore.exportHeldTo(selectedFile)
        onRejected: profileStore.dropExportPassphrase()
    }

    OpenDialog {
        id: importDialog
        onAccepted: profileStore.importFrom(selectedFile)
    }

    MessageAlert {
        id: confirmOpen

        property string profileId
        property string profileName
        // What the import has to say of the profile (a key database that
        // did not travel); said first.
        property string note

        message: (note.length > 0 ? note + "\n\n" : "")
                 + qsTr("GpgFrontend starts again and opens “%1”. It opens "
                      + "this profile until you choose another.")
                 .arg(profileName) + "\n\n"
                 + qsTr("What is not saved goes: the text on the Text page, files "
                        + "made and not saved, and operations under way.")
        acceptText: qsTr("Open")
        acceptObjectName: "openProfile"
        onAccepted: profileStore.switchTo(profileId)
    }

    Snackbar {
        id: done
    }
}
