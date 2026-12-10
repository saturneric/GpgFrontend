// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import GpgFrontend.Mobile

// Other apps, such as mail apps, that use the keys through GpgFrontend
// (the OpenPGP API OpenKeychain offered): whether any may ask, and the ones
// allowed, each to be taken back. An app is allowed where it first asks.
Page {
    id: page

    // Not a stop for a screen reader: a page has no name of its own, only
    // its parts do (Qt gives a Page the role of an unnamed tab).
    Accessible.ignored: true

    signal back()

    header: AppBar {
        title: qsTr("Other apps")
        canGoBack: true
        raised: scroller.contentItem.contentY > 0
        onBack: page.back()
    }

    OtherAppsController {
        id: apps
    }

    PageScroller {
        id: scroller

        ColumnLayout {
            objectName: "otherAppsList"
            width: scroller.availableWidth
            spacing: 0

            ListRow {
                id: allow

                objectName: "otherAppsEnabled"
                Layout.fillWidth: true
                Layout.topMargin: 8
                text: qsTr("Let other apps use your keys")
                detail: qsTr("Mail apps such as Thunderbird or FairEmail can "
                             + "then encrypt, decrypt and sign with them. Each "
                             + "app asks you first.")
                // The row is the one control, its state said with its name
                // (checkable, so TalkBack reads it), the switch only drawn.
                checkable: true
                checked: apps.enabled
                onToggled: checked = Qt.binding(() => apps.enabled)
                onClicked: apps.enabled = !apps.enabled

                Switch {
                    Accessible.ignored: true
                    checked: apps.enabled
                    onToggled: apps.enabled = checked
                }
            }

            SectionHeader {
                Layout.fillWidth: true
                text: qsTr("Allowed apps")
            }

            Repeater {
                model: apps.apps

                ListRow {
                    id: row

                    required property var modelData
                    required property int index

                    objectName: "otherApp_" + index
                    Layout.fillWidth: true
                    enabled: apps.enabled
                    text: modelData.label
                    detail: modelData.allowed.length > 0
                            ? qsTr("%1, allowed %2").arg(modelData.package)
                                                    .arg(modelData.allowed)
                            : modelData.package
                    onClicked: {
                        confirmRemove.app = row.modelData
                        confirmRemove.open()
                    }

                    BarButton {
                        text: qsTr("Remove %1").arg(row.modelData.label)
                        icon.source: Theme.icon("close")
                        onClicked: row.clicked()
                    }
                }
            }

            Label {
                objectName: "noOtherApps"
                Layout.fillWidth: true
                Layout.margins: Theme.gap
                visible: apps.apps.length === 0
                wrapMode: Text.Wrap
                color: Material.secondaryTextColor
                text: qsTr("None yet. In a mail app, choose GpgFrontend as "
                           + "its OpenPGP app; it asks you here the first "
                           + "time.")
            }
        }
    }

    MessageAlert {
        id: confirmRemove

        property var app: ({})

        title: qsTr("Remove “%1”?").arg(app.label || "")
        message: qsTr("It can no longer use your keys. If it asks again, you "
                      + "are asked again.")
        acceptText: qsTr("Remove")
        destructive: true
        onAccepted: {
            apps.remove(app.package)
            done.show(qsTr("“%1” can no longer use your keys.").arg(app.label))
        }
    }

    Snackbar {
        id: done
    }
}
