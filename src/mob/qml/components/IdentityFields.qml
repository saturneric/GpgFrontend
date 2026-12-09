// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import GpgFrontend.Mobile

// A user ID as a new key's and an added one's are typed: a name, an email
// and a comment, each with what is wrong with it under it, by the rule the
// checker follows. The sheet that shows them says what each is for.
ColumnLayout {
    id: fields

    // What judges the user ID: a KeyActionsController, or a test's stand-in.
    required property var checker
    // Each field's objectName is it followed by Name, Email or Comment, and
    // its problem's by NameProblem, EmailProblem or CommentProblem.
    property string prefix
    property string namePlaceholder
    property string emailPlaceholder
    property string commentPlaceholder

    property alias name: nameField.text
    property alias email: emailField.text
    property alias comment: commentField.text
    // What is wrong with the user ID typed: {ok, name, email, comment}.
    readonly property var identity: checker.checkIdentity(name, email, comment)

    function clear() {
        nameField.clear()
        emailField.clear()
        commentField.clear()
    }

    Layout.fillWidth: true
    // As the sheet lays out its own content.
    spacing: 12

    TextField {
        id: nameField
        objectName: fields.prefix + "Name"
        Layout.fillWidth: true
        placeholderText: fields.namePlaceholder
    }

    // As the desktop: a name not typed yet is not yet wrong.
    ProblemLabel {
        objectName: fields.prefix + "NameProblem"
        text: nameField.text.length > 0 ? fields.identity.name : ""
    }

    TextField {
        id: emailField
        objectName: fields.prefix + "Email"
        Layout.fillWidth: true
        placeholderText: fields.emailPlaceholder
        inputMethodHints: Qt.ImhEmailCharactersOnly | Qt.ImhNoAutoUppercase
    }

    ProblemLabel {
        objectName: fields.prefix + "EmailProblem"
        text: fields.identity.email
    }

    TextField {
        id: commentField
        objectName: fields.prefix + "Comment"
        Layout.fillWidth: true
        placeholderText: fields.commentPlaceholder
    }

    ProblemLabel {
        objectName: fields.prefix + "CommentProblem"
        text: fields.identity.comment
    }
}
