/**
 * Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
 *
 * This file is part of GpgFrontend.
 *
 * GpgFrontend is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * GpgFrontend is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
 *
 * The initial version of the source code is inherited from
 * the gpg4usb project, which is under GPL-3.0-or-later.
 *
 * All the source code of GpgFrontend was modified and released by
 * Saturneric <eric@bktus.com> starting on May 12, 2021.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 */

#include "MainWindow.h"
#include "core/function/GFBufferFactory.h"
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/module/ModuleManager.h"
#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/MemoryUtils.h"
#include "shell/present/GpgOperaResult.h"
#include "shell/present/InfoBoardCardConverter.h"
#include "shell/present/InfoBoardReport.h"
#include "shell/present/KeyPresentation.h"
#include "shell/result_analyse/GpgResultAnalyse.h"
#include "ui/UIModuleManager.h"
#include "ui/dialog/KeysPicker.h"
#include "ui/function/FileTypeUtils.h"
#include "ui/function/GpgErrorMessageBox.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/function/ImportKey.h"
#include "ui/function/ProfileController.h"
#include "ui/function/SetOwnerTrustLevel.h"
#include "ui/function/ShowKeyDetails.h"
#include "ui/widgets/FindWidget.h"
#include "ui/widgets/InfoBoardWidget.h"
#include "ui/widgets/KeyList.h"
#include "ui/widgets/PlainTextEditorPage.h"
#include "ui/widgets/TextEdit.h"
#include "ui/widgets/TextEditTabWidget.h"

namespace GpgFrontend::UI {

namespace {

/// The current tab's content, prepared for a module operation.
///
/// Two things used to differ between the six SlotCustom* paths and both were
/// wrong in at least one of them: decrypt and verify encoded the text as
/// Latin-1 while every result came back decoded as UTF-8, so any non-ASCII
/// subject or body was corrupted on the way through; and only those two
/// restored CRLF, even though MIME is CRLF-delimited on every path. Going
/// through one helper is what stops them drifting apart again.
///
/// Reading also flushes a module tab's structured view, so the bytes can never
/// be behind what the user sees.
auto CurrentTabOperationPayload(TextEdit* edit, quint64* token = nullptr)
    -> std::optional<GFBuffer>;

/// A module page's subject, exactly as it is, and its token: a message from a
/// server is already in the octets it was signed or encrypted in.
auto CurrentPageSubjectPayload(TextEdit* edit, quint64* token)
    -> std::optional<GFBuffer> {
  auto bytes = edit->CurPageSubjectForOperation(token);
  if (!bytes.has_value()) return std::nullopt;
  GFBuffer buffer(*bytes);
  WipeByteArray(*bytes);
  auto base64 = GFBufferFactory::ToBase64(buffer);
  if (!base64) return std::nullopt;
  return base64;
}

auto CurrentTabOperationPayload(TextEdit* edit, quint64* token)
    -> std::optional<GFBuffer> {
  if (edit->TabWidget()->CurModulePage() != nullptr) {
    return CurrentPageSubjectPayload(edit, token);
  }
  auto text = edit->CurPlainTextForOperation();

  // Normalize to LF first so an already-CRLF document does not become CRCRLF.
  text.replace("\r\n", "\n");
  text.replace("\n", "\r\n");

  GFBuffer buffer(text);
  WipeString(text);

  auto base64 = GFBufferFactory::ToBase64(buffer);
  if (!base64) return std::nullopt;
  return base64;
}

/// The current tab's content for a VERIFY, exactly as the document holds it.
///
/// Deliberately not CurrentTabOperationPayload(): that rewrites every line
/// ending to CRLF, which is right for content about to be signed or encrypted
/// and wrong for content about to be judged. A signature covers exact octets,
/// so repairing them first answers a question about a document the user does
/// not have -- a message whose line endings were rewritten after signing
/// verified cleanly here while the message surface, reading the real bytes,
/// called it a forgery. The bytes are judged as they stand; that they are no
/// longer canonical is something the report says, not something it fixes.
auto CurrentTabVerifyPayload(TextEdit* edit, quint64* token = nullptr)
    -> std::optional<GFBuffer> {
  if (edit->TabWidget()->CurModulePage() != nullptr) {
    return CurrentPageSubjectPayload(edit, token);
  }
  auto bytes = edit->CurDocumentBytesForOperation();

  GFBuffer buffer(bytes);
  WipeByteArray(bytes);

  auto base64 = GFBufferFactory::ToBase64(buffer);
  if (!base64) return std::nullopt;
  return base64;
}

/// The board's status for a module's result_status: negative is a failure,
/// positive a success, zero a warning.
auto InfoBoardStatusOf(int status) -> InfoBoardStatus {
  if (status < 0) return kINFO_ERROR_CRITICAL;
  if (status > 0) return kINFO_ERROR_OK;
  return kINFO_ERROR_WARN;
}

}  // namespace

void MainWindow::slot_find() {
  if (edit_->TabCount() == 0 || edit_->CurTextPage() == nullptr) {
    return;
  }

  // A document its view persists: the page holds none of the text.
  if (edit_->CurPageTextEdit()->IsModulePersisted()) {
    edit_->CurPageTextEdit()->ModuleFindRequested();
    return;
  }
  // Held for a module that is not running: the page holds its record, which
  // is nothing to search.
  if (edit_->CurPageTextEdit()->AwaitsModule()) return;

  // At first close verifynotification, if existing
  edit_->CurPageTextEdit()->CloseNoteByClass("FindWidget");

  auto* fw = new FindWidget(this, edit_->CurTextPage());
  edit_->CurPageTextEdit()->ShowNotificationWidget(fw, "FindWidget");
}

/*
 * Append the public keys to the current tab, all in one armor: the checked
 * keys, or the selected ones when none is checked, as the key manager's
 * export takes them.
 */
void MainWindow::slot_append_selected_keys() {
  auto keys = m_key_list_->GetCheckedKeys();
  if (keys.empty()) keys = m_key_list_->GetSelectedKeys();
  if (keys.empty()) return;

  // On the GPG runner: under GnuPG the export is a gpg run, which waits on
  // the keyring lock.
  const auto channel = m_key_list_->GetCurrentGpgContextChannel();
  auto gf_buffer = std::make_shared<GFBuffer>();
  const QPointer<MainWindow> self(this);
  const auto err = GpgOperaHelper::RunOffGuiThread(
      this, tr("Exporting"), channel, [=]() -> GFError {
        auto [err, buffer] =
            KeyImportExportOperation::GetInstance(channel).ExportKeys(
                keys, false, true, false);
        *gf_buffer = buffer;
        return err;
      });
  if (self == nullptr) return;
  if (!err.Ok()) {
    RaiseMessageBox(this, err);
    return;
  }

  auto key_text = gf_buffer->ConvertToQByteArray();

  // A structured document has a proper place for a key -- an
  // application/pgp-keys part -- so its view is offered the key first. Only a
  // tab that has no opinion about where a key goes gets the armor pasted in.
  const auto name = keys.size() == 1 ? QString("%1.asc").arg(keys.front()->ID())
                                     : QString("public-keys.asc");
  if (edit_->AttachPublicKeyToCurPage(key_text, name) == 0) {
    edit_->SlotAppendText2CurTextPage(key_text);
  }

  WipeByteArray(key_text);
}

void MainWindow::slot_append_keys_create_datetime() {
  auto key = m_key_list_->GetSelectedKey();
  if (key == nullptr) return;

  // Whole phrases, so a translation may place the time where its language
  // puts it.
  const auto created = key->CreationTime();
  edit_->SlotAppendText2CurTextPage(
      tr("%1 (Local Time)").arg(QLocale().toString(created)) + "\n" +
      tr("%1 (UTC)").arg(QLocale().toString(created.toUTC())) + "\n");
}

void MainWindow::slot_append_keys_expire_datetime() {
  auto key = m_key_list_->GetSelectedKey();
  if (key == nullptr) return;

  // A key that never expires reports the epoch, which would print as
  // 1 January 1970.
  const auto expires = Shell::ExpiryOrNull(key.get());
  if (expires.isNull()) {
    edit_->SlotAppendText2CurTextPage(QObject::tr("Never") + "\n");
    return;
  }
  edit_->SlotAppendText2CurTextPage(
      tr("%1 (Local Time)").arg(QLocale().toString(expires)) + "\n" +
      tr("%1 (UTC)").arg(QLocale().toString(expires.toUTC())) + "\n");
}

void MainWindow::slot_append_keys_fingerprint() {
  auto key = m_key_list_->GetSelectedKey();
  if (key == nullptr) return;

  auto fingerprint_format_str =
      Shell::FormatFingerprint(key->Fingerprint()) + "\n";

  edit_->SlotAppendText2CurTextPage(fingerprint_format_str);
}

void MainWindow::slot_copy_mail_address_to_clipboard() {
  auto key = m_key_list_->GetSelectedKey();
  if (key == nullptr) return;

  QClipboard* cb = QApplication::clipboard();
  cb->setText(key->Email());
}

void MainWindow::slot_copy_default_uid_to_clipboard() {
  auto key = m_key_list_->GetSelectedKey();
  if (key == nullptr || key->KeyType() != GpgAbstractKeyType::kGPG_KEY) return;

  // A key whose user IDs were all dropped has none to copy.
  const auto gpg_key = qSharedPointerDynamicCast<GpgKey>(key);
  if (gpg_key == nullptr) return;
  const auto uids = gpg_key->UIDs();
  if (uids.empty()) return;

  QClipboard* cb = QApplication::clipboard();
  cb->setText(uids.front().GetUID());
}

void MainWindow::slot_copy_key_id_to_clipboard() {
  auto key = m_key_list_->GetSelectedKey();
  if (key == nullptr) return;

  QClipboard* cb = QApplication::clipboard();
  cb->setText(key->ID());
}

void MainWindow::slot_show_key_details() {
  auto keys = m_key_list_->GetSelectedKeys();
  if (keys.isEmpty()) return;

  ShowKeyDetails(this, m_key_list_->GetCurrentGpgContextChannel(),
                 keys.front());
}

void MainWindow::slot_show_key_notes() {
  const auto keys = m_key_list_->GetSelectedKeys();
  if (keys.size() != 1) return;

  ShowKeyDetails(this, m_key_list_->GetCurrentGpgContextChannel(), keys.front(),
                 KeyDetailsPage::kNOTES);
}

void MainWindow::slot_set_owner_trust_level_of_key() {
  auto keys = m_key_list_->GetSelectedKeys();
  if (keys.empty()) return;

  auto* f = new SetOwnerTrustLevel(this);
  f->Exec(m_key_list_->GetCurrentGpgContextChannel(), keys.front());
  f->deleteLater();
}

void MainWindow::SlotOpenFile(const QString& path) {
  // A profile file is not a document: showing its bytes in the editor is never
  // what was meant, and today it does not even get that far -- it is refused as
  // binary. Caught here rather than in the file panel because both ways of
  // opening a file there, the double-click and the context menu, arrive here.
  //
  // Not where profiles are not offered: a sandboxed build has no window to open
  // one in, so there a .gfp goes to the editor like any other file.
  if (!IsRunningInAppSandbox() && IsProfilePackageFile(QFileInfo(path))) {
    handle_profile_package_from_file_view(path);
    return;
  }

  edit_->SlotOpenFile(path);
}

void MainWindow::slot_refresh_current_file_view() {
  if (edit_->CurFilePage() != nullptr) {
    edit_->CurFilePage()->update();
  }
}

void MainWindow::slot_import_key_from_edit() {
  if (edit_->TabCount() == 0 || edit_->CurPageTextEdit() == nullptr) return;

  auto plain_text = edit_->CurPlainTextForOperation().toUtf8();
  ImportKeys(this, m_key_list_->GetCurrentGpgContextChannel(),
             GFBuffer(plain_text));

  WipeByteArray(plain_text);
}

void MainWindow::slot_verifying_unknown_signature_helper(
    const QStringList& fprs) {
  // Only offered when a module answers the request made below.
  if (!Module::IsEventListening("REQUEST_SEARCH_PUBLIC_KEY_BY_FINGERPRINT") ||
      fprs.empty()) {
    return;
  }

  auto fpr_set = QSet<QString>(fprs.begin(), fprs.end());

  QString fpr_list;
  for (const auto& fpr : fpr_set) {
    fpr_list += fpr + "\n";
  }

  LOG_D() << "try to sync missing key info from server: " << fpr_set;

  // Interaction with user
  auto user_response =
      QMessageBox::question(this, tr("Missing Keys"),
                            tr("Some signatures cannot be verified because "
                               "the corresponding keys are missing.\n\n"
                               "The following fingerprints are "
                               "missing:\n%1\n\n"
                               "Would you like to fetch these keys from "
                               "the key server?")
                                .arg(fpr_list),
                            QMessageBox::Yes | QMessageBox::No);

  if (user_response == QMessageBox::Yes) {
    // Every missing key is looked up, not only the first one listed.
    for (const auto& fpr : fpr_set) {
      Module::TriggerEvent("REQUEST_SEARCH_PUBLIC_KEY_BY_FINGERPRINT",
                           {
                               {"fingerprint", GFBuffer(fpr)},
                           });
    }

  } else {
    QMessageBox::information(
        this, tr("Verification Incomplete"),
        tr("Verification was incomplete due to "
           "missing keys. You can manually import the keys "
           "later."));
  }
}

void MainWindow::slot_result_analyse_show_helper(
    const QList<GpgOperaResult>& opera_results,
    const InfoBoardBatchContext& context) {
  info_board_->SlotReset();

  if (opera_results.empty() && context.expected.isEmpty()) {
    info_board_->SetInfoBoard(tr("No operation result available."),
                              kINFO_ERROR_WARN);
    return;
  }

  info_board_->SetInfoBoardReport(
      BuildReportFromResults(opera_results, context));

  // A report on the document is withdrawn once the document is edited; one
  // about files does not depend on it.
  if (context.document_target && edit_->CurTextPage() != nullptr) {
    info_board_->ResetWhenTextChanges(
        edit_->CurTextPage()->GetTextPage()->document());
  }
}

void MainWindow::slot_refresh_info_board(int status, const QString& text) {
  info_board_->SlotReset();
  info_board_->SlotRefresh(text, InfoBoardStatusOf(status));
}

void MainWindow::slot_refresh_info_board_from_module(
    const Module::Event::Params& params) {
  if (!params.contains("result") || !params.contains("result_status")) return;

  const int status = params.value("result_status").ConvertToQString().toInt();
  const QString text = params.value("result").ConvertToQString();

  const InfoBoardStatus status_enum = InfoBoardStatusOf(status);

  InfoBoardCardsPayload payload;
  if (params.contains("result_cards")) {
    payload = decode_info_board_cards(
        params.value("result_cards").ConvertToQByteArray());
  }

  // The structured payload, cards or not, goes through the same model as
  // everything else: a failure without cards still gets its Outcome card,
  // with the module's own report as its reason. The board never parses the
  // report text.
  if (payload.valid) {
    info_board_->SlotReset();
    info_board_->SetInfoBoardCards(
        text, status_enum, payload.cards, payload.operation,
        payload.description, payload.details_title, payload.details_items);
    return;
  }

  slot_refresh_info_board(status, text);
}

auto MainWindow::custom_op_page(const QString& event_id,
                                const QString& unsupported)
    -> QPointer<QWidget> {
  // A QPointer, not a raw address: the module answers an unbounded time later,
  // by which point this tab may have been switched away from or closed
  // outright. Results are addressed to THIS page rather than to whichever one
  // is current when they land. See TextEdit::SetGFBuffer2Page.
  QPointer<QWidget> page = edit_->CurPage();
  if (edit_->TabCount() == 0 || page == nullptr) return nullptr;

  if (!Module::IsEventListening(event_id)) {
    QMessageBox::warning(this, tr("Unsupported Operation"), unsupported);
    return nullptr;
  }
  return page;
}

void MainWindow::run_custom_op(
    const QString& event_id, const QString& waiting_title,
    Module::Event::Params params,
    const std::function<void(Module::Event::Params&)>& on_result,
    const std::function<void()>& on_error) {
  // Wrapped like every other long-running crypto operation. The dialog is a
  // courtesy, not the correctness mechanism: that is the page-addressed write
  // the callers make, which holds whether or not a modal is up.
  GpgOperaHelper::WaitForOpera(
      this, waiting_title,
      [this, event_id, params, on_result,
       on_error](const OperaWaitingHd& hd) mutable {
        params.insert("channel",
                      GFBuffer{QString::number(
                          m_key_list_->GetCurrentGpgContextChannel())});
        Module::TriggerEvent(
            event_id, params,
            [=](Module::EventIdentifier i, Module::Event::ListenerIdentifier ei,
                Module::Event::Params p) {
              LOG_D() << event_id << " callback: " << i << ei;
              hd();

              if (handle_module_error(p)) {
                if (on_error) on_error();
                return -1;
              }

              on_result(p);
              slot_refresh_info_board_from_module(p);
              return 0;
            });
      });
}

void MainWindow::SlotCustomDecrypt(const QString& type) {
  const auto event_id = custom_op_event_id(type, OperationMenu::kDecrypt);
  const auto page = custom_op_page(
      event_id,
      tr("The decrypt operation for the tab type '%1' is not supported.")
          .arg(type));
  if (page == nullptr) return;

  quint64 token = 0;
  auto sec_buf_base64 = CurrentTabOperationPayload(edit_, &token);
  if (!sec_buf_base64) return;

  // Applied whenever the module answers with data, even empty data: an empty
  // message decrypts to nothing, and that is what the page must then hold.
  run_custom_op(event_id, tr("Decrypting"), {{"data", *sec_buf_base64}},
                [this, page, token](Module::Event::Params& p) {
                  if (p.contains("data")) {
                    edit_->SetGFBuffer2Page(page, p["data"], token);
                  }
                });
}

void MainWindow::SlotCustomVerify(const QString& type) {
  const auto event_id = custom_op_event_id(type, OperationMenu::kVerify);
  const auto page = custom_op_page(
      event_id,
      tr("The verify operation for the tab type '%1' is not supported.")
          .arg(type));
  if (page == nullptr) return;

  // The document as it stands, not a canonicalized copy of it: see
  // CurrentTabVerifyPayload.
  quint64 token = 0;
  auto sec_buf_base64 = CurrentTabVerifyPayload(edit_, &token);
  if (!sec_buf_base64) return;

  // The same answer the board is given, to the message surface that shows the
  // badge and the attachment list. One verification, one result, every
  // surface quoting it: the tab used to run a second verification of its own
  // and the two regularly disagreed about the same message.
  run_custom_op(
      event_id, tr("Verifying"), {{"data", *sec_buf_base64}},
      [this, page, token](Module::Event::Params& p) {
        edit_->ApplyVerificationToPage(
            page,
            p.contains("verification")
                ? p.value("verification").ConvertToQByteArray()
                : QByteArray{},
            token);
      },
      // The page asked for this and is waiting on it. Told that it ended, even
      // though it ended with nothing: a request whose answer never arrives at
      // all would leave the message surface unable to ask again.
      [this, page, token]() {
        edit_->ApplyVerificationToPage(page, {}, token);
      });
}

auto MainWindow::preferred_signer_helper(QWidget* page, int channel)
    -> GpgAbstractKeyPtrList {
  auto* editor = qobject_cast<PlainTextEditorPage*>(page);
  if (editor == nullptr) return {};
  // A key's fingerprint, or a subkey's followed by `!`, which finds its key
  // with that subkey chosen, as the picker gives it.
  const auto fpr = editor->PrimaryViewPreferredSigner();
  if (fpr.isEmpty()) return {};
  const auto key = AbstractKeyRepository::GetInstance(channel).GetKey(fpr);
  if (key == nullptr || key->KeyType() != GpgAbstractKeyType::kGPG_KEY ||
      !key->IsPrivateKey() || !key->IsHasSignCap()) {
    return {};
  }
  return {key};
}

void MainWindow::SlotCustomEncrypt(const QString& type) {
  const auto event_id = custom_op_event_id(type, OperationMenu::kEncrypt);
  const auto page = custom_op_page(
      event_id,
      tr("The encryption operation for the tab type '%1' is not supported.")
          .arg(type));
  if (page == nullptr) return;

  const int channel = m_key_list_->GetCurrentGpgContextChannel();

  // The same checks as the built-in Encrypt: a key that cannot encrypt is
  // named and refused, not quietly left out of the recipients.
  const auto keys = check_encrypt_keys_helper(m_key_list_->GetCheckedKeys());
  if (keys.isEmpty()) return;

  if (!confirm_recipients_helper(keys)) return;
  if (!confirm_recipient_mix_helper(keys)) return;

  auto key_ids = ConvertKey2GpgKeyIdList(channel, keys);

  auto sec_buf_base64 = CurrentTabOperationPayload(edit_);
  if (!sec_buf_base64) return;

  // The prompts above took time; the keys must still be from this database.
  if (!same_key_database_helper(channel)) return;

  run_custom_op(event_id, tr("Encrypting"),
                {{"body_data", *sec_buf_base64},
                 {"encrypt_keys", GFBuffer{key_ids.join(';')}}},
                apply_custom_op_data(page));
}

void MainWindow::SlotCustomSign(const QString& type) {
  const auto event_id = custom_op_event_id(type, OperationMenu::kSign);
  const auto page =
      custom_op_page(event_id, tr("The sign operation for the tab type "
                                  "'%1' is not supported.")
                                   .arg(type));
  if (page == nullptr) return;

  const int channel = m_key_list_->GetCurrentGpgContextChannel();
  auto keys = m_key_list_->GetCheckedKeys();
  bool from_picker = false;

  // The view knows which key this document is signed with -- the signing key
  // of the account a mail goes out from -- so it is offered, ticked, in the
  // picker, rather than whatever the Key ToolBox has ticked for encrypting.
  if (const auto preferred = preferred_signer_helper(page, channel);
      !preferred.isEmpty()) {
    auto picker = QSharedPointer<SigningKeysPicker>(
        new SigningKeysPicker(channel, this),
        [](SigningKeysPicker* picker) { picker->deleteLater(); });
    picker->SetCheckedKeys(preferred);
    picker->exec();
    if (picker->result() == QDialog::Rejected) return;
    keys = PreferPickedSubkeys(picker->GetKeys());
    from_picker = true;
    if (!same_key_database_helper(channel)) return;
  }

  // A key ticked in the Key ToolBox may be one that cannot sign, or a key
  // group, whose first member was used. Left out and named, as in Sign.
  if (!from_picker && !keys.isEmpty()) {
    bool canceled = false;
    keys = usable_sign_keys_helper(keys, canceled);
    // Nothing left: the box above has said why.
    if (canceled || keys.isEmpty()) return;
  }

  if (keys.isEmpty()) {
    QMessageBox::warning(this, tr("No Key Selected"),
                         tr("Please select a key for signing this document."));
    return;
  }

  if (keys.size() > 1) {
    QMessageBox::warning(this, tr("Multiple Keys Selected"),
                         tr("Please select only one key to sign this document."));
    return;
  }

  // A picked subkey is pinned, as in Encrypt and Sign.
  const auto sign_key = from_picker
                            ? PickedKeySpec(keys.front())
                            : ConvertKey2GpgKeyIdList(channel, keys).value(0);
  if (sign_key.isEmpty()) return;

  auto sec_buf_base64 = CurrentTabOperationPayload(edit_);
  if (!sec_buf_base64) return;

  run_custom_op(
      event_id, tr("Signing"),
      {{"body_data", *sec_buf_base64}, {"sign_key", GFBuffer{sign_key}}},
      apply_custom_op_data(page));
}

void MainWindow::SlotCustomEncryptSign(const QString& type) {
  const auto event_id =
      custom_op_event_id(type, OperationMenu::kEncryptAndSign);
  const auto page = custom_op_page(
      event_id, tr("The encrypt and sign operation for the tab type "
                   "'%1' is not supported.")
                    .arg(type));
  if (page == nullptr) return;

  const int channel = m_key_list_->GetCurrentGpgContextChannel();

  // The same checks as the built-in Encrypt and Sign.
  const auto keys = check_encrypt_keys_helper(m_key_list_->GetCheckedKeys());
  if (keys.isEmpty()) return;

  if (!confirm_recipients_helper(keys)) return;
  if (!confirm_recipient_mix_helper(keys)) return;

  auto picker = QSharedPointer<SigningKeysPicker>(
      new SigningKeysPicker(channel, this),
      [](SigningKeysPicker* picker) { picker->deleteLater(); });
  picker->SetCheckedKeys(preferred_signer_helper(page, channel));

  picker->exec();

  // return when canceled
  if (picker->result() == QDialog::Rejected) return;

  // A key ticked with one of its subkeys means that subkey.
  auto signer_keys = PreferPickedSubkeys(picker->GetKeys());
  assert(std::all_of(signer_keys.begin(), signer_keys.end(),
                     [](const auto& key) { return key->IsGood(); }));

  if (signer_keys.isEmpty()) {
    QMessageBox::warning(this, tr("No Key Selected"),
                         tr("Please select a key for signing this document."));
    return;
  }

  if (signer_keys.size() > 1) {
    QMessageBox::warning(this, tr("Multiple Keys Selected"),
                         tr("Please select only one key to sign this document."));
    return;
  }

  auto key_ids = ConvertKey2GpgKeyIdList(channel, keys);

  auto sec_buf_base64 = CurrentTabOperationPayload(edit_);
  if (!sec_buf_base64) return;

  if (!same_key_database_helper(channel)) return;

  run_custom_op(event_id, tr("Encrypting and Signing"),
                {{"body_data", *sec_buf_base64},
                 {"sign_key", GFBuffer{PickedKeySpec(signer_keys.front())}},
                 {"encrypt_keys", GFBuffer{key_ids.join(';')}}},
                apply_custom_op_data(page));
}

void MainWindow::SlotCustomDecryptVerify(const QString& type) {
  const auto event_id =
      custom_op_event_id(type, OperationMenu::kDecryptAndVerify);
  const auto page = custom_op_page(
      event_id, tr("The decrypt and verify operation for the tab type "
                   "'%1' is not supported.")
                    .arg(type));
  if (page == nullptr) return;

  quint64 token = 0;
  auto sec_buf_base64 = CurrentTabOperationPayload(edit_, &token);
  if (!sec_buf_base64) return;

  // The verification of the decrypted bytes goes to the message surface too,
  // so its badge says what the board says.
  run_custom_op(
      event_id, tr("Decrypting and Verifying"), {{"data", *sec_buf_base64}},
      [this, page, token](Module::Event::Params& p) {
        if (!p["data"].Empty()) {
          edit_->SetGFBuffer2Page(page, p.value("data"), token);
        }
        if (p.contains("verification")) {
          edit_->ApplyVerificationToPage(
              page, p.value("verification").ConvertToQByteArray(), token);
        }
      });
}

auto MainWindow::apply_custom_op_data(const QPointer<QWidget>& page)
    -> std::function<void(Module::Event::Params&)> {
  return [this, page](Module::Event::Params& p) {
    if (!p["data"].Empty()) edit_->SetGFBuffer2Page(page, p.value("data"));
  };
}

auto MainWindow::handle_module_error(QMap<QString, GFBuffer> p) -> bool {
  const auto answer = CheckModuleOperationAnswer(
      p.value("ret").ConvertToQString(), p.value("err").ConvertToQString());
  if (!answer.failed) return false;

  LOG_E() << "An error occurred trying to run the module operation, "
          << "error message: " << p.value("err").ConvertToQString();
  // Empty when the module has already told the user, in its own words.
  if (!answer.text.isEmpty()) slot_refresh_info_board(-1, answer.text);
  return true;
}

void MainWindow::slot_gpg_opera_buffer_show_helper(
    const QList<GpgOperaResult>& results, const QPointer<QWidget>& page,
    InfoBoardBatchContext* context) {
  const auto record = [context](const GpgOperaResult& result, OutputFate fate,
                                const QString& error = {}) {
    if (context == nullptr) return;
    context->fates.insert(result.input_index, fate);
    if (!error.isEmpty()) {
      context->output_errors[result.input_index].append(
          {OutputAction::kAPPLY_TO_DOCUMENT,
           {},
           std::nullopt,
           error,
           OutputErrorOrigin::kAPPLICATION});
    }
  };

  bool applied = false;
  for (const auto& result : results) {
    // Never replace the editor content with the output of a failed operation.
    // A failed decrypt can still carry a non-empty buffer (e.g. gpg extracts
    // the cleartext payload of a clear-signed message), and writing it back
    // would silently overwrite the user's input with leaked plaintext.
    if (result.o_buffer.Empty()) {
      // A verification has nothing to put back by design.
      record(result, result.op_info.op == GpgOperation::kVERIFY
                         ? OutputFate::kNOT_APPLICABLE
                         : OutputFate::kNOT_PRODUCED);
      continue;
    }
    // Only what was produced successfully: a decryption whose signature
    // failed is used, with the failure reported; one that failed is not.
    if (!result.op_info.OutputReleasable()) {
      record(result, OutputFate::kWITHHELD);
      continue;
    }
    // Only the first usable output goes in; nothing is claimed of the rest.
    if (applied) continue;
    applied = true;

    // Into the tab the input came from. The current one may be another by now
    // (the window stays usable while gpg waits on pinentry), and writing there
    // replaced a document nobody had asked to change.
    if (!edit_->SetGFBuffer2Page(page, result.o_buffer)) {
      record(result, OutputFate::kAPPLY_FAILED,
             tr("The tab the text came from was closed, or no longer holds a "
                "text document."));
      continue;
    }
    record(result, OutputFate::kAPPLIED);
  }
}

auto MainWindow::exec_operas_helper(
    const QString& task,
    const QSharedPointer<GpgOperaContextBasement>& contexts) -> bool {
  // Taken before the wait: this is the tab the input came from.
  const QPointer<QWidget> page = edit_->CurPage();
  const auto channel = m_key_list_->GetCurrentGpgContextChannel();
  GpgOperaHelper::WaitForMultipleOperas(
      this, task, contexts->operas, channel,
      GpgOperaHelper::PlanOf(*contexts,
                             OpenPGPContext::GetInstance(channel).Engine()));

  // Releases the reference cycle the operas hold on this basement.
  contexts->operas.clear();

  // A snapshot: an operation that was still in flight when the wait ended can
  // append one more result, and that must not happen while the list below is
  // being iterated. Several run at once and report as they end: back into
  // input order.
  auto opera_results = contexts->opera_results;
  std::stable_sort(opera_results.begin(), opera_results.end(),
                   [](const GpgOperaResult& a, const GpgOperaResult& b) {
                     return a.input_index < b.input_index;
                   });

  bool all_success = !opera_results.empty();

  for (const auto& result : opera_results) {
    if (result.op_info.status <= 0) {
      all_success = false;
      break;
    }
  }

  InfoBoardBatchContext context;
  // A buffer operation works on the current document; a file one here (file
  // Verify) produces nothing to put anywhere.
  context.document_target = std::any_of(
      opera_results.cbegin(), opera_results.cend(),
      [](const GpgOperaResult& r) { return r.source_path.isEmpty(); });
  slot_gpg_opera_buffer_show_helper(opera_results, page, &context);

  slot_result_analyse_show_helper(opera_results, context);
  return all_success;
}

}  // namespace GpgFrontend::UI
