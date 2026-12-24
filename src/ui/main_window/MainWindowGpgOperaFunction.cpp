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
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/IOUtils.h"
#include "core/utils/MemoryUtils.h"
#include "shell/present/InfoBoardCardConverter.h"
#include "shell/rules/EncryptBlockReason.h"
#include "shell/rules/FileNameRules.h"
#include "shell/rules/FileOperationRules.h"
#include "shell/rules/RecipientConfirm.h"
#include "shell/rules/RecipientRules.h"
#include "ui/dialog/KeysPicker.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/function/PassphrasePrompt.h"
#include "ui/function/UIStyle.h"
#include "ui/main_window/FileOperaOutcome.h"
#include "ui/struct/GpgOperaResultContext.h"
#include "ui/widgets/InfoBoardWidget.h"
#include "ui/widgets/KeyList.h"
#include "ui/widgets/TextEdit.h"

namespace GpgFrontend::UI {

namespace {

// Drop the staging directories once their outputs have been committed or
// cleaned up.
void RemoveSafeOutputWorkDirs(const QList<SafeOutputPath>& outputs) {
  for (const auto& output : outputs) {
    RemoveSafeOutputWorkDir(output.temp_path);
  }
}

// Discard every staged output, files and staged directories (an archive
// extraction) alike, so a failed operation leaves no plaintext behind.
auto CleanupSafeOutputFiles(const QList<SafeOutputPath>& outputs)
    -> QList<bool> {
  QList<bool> removed;
  for (const auto& output : outputs) {
    const bool ok = DiscardSafeOutput(output.temp_path);
    if (!ok) LOG_E() << "cannot discard staged output:" << output.temp_path;
    removed.append(ok);
  }
  return removed;
}
auto PrepareSafeOutputPath(const QString& final_path,
                           QStringList* final_output_paths,
                           QList<SafeOutputPath>* safe_outputs) -> QString {
  if (final_output_paths == nullptr || safe_outputs == nullptr) return {};

  const auto temp_path = MakeSafeOutputTempPath(final_path);

  final_output_paths->append(final_path);
  safe_outputs->push_back({
      final_path,
      temp_path,
  });

  return temp_path;
}

/// A codec's cards, from its result_cards JSON; none when it sent none.
auto CodecCards(const CodecStageResult& r) -> InfoBoardCardsPayload {
  if (r.cards.isEmpty()) return {};
  return decode_info_board_cards(r.cards.toUtf8());
}

}  // namespace

auto MainWindow::commit_safe_output_files(const QList<SafeOutputPath>& outputs,
                                          QStringList& committed,
                                          qsizetype* failed_index,
                                          SafeOutputCommitStep* failed_step)
    -> bool {
  for (qsizetype i = 0; i < outputs.size(); ++i) {
    const auto& output = outputs.at(i);
    if (!CommitSafeOutputFile(output.temp_path, output.final_path,
                              failed_step)) {
      if (failed_index != nullptr) *failed_index = i;
      QMessageBox::critical(
          this, tr("Error"),
          tr("Failed to finalize output file:\n\n%1").arg(output.final_path));
      return false;
    }
    committed.append(output.final_path);
  }

  return true;
}
void MainWindow::exec_file_operas_helper(
    const QString& task,
    const QSharedPointer<GpgOperaContextBasement>& contexts,
    const QList<SafeOutputPath>& safe_outputs) {
  // Every operation must report before its staging directory is touched: one
  // without a result may still be writing into it.
  const auto operation_count = contexts->operas.size();

  const auto channel = m_key_list_->GetCurrentGpgContextChannel();
  GpgOperaHelper::WaitForMultipleOperas(
      this, task, contexts->operas, channel,
      GpgOperaHelper::PlanOf(*contexts,
                             OpenPGPContext::GetInstance(channel).Engine()));

  // Releases the reference cycle the operas hold on this basement.
  contexts->operas.clear();

  // A snapshot: an operation that was still in flight when the wait ended can
  // append one more result, and that must not happen while the list below is
  // being iterated. The report is built from this snapshot only and posted
  // once, after cleanup or commit has settled: a result arriving later is not
  // in it, and its object stays "not reported" with nothing claimed about its
  // output.
  auto opera_results = contexts->opera_results;

  // Each input is the output staged for it; that is the batch's identity.
  QHash<QString, QString> input_of_stage;
  for (const auto& category : contexts->categories) {
    for (qsizetype i = 0; i < category.o_paths.size(); ++i) {
      input_of_stage.insert(category.o_paths.at(i), category.paths.value(i));
    }
  }
  QStringList staged_paths;
  QStringList final_paths;
  QStringList input_paths;
  for (const auto& output : safe_outputs) {
    staged_paths.append(output.temp_path);
    final_paths.append(output.final_path);
    input_paths.append(input_of_stage.value(output.temp_path));
  }
  auto batch =
      AssignFileBatchIdentity(opera_results, staged_paths, input_paths);
  // Several run at once and report as they end: back into input order.
  std::stable_sort(opera_results.begin(), opera_results.end(),
                   [](const GpgOperaResult& a, const GpgOperaResult& b) {
                     return a.input_index < b.input_index;
                   });

  // Each output on its own, as on the phone: one failed file no longer
  // throws away the others, and an empty output is not saved as a result.
  const auto kept =
      KeptFileOutputs(opera_results, operation_count, staged_paths);

  if (!kept.contains(true)) {
    LOG_E() << "No file operation produced an output to keep. Cleaning up "
               "temporary files.";
    const auto removed = CleanupSafeOutputFiles(safe_outputs);
    RemoveSafeOutputWorkDirs(safe_outputs);
    RecordDiscardedOutputs(batch, opera_results, staged_paths, removed);
    slot_result_analyse_show_helper(opera_results, batch);
    return;
  }

  QList<SafeOutputPath> kept_outputs;
  QList<qsizetype> kept_index;
  QList<bool> removed(safe_outputs.size(), true);
  for (qsizetype i = 0; i < safe_outputs.size(); ++i) {
    if (kept.at(i)) {
      kept_outputs.append(safe_outputs.at(i));
      kept_index.append(i);
      continue;
    }
    // What is not kept goes now, before anything is committed.
    removed[i] = CleanupSafeOutputFiles({safe_outputs.at(i)}).value(0, false);
  }

  QStringList committed;
  qsizetype failed_at = -1;
  auto failed_step = SafeOutputCommitStep::kMOVE_INTO_PLACE;
  const bool all_committed = commit_safe_output_files(kept_outputs, committed,
                                                      &failed_at, &failed_step);
  const qsizetype failed_index =
      all_committed ? -1 : kept_index.value(failed_at, -1);
  if (!all_committed) {
    LOG_E() << "Failed to commit output files. Temporary files have been "
               "cleaned up, already committed outputs:"
            << committed.size();
    // From the failed one on, the kept outputs are not written either.
    for (qsizetype k = failed_at; k >= 0 && k < kept_outputs.size(); ++k) {
      removed[kept_index.at(k)] =
          CleanupSafeOutputFiles({kept_outputs.at(k)}).value(0, false);
    }
  }
  RemoveSafeOutputWorkDirs(safe_outputs);

  // The engine results stay as they were; the report adds what became of
  // each output.
  RecordBatchOutputs(batch, opera_results, kept, final_paths, failed_index,
                     failed_step, staged_paths, removed);
  slot_result_analyse_show_helper(opera_results, batch);
}

auto MainWindow::encrypt_operation_key_validate(
    const QSharedPointer<GpgOperaContextBasement>& contexts) -> bool {
  auto keys = m_key_list_->GetCheckedKeys();

  // symmetric encryption
  if (keys.isEmpty()) {
    contexts->keys = {};
    return true;
  }

  auto checked = check_encrypt_keys_helper(keys);
  if (checked.empty()) {
    contexts->keys = {};
    return false;
  }

  bool canceled = false;
  contexts->keys = resolve_encrypt_recipients_helper(checked, canceled);
  if (canceled) return false;

  return !contexts->keys.empty();
}

auto MainWindow::sign_operation_key_validate(
    const QSharedPointer<GpgOperaContextBasement>& contexts) -> bool {
  auto picker = QSharedPointer<SigningKeysPicker>(
      new SigningKeysPicker(m_key_list_->GetCurrentGpgContextChannel(), this),
      [](SigningKeysPicker* p) { p->deleteLater(); });

  picker->exec();

  if (picker->result() == QDialog::Rejected) return false;

  // A key ticked with one of its subkeys means that subkey.
  contexts->singer_keys = PreferPickedSubkeys(picker->GetKeys());
  return !contexts->singer_keys.isEmpty();
}

auto MainWindow::check_read_file_paths_helper(const QStringList& paths)
    -> bool {
  QStringList invalid_files;
  for (const auto& path : paths) {
    auto result = TargetFilePreCheck(path, true);
    if (!std::get<0>(result)) {
      invalid_files.append(path);
    }
  }

  if (!invalid_files.empty()) {
    QString error_file_names;
    for (const auto& file_path : invalid_files) {
      error_file_names += QFileInfo(file_path).fileName() + "\n";
    }

    QMessageBox::critical(this, tr("Error"),
                          tr("Cannot read from the following files:\n\n%1")
                              .arg(error_file_names.trimmed()));
    return false;
  }

  return true;
}

auto MainWindow::check_write_file_paths_helper(const QStringList& o_paths,
                                               bool ask_to_replace) -> bool {
  // Two inputs of one batch can map to one output ("a.gpg" and "a.asc"), and
  // the second used to replace the first while both were reported saved.
  // A set: a folder batch has thousands of outputs.
  QSet<QString> seen;
  QStringList duplicates;
  for (const auto& o_path : o_paths) {
    const auto key = FileIdentityKey(o_path);
    if (seen.contains(key)) {
      if (!duplicates.contains(o_path)) duplicates.append(o_path);
    } else {
      seen.insert(key);
    }
  }
  if (!duplicates.isEmpty()) {
    QStringList names;
    for (const auto& path : duplicates)
      names.append(QFileInfo(path).fileName());
    QMessageBox::critical(
        this, tr("Error"),
        tr("More than one of the selected files would be written to the same "
           "place, so one result would replace another:\n\n%1\n\n"
           "Process them separately.")
            .arg(names.join("\n")));
    return false;
  }

  for (const auto& o_path : ask_to_replace ? o_paths : QStringList{}) {
    if (QFileInfo(o_path).isDir()) {
      auto out_folder_name =
          tr("The folder \"%1\" already exists.\n\n"
             "If the operation succeeds, it is replaced by the new folder, "
             "and the existing one is kept beside it as \"%2\".\n"
             "Do you want to continue?")
              .arg(QFileInfo(o_path).fileName(),
                   QFileInfo(KeptFolderPath(o_path)).fileName());
      auto ret = QMessageBox::warning(this, tr("Warning"), out_folder_name,
                                      QMessageBox::Ok | QMessageBox::Cancel);

      if (ret == QMessageBox::Cancel) return false;
    } else if (QFile::exists(o_path)) {
      auto out_file_name =
          tr("The target file \"%1\" already exists.\n\n"
             "It will only be replaced after the operation succeeds.\n"
             "Do you want to continue?")
              .arg(QFileInfo(o_path).fileName());
      auto ret = QMessageBox::warning(this, tr("Warning"), out_file_name,
                                      QMessageBox::Ok | QMessageBox::Cancel);

      if (ret == QMessageBox::Cancel) return false;
    }
  }

  QStringList invalid_output_files;
  for (const auto& path : o_paths) {
    auto result = TargetFilePreCheck(path, false);
    if (!std::get<0>(result)) {
      invalid_output_files.append(path);
    }
  }

  if (!invalid_output_files.empty()) {
    QString error_file_names;
    for (const auto& file_path : invalid_output_files) {
      error_file_names += QFileInfo(file_path).fileName() + "\n";
    }

    QMessageBox::critical(this, tr("Error"),
                          tr("Cannot write to the following files:\n\n%1")
                              .arg(error_file_names.trimmed()));
    return false;
  }

  return true;
}

auto MainWindow::check_keys_helper(
    const GpgAbstractKeyPtrList& keys,
    const std::function<bool(const GpgAbstractKeyPtr&)>& capability_check,
    const QString& capability_err_string) -> GpgAbstractKeyPtrList {
  if (keys.isEmpty()) {
    QMessageBox::critical(
        this, tr("No Key Checked"),
        tr("Please check the key in the key toolbox on the right."));
    return {};
  }

  assert(std::all_of(keys.begin(), keys.end(),
                     [](const auto& key) { return key->IsGood(); }));

  // check key abilities
  for (const auto& key : keys) {
    if (!capability_check(key)) {
      // Rich text: the address comes from the key, whoever made it, and is
      // shown as the text it is.
      QMessageBox::critical(this, tr("Invalid KeyPair"),
                            capability_err_string + "<br/><br/>" +
                                tr("For example the Following Key:") +
                                " <br/>" + key->Email().toHtmlEscaped());
      return {};
    }
  }

  return keys;
}

auto MainWindow::check_encrypt_keys_helper(const GpgAbstractKeyPtrList& keys)
    -> GpgAbstractKeyPtrList {
  const auto can_encrypt = [](const GpgAbstractKeyPtr& key) {
    return key->IsHasEncrCap();
  };
  const auto generic = tr("The selected keypair cannot be used for encryption.");

  // Name the recipient and, for an expired key, the date: "cannot be used"
  // alone leaves the user guessing which key and why.
  for (const auto& key : keys) {
    if (key == nullptr) continue;

    // A group always says it can encrypt; whether its members can is in its
    // block reason. A missing member was otherwise left out of a module's
    // recipients without a word.
    const auto reason = Shell::DescribeEncryptBlock(
        key, m_key_list_->GetCurrentGpgContextChannel());
    const auto group = key->KeyType() == GpgAbstractKeyType::kGPG_KEYGROUP;
    if (group ? reason.isEmpty() : can_encrypt(key)) continue;

    QMessageBox box(QMessageBox::Critical, tr("Cannot Encrypt"),
                    reason.isEmpty() ? generic : reason, QMessageBox::Ok, this);
    // It names the key: a name is never read as markup.
    box.setTextFormat(Qt::PlainText);
    box.exec();
    return {};
  }

  return check_keys_helper(keys, can_encrypt, generic);
}

namespace {

/// Ask @p question in a message box; true when the person goes ahead.
/// @p list, when given, is shown under the question (the recipients).
auto AskEncryptQuestion(QWidget* parent, const Shell::EncryptQuestion& question,
                        const QString& list = {}) -> bool {
  QMessageBox box(parent);
  box.setIcon(QMessageBox::Warning);
  box.setWindowTitle(question.title);
  if (list.isEmpty()) {
    box.setText(question.text);
    box.setInformativeText(question.detail);
  } else {
    box.setTextFormat(Qt::RichText);
    box.setText(QString("<b>%1</b><br/>%2")
                    .arg(question.text.toHtmlEscaped(),
                         question.detail.toHtmlEscaped()));
    box.setInformativeText(list);
  }

  auto* go = box.addButton(question.accept, QMessageBox::AcceptRole);
  auto* cancel = box.addButton(QMessageBox::Cancel);
  box.setDefaultButton(cancel);
  box.setEscapeButton(cancel);

  box.exec();
  return box.clickedButton() == go;
}

}  // namespace

auto MainWindow::confirm_recipients_helper(const GpgAbstractKeyPtrList& keys)
    -> bool {
  // The phone asks the same (Shell::EncryptQuestions).
  const auto setting_on =
      SettingItems::kConfirmMultipleRecipients.Read(GetSettings());
  const auto channel = m_key_list_->GetCurrentGpgContextChannel();
  for (const auto& question :
       Shell::EncryptQuestions(channel, keys.size(), {}, setting_on)) {
    const auto list = Shell::BuildRecipientConfirmHtml(
        channel, keys, MutedTextColor(palette()));
    if (!AskEncryptQuestion(this, question, list)) return false;
  }
  return true;
}

auto MainWindow::confirm_recipient_mix_helper(const GpgAbstractKeyPtrList& keys)
    -> bool {
  for (const auto& question : Shell::EncryptQuestions(
           m_key_list_->GetCurrentGpgContextChannel(), 0, keys, false)) {
    if (!AskEncryptQuestion(this, question)) return false;
  }
  return true;
}

auto MainWindow::same_key_database_helper(int channel) -> bool {
  if (m_key_list_->GetCurrentGpgContextChannel() == channel) return true;

  QMessageBox::warning(
      this, tr("Key Databases Changed"),
      tr("The key databases changed while this operation was being prepared, "
         "so it was not started. Please check the selected keys and try "
         "again."));
  return false;
}

auto MainWindow::resolve_encrypt_recipients_helper(
    const GpgAbstractKeyPtrList& keys, bool& canceled)
    -> GpgAbstractKeyPtrList {
  canceled = false;
  if (keys.isEmpty()) return keys;

  if (!confirm_recipients_helper(keys)) {
    canceled = true;
    return {};
  }

  // Judged on the final list, after any subkey the user pinned below.
  const auto confirmed_mix = [&](const GpgAbstractKeyPtrList& resolved) {
    if (confirm_recipient_mix_helper(resolved)) return resolved;
    canceled = true;
    return GpgAbstractKeyPtrList{};
  };

  const int channel = m_key_list_->GetCurrentGpgContextChannel();

  // Per-recipient encryption subkey selection is an rPGP-engine feature; the
  // GnuPG engine picks a valid, non-revoked encryption subkey internally.
  if (OpenPGPContext::GetInstance(channel).Engine() != OpenPGPEngine::kRPGP) {
    return confirmed_mix(keys);
  }

  // Only the recipients with more than one usable encryption subkey are
  // asked about; for the others the auto-selection is unambiguous.
  GpgAbstractKeyPtrList ambiguous;
  for (const auto& key : keys) {
    if (HasAmbiguousEncryptionSubkey({key})) ambiguous.push_back(key);
  }
  if (ambiguous.isEmpty()) return confirmed_mix(keys);

  auto picker = QSharedPointer<EncryptionKeysPicker>(
      new EncryptionKeysPicker(channel, ambiguous, this),
      [](EncryptionKeysPicker* p) { p->deleteLater(); });
  // Already confirmed: unticking one is the choice to leave it out.
  picker->SetCheckedKeys(ambiguous);
  picker->exec();
  if (picker->result() == QDialog::Rejected) {
    canceled = true;
    return {};
  }

  // The answer goes back into the whole list: the other recipients and the
  // key groups stay.
  const auto merged = MergePickedRecipients(keys, ambiguous, picker->GetKeys());
  if (merged.keys.isEmpty() ||
      (merged.changed && !confirm_recipients_helper(merged.keys))) {
    canceled = true;
    return {};
  }
  return confirmed_mix(merged.keys);
}

auto MainWindow::usable_sign_keys_helper(const GpgAbstractKeyPtrList& keys,
                                         bool& canceled)
    -> GpgAbstractKeyPtrList {
  canceled = false;

  // A checked key that cannot sign is left out, and the person is told which
  // and why rather than finding fewer signatures afterwards.
  GpgAbstractKeyPtrList sign_keys;
  QStringList left_out;
  for (const auto& k : keys) {
    const auto facts = Shell::CollectSignKeyFacts(
        k.get(), m_key_list_->GetCurrentGpgContextChannel());
    if (facts.usable) {
      sign_keys.push_back(k);
    } else {
      left_out << Shell::DescribeSignBlock(facts);
    }
  }
  if (!left_out.isEmpty() &&
      QMessageBox::warning(
          this, tr("Sign"),
          tr("These checked keys cannot sign and are left out:") + "\n\n" +
              left_out.join("\n"),
          QMessageBox::Ok | QMessageBox::Cancel,
          QMessageBox::Ok) != QMessageBox::Ok) {
    canceled = true;
    return {};
  }
  return sign_keys;
}

auto MainWindow::resolve_sign_keys_helper(int channel,
                                          const GpgAbstractKeyPtrList& keys,
                                          bool& canceled)
    -> GpgAbstractKeyPtrList {
  canceled = false;
  if (!keys.isEmpty() && !HasAmbiguousSigningSubkey(keys)) return keys;

  auto picker = QSharedPointer<SigningKeysPicker>(
      new SigningKeysPicker(channel, keys, this),
      [](SigningKeysPicker* p) { p->deleteLater(); });
  picker->exec();
  if (picker->result() == QDialog::Rejected) {
    canceled = true;
    return {};
  }
  return picker->GetKeys();
}

void MainWindow::SlotEncrypt() {
  // The keys come from this database: the operation runs on it, whatever
  // the key list shows by the time any prompt below has been answered.
  const int channel = m_key_list_->GetCurrentGpgContextChannel();

  auto* text_edit = edit_->CurPageTextEdit();
  if (text_edit == nullptr) return;

  GpgOperaContextHolder contexts;
  contexts->ascii = true;

  if (!encrypt_operation_key_validate(contexts.Base())) return;

  // The document's own bytes, line endings included: what Save would write,
  // not a copy rewritten to LF.
  auto plain_bytes = edit_->CurDocumentBytesForOperation();
  if (plain_bytes.isEmpty()) return;

  GFBuffer secure_plain_text(plain_bytes);

  WipeByteArray(plain_bytes);

  contexts->GetContextBuffer(kFILE_CATEGORY).append(secure_plain_text);

  if (!same_key_database_helper(channel)) return;

  GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY, channel,
                              GpgOperaHelper::BuildOperasEncrypt);

  exec_operas_helper(tr("Encrypting"), contexts.Base());
}

void MainWindow::SlotSign() {
  // The keys come from this database: the operation runs on it, whatever
  // the key list shows by the time any prompt below has been answered.
  const int channel = m_key_list_->GetCurrentGpgContextChannel();

  if (edit_->CurPageTextEdit() == nullptr) return;

  GpgOperaContextHolder contexts;
  contexts->ascii = true;

  bool canceled = false;
  const auto sign_keys =
      usable_sign_keys_helper(m_key_list_->GetCheckedKeys(), canceled);
  if (canceled) return;

  contexts->keys = resolve_sign_keys_helper(channel, sign_keys, canceled);
  if (canceled || contexts->keys.isEmpty()) return;

  // The document's own bytes, as for Encrypt: a signature covers exact
  // octets, so it must be over what Save would write.
  auto plain_bytes = edit_->CurDocumentBytesForOperation();
  contexts->GetContextBuffer(kFILE_CATEGORY).append(GFBuffer(plain_bytes));
  WipeByteArray(plain_bytes);
  if (!same_key_database_helper(channel)) return;

  GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY, channel,
                              GpgOperaHelper::BuildOperasSign);

  exec_operas_helper(tr("Signing"), contexts.Base());
}

void MainWindow::SlotDecrypt() {
  if (edit_->CurPageTextEdit() == nullptr) return;

  const int channel = m_key_list_->GetCurrentGpgContextChannel();

  // A module may recognise the text as its own encoding of an OpenPGP
  // message and hand that message back; one that fails to decode it ends the
  // operation. Unclaimed, the text is decrypted as it is, below.
  const auto decoded =
      exec_decoder_stage_helper(edit_->CurPlainTextForOperation());
  if (decoded.kind == CodecStageResult::Kind::kFailed) {
    show_codec_failure_helper(tr("Decrypt"), decoded);
    return;
  }
  if (decoded.kind == CodecStageResult::Kind::kHandled) {
    GpgOperaContextHolder contexts;
    contexts->ascii = true;
    contexts->GetContextBuffer(kFILE_CATEGORY).append(decoded.output);
    GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY, channel,
                                GpgOperaHelper::BuildOperasDecrypt);
    exec_decoded_decrypt_helper(tr("Decrypting"), contexts.Base(), decoded);
    return;
  }

  GpgOperaContextHolder contexts;
  contexts->ascii = true;
  contexts->GetContextBuffer(kFILE_CATEGORY)
      .append(GFBuffer(edit_->CurPlainTextForOperation()));
  GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY, channel,
                              GpgOperaHelper::BuildOperasDecrypt);
  exec_operas_helper(tr("Decrypting"), contexts.Base());
}

void MainWindow::SlotVerify() {
  if (edit_->CurPageTextEdit() == nullptr) return;

  GpgOperaContextHolder contexts;
  contexts->ascii = true;

  // Judged as the document holds it, line endings included: a copy
  // rewritten to LF could verify where the document does not.
  contexts->GetContextBuffer(kFILE_CATEGORY)
      .append(GFBuffer(edit_->CurDocumentBytesForOperation()));
  GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY,
                              m_key_list_->GetCurrentGpgContextChannel(),
                              GpgOperaHelper::BuildOperasVerify);

  exec_operas_helper(tr("Verifying"), contexts.Base());

  if (!contexts->unknown_fprs.isEmpty()) {
    slot_verifying_unknown_signature_helper(contexts->unknown_fprs);
  }
}

void MainWindow::SlotEncryptSign() {
  // The keys come from this database: the operation runs on it, whatever
  // the key list shows by the time any prompt below has been answered.
  const int channel = m_key_list_->GetCurrentGpgContextChannel();

  auto* text_edit = edit_->CurPageTextEdit();
  if (text_edit == nullptr) return;

  GpgOperaContextHolder contexts;
  contexts->ascii = true;

  auto keys = m_key_list_->GetCheckedKeys();

  auto enc_keys = check_encrypt_keys_helper(keys);
  if (enc_keys.empty()) return;

  bool canceled = false;
  contexts->keys = resolve_encrypt_recipients_helper(enc_keys, canceled);
  if (canceled || contexts->keys.empty()) return;

  if (!sign_operation_key_validate(contexts.Base())) return;

  // The document's own bytes, line endings included: what Save would write,
  // not a copy rewritten to LF.
  auto plain_bytes = edit_->CurDocumentBytesForOperation();
  if (plain_bytes.isEmpty()) return;

  GFBuffer secure_plain_text(plain_bytes);

  WipeByteArray(plain_bytes);

  contexts->GetContextBuffer(kFILE_CATEGORY).append(secure_plain_text);

  if (!same_key_database_helper(channel)) return;

  GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY, channel,
                              GpgOperaHelper::BuildOperasEncryptSign);

  exec_operas_helper(tr("Encrypting and Signing"), contexts.Base());
}

void MainWindow::SlotDecryptVerify() {
  if (edit_->CurPageTextEdit() == nullptr) return;

  const int channel = m_key_list_->GetCurrentGpgContextChannel();

  const auto decoded =
      exec_decoder_stage_helper(edit_->CurPlainTextForOperation());
  if (decoded.kind == CodecStageResult::Kind::kFailed) {
    show_codec_failure_helper(tr("Decrypt Verify"), decoded);
    return;
  }
  if (decoded.kind == CodecStageResult::Kind::kHandled) {
    GpgOperaContextHolder contexts;
    contexts->ascii = true;
    contexts->GetContextBuffer(kFILE_CATEGORY).append(decoded.output);
    GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY, channel,
                                GpgOperaHelper::BuildOperasDecryptVerify);
    exec_decoded_decrypt_helper(tr("Decrypting and Verifying"),
                                contexts.Base(), decoded);
    if (!contexts->unknown_fprs.isEmpty()) {
      slot_verifying_unknown_signature_helper(contexts->unknown_fprs);
    }
    return;
  }

  GpgOperaContextHolder contexts;
  contexts->ascii = true;
  contexts->GetContextBuffer(kFILE_CATEGORY)
      .append(GFBuffer(edit_->CurPlainTextForOperation()));
  GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY, channel,
                              GpgOperaHelper::BuildOperasDecryptVerify);
  exec_operas_helper(tr("Decrypting and Verifying"), contexts.Base());

  if (!contexts->unknown_fprs.isEmpty()) {
    slot_verifying_unknown_signature_helper(contexts->unknown_fprs);
  }
}

void MainWindow::exec_encoded_encrypt_helper(const QString& encoder,
                                             bool sign) {
  auto* text_edit = edit_->CurPageTextEdit();
  if (text_edit == nullptr) return;

  // Replacing the editor's text with an encoding only means anything when
  // that text IS the document.
  if (!edit_->CurPageIsPlainText()) return;

  const int channel = m_key_list_->GetCurrentGpgContextChannel();

  GpgOperaContextHolder contexts;
  contexts->ascii = false;

  if (sign) {
    // Signing needs a named recipient, so -- unlike the encrypt-only path --
    // there is no symmetric fallback here. Same rule as the standard
    // Encrypt & Sign.
    auto keys = m_key_list_->GetCheckedKeys();
    auto enc_keys = check_encrypt_keys_helper(keys);
    if (enc_keys.empty()) return;

    bool canceled = false;
    contexts->keys = resolve_encrypt_recipients_helper(enc_keys, canceled);
    if (canceled || contexts->keys.empty()) return;

    if (!sign_operation_key_validate(contexts.Base())) return;
  } else {
    // Encrypt to the checked recipient key(s), or symmetrically (passphrase)
    // when none are checked -- same rule as the standard Encrypt.
    if (!encrypt_operation_key_validate(contexts.Base())) return;
  }

  auto plain_bytes = edit_->CurDocumentBytesForOperation();
  if (plain_bytes.isEmpty()) return;
  GFBuffer secure_plain_text(plain_bytes);
  WipeByteArray(plain_bytes);

  contexts->GetContextBuffer(kFILE_CATEGORY).append(secure_plain_text);
  if (!same_key_database_helper(channel)) return;
  GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY, channel,
                              sign ? GpgOperaHelper::BuildOperasEncryptSign
                                   : GpgOperaHelper::BuildOperasEncrypt);
  // Taken before the wait: this is the tab the input came from.
  const QPointer<QWidget> page = edit_->CurPage();
  GpgOperaHelper::WaitForMultipleOperas(
      this, sign ? tr("Encrypting and Signing") : tr("Encrypting"),
      contexts->operas, channel);

  // Releases the reference cycle the operas hold on this basement.
  contexts->operas.clear();

  if (contexts->opera_results.empty()) return;
  // A warning (an unknown recipient, say) still encrypted: it is encoded and
  // the warning reported with it. Only output that was not made stops here.
  for (const auto& result : contexts->opera_results) {
    if (!result.op_info.OutputReleasable()) {
      slot_result_analyse_show_helper(contexts->opera_results);
      return;
    }
  }

  const auto& result = contexts->opera_results.first();
  QString op_name = result.op_info.operation;
  if (op_name.isEmpty()) op_name = sign ? tr("Encrypt Sign") : tr("Encrypt");

  // The encoder may run a memory-hard derivation: off the GUI thread, behind
  // the deferred waiting dialog.
  auto encoded = SecureCreateSharedObject<CodecStageResult>();
  QList<OperaWaitingCb> operas;
  operas.append([encoder, input = result.o_buffer,
                 encoded](const OperaWaitingHd& hd) {
    CodecStage::RunEncoder(encoder, input, [encoded, hd](CodecStageResult r) {
      *encoded = std::move(r);
      hd();
    });
  });
  GpgOperaHelper::WaitForMultipleOperas(this, tr("Encoding"), operas);

  if (encoded->kind != CodecStageResult::Kind::kHandled) {
    show_codec_failure_helper(op_name, *encoded);
    return;
  }

  // What replaces the document is text; an encoder that answers otherwise
  // does not get to put bytes in the editor.
  const auto text = QString::fromUtf8(encoded->output.ConvertToQByteArray());
  if (text.toUtf8() != encoded->output.ConvertToQByteArray()) {
    CodecStageResult not_text = *encoded;
    not_text.kind = CodecStageResult::Kind::kFailed;
    not_text.error = tr("The encoder did not return text.");
    show_codec_failure_helper(op_name, not_text);
    return;
  }
  // The encoded text replaces the document: that is this operation's
  // output, and the report says whether it got there.
  InfoBoardBatchContext context;
  context.document_target = true;
  if (!edit_->SetGFBuffer2Page(page, GFBuffer(text))) {
    context.fates.insert(result.input_index, OutputFate::kAPPLY_FAILED);
    context.output_errors[result.input_index].append(
        {OutputAction::kAPPLY_TO_DOCUMENT,
         {},
         std::nullopt,
         tr("The tab the text came from was closed, or no longer holds a "
            "text document."),
         OutputErrorOrigin::kAPPLICATION});
  } else {
    context.fates.insert(result.input_index, OutputFate::kAPPLIED);
  }

  // The encoder's section belongs to the same object as the OpenPGP result.
  auto codec_cards = CodecCards(*encoded).cards;
  for (auto& card : codec_cards) card.kind = InfoBoardCardKind::kCODEC;
  context.extra_cards.insert(result.input_index, codec_cards);

  slot_result_analyse_show_helper({result}, context);
}

auto MainWindow::exec_decoder_stage_helper(const QString& text)
    -> CodecStageResult {
  auto decoded = SecureCreateSharedObject<CodecStageResult>();

  QList<OperaWaitingCb> operas;
  operas.append([input = GFBuffer(text), decoded](const OperaWaitingHd& hd) {
    CodecStage::RunDecoders(input, [decoded, hd](CodecStageResult r) {
      *decoded = std::move(r);
      hd();
    });
  });

  // No cancel channel: a decoder's derivation is not interruptible, and the
  // stage bounds each decoder itself. The deferred-show timer usually means
  // no dialog is presented at all.
  GpgOperaHelper::WaitForMultipleOperas(this, tr("Checking Message"), operas);
  return *decoded;
}

void MainWindow::show_codec_failure_helper(const QString& operation,
                                           const CodecStageResult& failed) {
  // The codec's own section, about the document it worked on; the board adds
  // the Outcome card with the reason. Red because the stage failed: styling,
  // not what the report says happened.
  const auto codec = CodecCards(failed);
  QList<InfoBoardCard> cards = codec.cards;
  for (auto& card : cards) {
    card.status = kINFO_ERROR_CRITICAL;
    card.kind = InfoBoardCardKind::kCODEC;
    card.source = CurrentDocumentSource();
  }

  const auto reason =
      failed.error.isEmpty() ? tr("The message could not be decoded.")
                             : failed.error;
  info_board_->SlotReset();
  info_board_->SetInfoBoardCards(reason, kINFO_ERROR_CRITICAL, cards, operation,
                                 reason);
  QMessageBox::warning(this, operation, reason);
}

auto MainWindow::exec_decoded_decrypt_helper(
    const QString& task,
    const QSharedPointer<GpgOperaContextBasement>& contexts,
    const CodecStageResult& decoded) -> bool {
  // Taken before the wait: this is the tab the input came from.
  const QPointer<QWidget> page = edit_->CurPage();
  GpgOperaHelper::WaitForMultipleOperas(
      this, task, contexts->operas, m_key_list_->GetCurrentGpgContextChannel());

  // Releases the reference cycle the operas hold on this basement, the same as
  // the other exec helpers. Without it every decoded message decrypted in
  // this session keeps its plaintext buffer alive until the process exits.
  contexts->operas.clear();

  // A snapshot, as everywhere: a late result does not change this report.
  const auto opera_results = contexts->opera_results;

  // Overall status like the standard path: the minimum across results. A
  // status of 0 is a warning (e.g. Decrypt & Verify on an encrypt-only
  // message, which has no signature) -- not an error.
  int overall = opera_results.empty() ? -1 : 1;
  for (const auto& result : opera_results) {
    overall = std::min(overall, result.op_info.status);
  }

  // Write the recovered plaintext to the editor (skips failed results), and
  // record what became of it.
  InfoBoardBatchContext context;
  context.document_target = true;
  slot_gpg_opera_buffer_show_helper(opera_results, page, &context);

  // The decoder's section first, in the same object as the OpenPGP result.
  auto codec_cards = CodecCards(decoded).cards;
  for (auto& card : codec_cards) {
    card.kind = InfoBoardCardKind::kCODEC;
    if (overall < 0) card.status = kINFO_ERROR_CRITICAL;
  }

  if (opera_results.empty()) {
    for (auto& card : codec_cards) card.source = CurrentDocumentSource();
    info_board_->SlotReset();
    info_board_->SetInfoBoardCards(
        tr("No operation result available."), kINFO_ERROR_CRITICAL, codec_cards,
        GpgOperationName(GpgOperation::kDECRYPT), {});
    return false;
  }

  context.extra_cards.insert(opera_results.first().input_index, codec_cards);
  slot_result_analyse_show_helper(opera_results, context);

  return overall >= 0;
}

auto MainWindow::stage_file_outputs(const QStringList& paths, GpgOperation op,
                                    GpgOperaContextBasement& contexts,
                                    QList<SafeOutputPath>& safe_outputs,
                                    const QStringList& outputs) -> bool {
  assert(outputs.isEmpty() || outputs.size() == paths.size());
  // A folder is packed into what Settings chooses, and named after it.
  const bool zip = SettingItems::kDesktopFolderArchiveFormat.Read(
                       GetSettings()) == QStringLiteral("zip");
  contexts.archive_format =
      zip ? ArchiveFormat::kZIP : ArchiveFormat::kPAX_RESTRICTED;
  const auto archive_suffix =
      zip ? QStringLiteral("zip") : QStringLiteral("tar");

  QStringList final_output_paths;
  for (qsizetype i = 0; i < paths.size(); ++i) {
    const auto& path = paths.at(i);
    // Category 1 is the archive one: a folder to encrypt, or the encrypted
    // archive one became (.tar or .zip, then .gpg, .pgp or .asc, any case,
    // as the phone names them).
    const QFileInfo info(path);
    const bool archive =
        op == kDECRYPT ? IsOpenPGPArchiveFile(info) : info.isDir();
    QString final_path;
    if (!outputs.isEmpty()) {
      final_path = outputs.at(i);
    } else if (archive) {
      final_path = SetExtensionOfOutputFileForArchive(path, op, contexts.ascii,
                                                      archive_suffix);
    } else {
      final_path = SetExtensionOfOutputFile(path, op, contexts.ascii);
    }
    const auto temp_path =
        PrepareSafeOutputPath(final_path, &final_output_paths, &safe_outputs);

    contexts.GetContextPath(archive ? kARCHIVE_CATEGORY : kFILE_CATEGORY)
        .append(path);
    contexts.GetContextOutPath(archive ? kARCHIVE_CATEGORY : kFILE_CATEGORY)
        .append(temp_path);
  }

  if (check_write_file_paths_helper(final_output_paths, outputs.isEmpty())) {
    return true;
  }
  RemoveSafeOutputWorkDirs(safe_outputs);
  return false;
}

void MainWindow::SlotFileEncrypt(const QStringList& paths, bool ascii,
                                 const QStringList& outputs) {
  // The keys come from this database: the operation runs on it, whatever
  // the key list shows by the time any prompt below has been answered.
  const int channel = m_key_list_->GetCurrentGpgContextChannel();

  GpgOperaContextHolder contexts;
  contexts->ascii = ascii;

  if (!encrypt_operation_key_validate(contexts.Base())) return;
  if (!check_read_file_paths_helper(paths)) return;

  QList<SafeOutputPath> safe_outputs;
  if (!stage_file_outputs(paths, kENCRYPT, *contexts.Base(), safe_outputs,
                          outputs)) {
    return;
  }

  // Symmetric encryption of several items asks for one password here rather
  // than once for every item. Asked before the database check below, so that
  // check also covers the time spent typing.
  if (WantsSharedSymmetricPassphrase(*contexts.Base())) {
    const int count = static_cast<int>(paths.size());
    auto passphrase = PromptNewSymmetricPassphrase(
        channel,
        tr("Symmetric encryption of %n item(s) with one password", nullptr,
           count),
        this);
    if (!passphrase) {
      RemoveSafeOutputWorkDirs(safe_outputs);
      return;
    }
    contexts->symmetric_passphrase = *passphrase;
  }

  if (!same_key_database_helper(channel)) {
    // The staging folders made above would stay behind, hidden.
    RemoveSafeOutputWorkDirs(safe_outputs);
    return;
  }

  GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY, channel,
                              GpgOperaHelper::BuildOperasFileEncrypt);

  GpgOperaHelper::BuildOperas(contexts.Base(), kARCHIVE_CATEGORY, channel,
                              GpgOperaHelper::BuildOperasDirectoryEncrypt);

  exec_file_operas_helper(tr("Encrypting"), contexts.Base(), safe_outputs);
}

void MainWindow::SlotFileDecrypt(const QStringList& paths,
                                 const QStringList& outputs) {
  GpgOperaContextHolder contexts;
  contexts->may_ask_passphrase = true;
  contexts->ascii = true;

  if (!check_read_file_paths_helper(paths)) return;

  QList<SafeOutputPath> safe_outputs;
  if (!stage_file_outputs(paths, kDECRYPT, *contexts.Base(), safe_outputs,
                          outputs)) {
    return;
  }

  GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY,
                              m_key_list_->GetCurrentGpgContextChannel(),
                              GpgOperaHelper::BuildOperasFileDecrypt);

  GpgOperaHelper::BuildOperas(contexts.Base(), kARCHIVE_CATEGORY,
                              m_key_list_->GetCurrentGpgContextChannel(),
                              GpgOperaHelper::BuildOperasArchiveDecrypt);

  exec_file_operas_helper(tr("Decrypting"), contexts.Base(), safe_outputs);
}

void MainWindow::SlotFileSign(const QStringList& paths, bool ascii,
                              const QStringList& outputs) {
  // The keys come from this database: the operation runs on it, whatever
  // the key list shows by the time any prompt below has been answered.
  const int channel = m_key_list_->GetCurrentGpgContextChannel();

  GpgOperaContextHolder contexts;
  contexts->ascii = ascii;
  contexts->may_ask_passphrase = true;

  bool canceled = false;
  const auto sign_keys =
      usable_sign_keys_helper(m_key_list_->GetCheckedKeys(), canceled);
  if (canceled) return;

  contexts->keys = resolve_sign_keys_helper(channel, sign_keys, canceled);
  if (canceled || contexts->keys.isEmpty()) return;

  if (!check_read_file_paths_helper(paths)) return;

  // A folder is never signed whole (the batch helper walks it), so every
  // input lands in the file category.
  QList<SafeOutputPath> safe_outputs;
  if (!stage_file_outputs(paths, kSIGN, *contexts.Base(), safe_outputs,
                          outputs)) {
    return;
  }

  if (!same_key_database_helper(channel)) {
    // The staging folders made above would stay behind, hidden.
    RemoveSafeOutputWorkDirs(safe_outputs);
    return;
  }

  GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY, channel,
                              GpgOperaHelper::BuildOperasFileSign);

  exec_file_operas_helper(tr("Signing"), contexts.Base(), safe_outputs);
}

void MainWindow::SlotFileVerify(const QStringList& paths,
                                const QStringList& data_paths) {
  GpgOperaContextHolder contexts;

  if (!check_read_file_paths_helper(paths)) return;

  // Already paired, by a folder batch: each signature with its data.
  for (qsizetype i = 0; i < data_paths.size() && i < paths.size(); ++i) {
    contexts->GetContextPath(kFILE_CATEGORY).append(paths.at(i));
    contexts->GetContextOutPath(kFILE_CATEGORY).append(data_paths.at(i));
  }

  for (const auto& path : data_paths.isEmpty() ? paths : QStringList{}) {
    QFileInfo info(path);

    QString sign_file_path = path;
    QString data_file_path;

    // The phone's verify sheet pairs by the same rule. An .asc with no data
    // file beside it is a whole signed message, verified alone.
    const auto match = Shell::MatchVerifyFileAt(info);
    bool const possible_singleton_target =
        match.role == Shell::VerifyFileRole::kCombined;
    if (possible_singleton_target) {
      swap(data_file_path, sign_file_path);
    } else if (!match.partner_names.isEmpty()) {
      data_file_path = info.path() + "/" + match.partner_names.first();
    }

    auto data_file_info = QFileInfo(data_file_path);
    if (!possible_singleton_target && !data_file_info.exists()) {
      bool ok;
      QString const text = QInputDialog::getText(
          this, tr("File to be Verified"),
          tr("Please provide An ABSOLUTE Path \n"
             "If Data And Signature is COMBINED within a single file, "
             "KEEP THIS EMPTY: "),
          QLineEdit::Normal, data_file_path, &ok);

      if (!ok) return;

      if (text.isEmpty()) {
        // Combined: the file holds both the data and its signature, verified
        // like a .gpg/.pgp file, with no separate signature.
        data_file_path = sign_file_path;
        sign_file_path.clear();
      } else {
        // Checked like any other input: an unreadable or relative path used
        // to go straight to the engine, which was handed nothing to read.
        const auto [readable, reason] = TargetFilePreCheck(text, true);
        if (QFileInfo(text).isRelative() || !readable) {
          QMessageBox::critical(
              this, tr("Error"),
              tr("Cannot read the data file \"%1\": %2")
                  .arg(text, QFileInfo(text).isRelative()
                                 ? tr("the path is not absolute")
                                 : reason));
          return;
        }
        data_file_path = text;
      }
      data_file_info = QFileInfo(data_file_path);
    }

    contexts->GetContextPath(kFILE_CATEGORY).append(sign_file_path);
    contexts->GetContextOutPath(kFILE_CATEGORY).append(data_file_path);
  }

  GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY,
                              m_key_list_->GetCurrentGpgContextChannel(),
                              GpgOperaHelper::BuildOperasFileVerify);

  exec_operas_helper(tr("Verifying"), contexts.Base());

  if (!contexts->unknown_fprs.isEmpty()) {
    slot_verifying_unknown_signature_helper(contexts->unknown_fprs);
  }
}

void MainWindow::SlotFileEncryptSign(const QStringList& paths, bool ascii,
                                     const QStringList& outputs) {
  // The keys come from this database: the operation runs on it, whatever
  // the key list shows by the time any prompt below has been answered.
  const int channel = m_key_list_->GetCurrentGpgContextChannel();

  GpgOperaContextHolder contexts;
  contexts->ascii = ascii;
  contexts->may_ask_passphrase = true;

  auto keys = m_key_list_->GetCheckedKeys();
  auto enc_keys = check_encrypt_keys_helper(keys);
  if (enc_keys.empty()) return;

  bool canceled = false;
  contexts->keys = resolve_encrypt_recipients_helper(enc_keys, canceled);
  if (canceled || contexts->keys.empty()) return;

  if (!sign_operation_key_validate(contexts.Base())) return;
  if (!check_read_file_paths_helper(paths)) return;

  QList<SafeOutputPath> safe_outputs;
  if (!stage_file_outputs(paths, kENCRYPT, *contexts.Base(), safe_outputs,
                          outputs)) {
    return;
  }

  if (!same_key_database_helper(channel)) {
    // The staging folders made above would stay behind, hidden.
    RemoveSafeOutputWorkDirs(safe_outputs);
    return;
  }

  GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY, channel,
                              GpgOperaHelper::BuildOperasFileEncryptSign);

  GpgOperaHelper::BuildOperas(contexts.Base(), kARCHIVE_CATEGORY, channel,
                              GpgOperaHelper::BuildOperasDirectoryEncryptSign);

  exec_file_operas_helper(tr("Encrypting and Signing"), contexts.Base(),
                          safe_outputs);
}

void MainWindow::SlotFileDecryptVerify(const QStringList& paths,
                                       const QStringList& outputs) {
  GpgOperaContextHolder contexts;
  contexts->may_ask_passphrase = true;
  contexts->ascii = true;

  if (!check_read_file_paths_helper(paths)) return;

  QList<SafeOutputPath> safe_outputs;
  if (!stage_file_outputs(paths, kDECRYPT, *contexts.Base(), safe_outputs,
                          outputs)) {
    return;
  }

  GpgOperaHelper::BuildOperas(contexts.Base(), kFILE_CATEGORY,
                              m_key_list_->GetCurrentGpgContextChannel(),
                              GpgOperaHelper::BuildOperasFileDecryptVerify);

  GpgOperaHelper::BuildOperas(contexts.Base(), kARCHIVE_CATEGORY,
                              m_key_list_->GetCurrentGpgContextChannel(),
                              GpgOperaHelper::BuildOperasArchiveDecryptVerify);

  exec_file_operas_helper(tr("Decrypting and Verifying"), contexts.Base(),
                          safe_outputs);

  if (!contexts->unknown_fprs.isEmpty()) {
    slot_verifying_unknown_signature_helper(contexts->unknown_fprs);
  }
}

}  // namespace GpgFrontend::UI