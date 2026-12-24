// SPDX-License-Identifier: GPL-3.0-or-later

pragma Singleton

import QtQuick
import GpgFrontend.Mobile

// The words every page uses for the same things: operations and how they
// went, what is wrong with a key, the three facts of a signature. One place,
// so the status line, the sheet and the lists never say a thing two ways.
QtObject {
    // A key as a person knows it: their nickname for it, the name, else the address, else its ID
    // (one no longer here has the ID its fingerprint carries, put there by
    // C++: a v4 key's is the end of it, a v6 key's the start).
    function keyName(key) {
        if (!key) return ""
        return key.nickname || key.name || key.email || key.keyId || key.fingerprint || ""
    }

    // What a file is (FileWorkspace.typeOf), and that only its name says so
    // unless its bytes did: an archive or a message is never vouched for by
    // a name.
    function fileType(type) {
        if (!type || type.kind === undefined) return ""
        let name = ""
        switch (type.kind) {
        case "message": name = qsTr("OpenPGP message"); break
        case "signature": name = qsTr("OpenPGP signature"); break
        case "key": name = qsTr("OpenPGP key"); break
        case "key_package": name = qsTr("Key package"); break
        case "armored": name = qsTr("ASCII-armored OpenPGP data"); break
        case "tar": name = qsTr("TAR archive"); break
        case "zip": name = qsTr("ZIP archive"); break
        case "folder": return qsTr("Folder")
        case "not_openpgp": return qsTr("Not OpenPGP data, whatever its name says")
        case "archive":
            return type.verified ? qsTr("OpenPGP message · an archive by its name")
                                 : qsTr("Encrypted archive · by its name")
        default:
            if ((type.mime || "").length === 0) return qsTr("File")
            name = type.mime
        }
        return type.verified ? name : qsTr("%1 · by its name").arg(name)
    }

    // The word under the desktop's stamp, for the same report: its headline,
    // which the report carries in the shell's words ("Partially failed",
    // "Not supported"). By severity only for a record without one.
    function reportWord(report) {
        if (report.cancelled === true) return qsTr("Cancelled")
        if ((report.headline || "").length > 0) return report.headline
        switch (report.severity) {
        case "ok": return qsTr("Success")
        case "warn": return qsTr("Warning")
        // Nothing to grade (no outcome the report could weigh): said as
        // done, never as an error.
        case "neutral": return qsTr("Done")
        default: return qsTr("Error")
        }
    }

    // A key in a list: the person's nickname for it, its name, else its
    // address, else its key ID.
    function keyTitle(name, email, keyId, nickname) {
        return nickname ? nickname : name.length > 0 ? name : email.length > 0 ? email : keyId
    }

    // What stands under that title: the address, after the key's own name
    // where a nickname is on top, so whose key it is stays in sight.
    function keySubtitle(name, email, nickname) {
        if (!nickname) return name.length > 0 ? email : ""
        return [name, email].filter(t => t.length > 0).join(" \u00b7 ")
    }

    // A key of a result (a signer, a recipient): the person's nickname never
    // stands without the user ID the result speaks of.
    function resultKey(entry) {
        const own = entry.uid || entry.keyId || entry.fingerprint || ""
        return entry.nickname ? entry.nickname + " (" + own + ")" : own
    }

    // What of a key's secret is here, as GnuPG's listing marks it
    // (KeyRoleModel's secretState): pub, sec, sec# (secret subkeys only),
    // sec> (the primary on a card). Not words: GnuPG's own short marks.
    function keyTag(secretState) {
        switch (secretState) {
        case "full": return "sec"
        case "partial": return "sec#"
        case "card": return "sec>"
        case "none": return "pub"
        default: return ""
        }
    }

    // The same, read out.
    function keyTagDescription(secretState) {
        switch (secretState) {
        case "full": return qsTr("Public and secret key")
        case "partial": return qsTr("Public key, secret subkeys only")
        case "card": return qsTr("Public key, secret key on a smart card")
        case "none": return qsTr("Public key only")
        default: return ""
        }
    }

    // What a key can do in GnuPG's letters (KeyRoleModel's capabilities:
    // "CESA", "CSE", "ES"), in words: "Certify, Encrypt, Sign", in the
    // letters' order.
    function capabilityWords(letters) {
        const words = {"C": qsTr("Certify"), "E": qsTr("Encrypt"),
                       "S": qsTr("Sign"), "A": qsTr("Authenticate")}
        return (letters || "").split("").filter(l => words[l] !== undefined)
                              .map(l => words[l]).join(", ")
    }

    // A subkey's mark: ssb with its secret, ssb> on a card, else sub.
    function subkeyTag(secret, card) {
        return card ? "ssb>" : secret ? "ssb" : "sub"
    }

    // What a key import brought (KeyImportController.result, or the key
    // package import's), as the Import keys sheet says it: its words keep
    // that sheet's context. @p imported: something new came in. Keys that
    // did not get in are said first, in the desktop's import report's words,
    // as its grade (r.outcome, the shell's) leads with them.
    function importOutcome(r, imported) {
        const considered = r.considered || 0
        const said = []
        if (r.outcome === "some_not_imported")
            said.push(qsTranslate("GpgFrontend::UI::KeyImportDetailDialog",
                                  "%1 of %n key(s) could not be imported.", "",
                                  considered).arg(r.notImported))
        else if (r.outcome === "check_limit_reached")
            said.push(qsTranslate("GpgFrontend::UI::KeyImportDetailDialog",
                                  "%1 of %n key(s) carried more signatures than are checked; "
                                  + "those past the limit were not imported.", "",
                                  considered).arg(r.checkLimitReached))
        if (imported) {
            // Keys counted once, a secret key with its public part; what a
            // key already here gained is said apart.
            if (r.imported > 0)
                said.push(qsTranslate("ImportSheet", "Imported %n key(s).", "", r.imported))
            if (r.updated > 0)
                said.push(qsTranslate("ImportSheet", "Updated %n key(s).", "", r.updated))
            if (r.secretAdded > 0)
                said.push(qsTranslate("ImportSheet", "Added the secret part of %n key(s).",
                                      "", r.secretAdded))
            return said.join(" ")
        }
        if (said.length > 0) return said.join(" ")
        if (r.unchanged > 0) return qsTranslate("ImportSheet", "You already have these keys.")
        return qsTranslate("ImportSheet", "No key was imported.")
    }

    // How many keys are chosen: "1 key selected", "3 keys selected"; a
    // plural, as memberCount's: languages count more forms than two.
    function selectedCount(count) {
        return qsTr("%n key(s) selected", "", count)
    }

    // How many keys a group holds: "3 keys", "1 key", "No keys yet".
    function memberCount(count) {
        if (count === 0) return qsTr("No keys yet")
        return qsTr("%n key(s)", "", count)
    }

    // Why Encrypt or Sign cannot run, as the toolbox heads its answer.
    function block(reason) {
        switch (reason) {
        case "no_recipients": return qsTr("Choose who can read it.")
        case "recipient_issue": return qsTr("Some chosen keys cannot be used. Remove them or choose others.")
        case "no_signer": return qsTr("Choose a key to sign with.")
        case "signer_issue": return qsTr("The signing key cannot be used. Choose another.")
        default: return ""
        }
    }

    function running(op) {
        switch (op) {
        case "encrypt": return qsTr("Encrypting…")
        case "decrypt": return qsTr("Decrypting…")
        case "sign": return qsTr("Signing…")
        default: return qsTr("Verifying…")
        }
    }

    // An operation as a menu or button names it: "Encrypt & Sign".
    function operationLabel(op) {
        switch (op) {
        case "encrypt": return qsTr("Encrypt")
        case "encrypt_sign": return qsTr("Encrypt & Sign")
        case "symmetric": return qsTr("Encrypt with a passphrase")
        case "decrypt": return qsTr("Decrypt")
        case "decrypt_verify": return qsTr("Decrypt & Verify")
        case "sign": return qsTr("Sign")
        case "verify": return qsTr("Verify")
        default: return ""
        }
    }

    // @p text for an Action, a menu item's or a button's: an ampersand there
    // marks a shortcut unless doubled.
    function actionText(text) {
        return text.replace(/&/g, "&&")
    }

    // The operation by name, as the desktop's report heads it.
    function operationName(op) {
        switch (op) {
        case "encrypt": return qsTr("Encrypt Operation")
        case "decrypt": return qsTr("Decrypt Operation")
        case "sign": return qsTr("Sign Operation")
        default: return qsTr("Verify Operation")
        }
    }

    function done(op) {
        switch (op) {
        case "encrypt": return qsTr("Encrypted")
        case "decrypt": return qsTr("Decrypted")
        case "sign": return qsTr("Signed")
        default: return qsTr("Verified")
        }
    }

    function failed(op) {
        switch (op) {
        case "encrypt": return qsTr("Not encrypted")
        case "decrypt": return qsTr("Not decrypted")
        case "sign": return qsTr("Not signed")
        default: return qsTr("Not verified")
        }
    }

    // A record's headline: what happened, in a word or two.
    function title(record) {
        if (!record || record.operation === undefined) return ""
        switch (record.phase) {
        case "queued": return qsTr("Waiting")
        case "running": return running(record.operation)
        case "waiting_passphrase": return qsTr("Waiting for the passphrase")
        case "cancelled": return qsTr("Cancelled")
        case "failed": return failed(record.operation)
        default:
            // A verification that ran is "Verified" only if a signature holds.
            if (record.operation === "verify") {
                const sigs = (record.report || {}).signatures || []
                if (sigs.length === 0) return qsTr("No signature found")
                // Every signature, not the first: one that fails is a
                // problem; one only not checked (no key) says so.
                const facts = sigs.map(s => s.signature)
                // One that holds by a key that does not (revoked, not
                // allowed to sign) is a problem all the same, as its colour.
                if (facts.every(f => f === "valid"))
                    return sigs.some(s => s.verdict === "bad") ? qsTr("Signature problem")
                                                              : qsTr("Signature checked")
                if (facts.every(f => f === "valid" || f === "unchecked"))
                    return qsTr("Signature not checked")
                return qsTr("Signature problem")
            }
            return done(record.operation)
        }
    }

    // Why it ended without an engine saying so.
    function reason(word) {
        switch (word) {
        case "stopped": return qsTr("Stopped before it started.")
        case "removed": return qsTr("Its file was removed from the list.")
        case "closed": return qsTr("Stopped when the app closed it.")
        default: return ""
        }
    }

    // Why @p op cannot start with what is chosen now, the same on every
    // page; empty when the keys are not why.
    function startRefusal(op) {
        if (op === "encrypt" && !WorkSelection.passphraseMode
                && WorkSelection.recipients.length === 0)
            return block("no_recipients")
        return ""
    }

    // Why an operation failed, in a few words, by the kind ResultPresenter
    // names (report.reason); empty for a kind with no words of its own.
    function failureReason(kind) {
        switch (kind) {
        case "no_secret_key": return qsTr("No matching secret key")
        case "no_public_key": return qsTr("Public key not found")
        case "no_key": return qsTr("Key not found")
        case "bad_passphrase": return qsTr("Wrong passphrase")
        case "no_passphrase": return qsTr("No passphrase given")
        case "not_openpgp": return qsTr("Not OpenPGP data")
        case "damaged": return qsTr("Damaged data")
        case "decrypt_failed": return qsTr("Could not be decrypted")
        case "bad_signature": return qsTr("Bad signature")
        case "key_expired": return qsTr("Key expired")
        case "key_revoked": return qsTr("Key revoked")
        case "unsupported_algorithm": return qsTr("Unsupported algorithm")
        default: return ""
        }
    }

    // The same, as a sentence that says what it means.
    function failureExplanation(kind) {
        switch (kind) {
        case "no_secret_key":
            // A file or a text: not "this message" for a file.
            return qsTr("This cannot be decrypted because no matching secret "
                        + "key is available.")
        case "no_public_key":
            return qsTr("The public key this needs is not in your keys.")
        case "no_key":
            return qsTr("The key this needs is not in your keys.")
        case "bad_passphrase":
            return qsTr("The passphrase was wrong. Try again with the right one.")
        case "no_passphrase":
            return qsTr("No passphrase was given, so the key could not be used.")
        case "not_openpgp":
            return qsTr("This is not OpenPGP data, or not complete.")
        case "damaged":
            return qsTr("The OpenPGP data is damaged and cannot be read.")
        case "decrypt_failed":
            return qsTr("The message could not be decrypted. It may be damaged "
                        + "or made for another key.")
        case "bad_signature":
            return qsTr("The signature does not match the data.")
        case "key_expired":
            return qsTr("The key has expired and can no longer be used for this.")
        case "key_revoked":
            return qsTr("The key was revoked and can no longer be used for this.")
        case "unsupported_algorithm":
            return qsTr("This uses an algorithm this app does not support.")
        default: return ""
        }
    }

    // What a record was for: "the text", or the file's name.
    function target(record) {
        const targets = (record && record.targets) || []
        if (targets.length === 0) return ""
        if (targets[0].fileId < 0) return qsTr("Text")
        if (targets.length > 1)
            return qsTr("%1 with %2").arg(targets[0].name).arg(targets[1].name)
        return targets[0].name
    }

    // The signature that says most of several: the worst, as
    // Theme.signaturesTone() colours them; null when there is none.
    function worstSignature(signatures) {
        let worst = null
        let rank = -1
        for (const sig of signatures || []) {
            const tone = Theme.signatureTone(sig)
            const r = tone === Theme.danger ? 2 : tone === Theme.warning ? 1 : 0
            if (r > rank) {
                rank = r
                worst = sig
            }
        }
        return worst
    }

    // A signature in a few words, for a line: its own fact, or, when it
    // holds but its key does not, the key's.
    function signatureSummary(sig) {
        if (sig.signature === "valid" && sig.verdict === "bad") {
            switch (sig.keyStatus) {
            case "revoked": return qsTr("Made by a revoked key")
            case "expired": return qsTr("Made by an expired key")
            case "not_authorized": return qsTr("Made by a key not allowed to sign")
            default: return qsTr("Made by a key with problems")
            }
        }
        return signatureFact(sig.signature)
    }

    // The three facts of a signature, apart.
    function signatureFact(word) {
        switch (word) {
        case "valid": return qsTr("Valid")
        case "invalid": return qsTr("Invalid: the content or signature was changed")
        case "expired": return qsTr("Valid, but the signature has expired")
        case "rejected": return qsTr("Not valid: the key had expired when it signed")
        default: return qsTr("Could not be checked")
        }
    }

    function keyStatusFact(word) {
        switch (word) {
        case "ok": return qsTr("OK")
        case "missing": return qsTr("Not in your keys")
        case "expired": return qsTr("Expired")
        case "revoked": return qsTr("Revoked")
        case "not_authorized": return qsTr("Not allowed to sign")
        default: return qsTr("Has problems")
        }
    }

    function identityFact(word) {
        switch (word) {
        case "trusted": return qsTr("Trusted")
        case "not_trusted": return qsTr("Not fully trusted")
        default: return qsTr("Not assessed")
        }
    }

    // What a key or subkey can do (KeyActionsController's usage map), as
    // the desktop lists it: "Certify, Sign".
    function usage(u) {
        if (!u) return ""
        // GnuPG's letter order, as capabilityWords() and the desktop say it.
        return [u.certify === true ? qsTr("Certify") : "",
                u.encrypt === true ? qsTr("Encrypt") : "",
                u.sign === true ? qsTr("Sign") : "",
                u.authenticate === true ? qsTr("Authenticate") : ""]
               .filter(t => t.length > 0).join(", ")
    }

    // A key's or subkey's state in a few words: revoked, disabled, expired,
    // or until when it is valid. A key's list status (the shell's, which the
    // key list shows) decides where there is one, so the key's page never
    // names another state than its row; a subkey has only its flags.
    function keyState(k) {
        if (!k) return ""
        const status = k.status || (k.revoked === true ? "revoked"
                                    : k.disabled === true ? "disabled"
                                    : k.expired === true ? "expired" : "ok")
        const when = Theme.date(k.expires)
        switch (status) {
        case "revoked": return qsTr("Revoked")
        case "disabled": return qsTr("Disabled")
        case "expired":
            return when.length > 0 ? qsTr("Expired on %1").arg(when) : qsTr("Expired")
        }
        return when.length > 0 ? qsTr("Valid until %1").arg(when)
                               : qsTr("Does not expire")
    }
}
