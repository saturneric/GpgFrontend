// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import GpgFrontend.Mobile

// The categories one key is in, from a long press on it: ticked in or out at
// once, and a new one made with the key already in it.
BottomSheet {
    id: sheet

    property KeyCategoriesController categories
    // The key: {keyId, name}.
    property var key: ({})
    // What could not be stored, said under the list.
    property string problem: ""

    function begin(k) {
        key = k
        problem = ""
        open()
    }

    // Store the tick @p button (the row of @p choice, or its mark) was
    // given; one not stored shows what is stored again, and says so.
    function store(choice, button) {
        problem = ""
        if (sheet.categories.setMember(choice.modelData.id, sheet.key.keyId || "",
                                       button.checked))
            return
        choice.checked = Qt.binding(() => choice.member)
        choice.indicator.checked = Qt.binding(() => choice.checked)
        problem = qsTr("“%1” could not be changed.").arg(choice.modelData.name)
    }

    objectName: "keyCategoriesSheet"
    inset: 0
    title: qsTr("Categories of %1").arg(key.name || "")

    Label {
        Layout.fillWidth: true
        Layout.leftMargin: Theme.sheetPad
        Layout.rightMargin: Theme.sheetPad
        visible: sheet.categories !== null && sheet.categories.categories.length === 0
        wrapMode: Text.Wrap
        color: Material.secondaryTextColor
        text: qsTr("No categories yet. Make one, and this key is put in it.")
    }

    // One list, without the sheet's spacing between its rows.
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 0

        Repeater {
            model: sheet.categories ? sheet.categories.categories : []

            CheckDelegate {
                id: choice

                required property var modelData
                // Read again whenever a membership changes.
                readonly property bool member: sheet.categories.revision >= 0
                    && sheet.categories.categoriesOf(sheet.key.keyId || "")
                                     .indexOf(modelData.id) >= 0

                objectName: "keyCategoryChoice_" + modelData.id
                Layout.fillWidth: true
                leftPadding: Theme.sheetPad
                text: modelData.name
                checked: member
                onToggled: sheet.store(choice, choice)

                indicator: CheckBox {
                    x: choice.width - width - choice.rightPadding
                    anchors.verticalCenter: parent.verticalCenter
                    checked: choice.checked
                    // The row's mark, not a second stop for a screen reader:
                    // the row says its name and whether it is checked.
                    focusPolicy: Qt.NoFocus
                    Accessible.ignored: true
                    // The row's toggle() would flip it without saying so:
                    // stored here, as a tap on the row stores it.
                    onToggled: sheet.store(choice, choice.indicator)
                }

                contentItem: RowLayout {
                    spacing: 12

                    Rectangle {
                        implicitWidth: 12
                        implicitHeight: 12
                        radius: 6
                        color: choice.modelData.color
                    }

                    Label {
                        Layout.fillWidth: true
                        // Clear of the mark, as the other sheets' rows are.
                        Layout.rightMargin: choice.indicator.width
                                            + choice.spacing
                        text: choice.text
                        elide: Text.ElideRight
                        font.pixelSize: Theme.bodySize
                    }
                }
            }
        }

        ProblemLabel {
            objectName: "keyCategoriesProblem"
            Layout.leftMargin: Theme.sheetPad
            Layout.rightMargin: Theme.sheetPad
            text: sheet.problem
        }

        ListRow {
            objectName: "keyCategoryNew"
            Layout.fillWidth: true
            leftPadding: Theme.sheetPad
            symbol: "add"
            symbolColor: Material.foreground
            text: qsTr("New category")
            // Made with this key in it.
            onClicked: newCategory.begin(sheet.key.keyId || "")
        }
    }

    // No Close of its own: Back, a tap beside it or pulling it down put it
    // away, as every sheet does.

    KeyNewCategory {
        id: newCategory
        categories: sheet.categories
    }
}
