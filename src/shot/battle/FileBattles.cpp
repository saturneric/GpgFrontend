/**
 * Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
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

#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QInputDialog>

#include "shot/battle/BattleScenario.h"
#include "shot/battle/prim/App.h"
#include "shot/battle/prim/Battle.h"
#include "shot/battle/prim/Files.h"
#include "shot/battle/prim/Flows.h"
#include "shot/battle/prim/Ui.h"

/**
 * @file FileBattles.cpp
 * @brief File operations, each with its way back, on files the run writes.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::By;
using Prim::Op;
using Prim::Want;

const auto kSymmetricPassphrase = u"battle-symmetric-1"_s;

auto EncryptDecrypt(BattleContext& ctx) -> bool {
  Battle b(ctx, u"file encrypt"_s);
  b.Tick({b.Own()});
  Prim::RoundTripFile(b, Op::kENCRYPT, Op::kDECRYPT, true,
                      Prim::BinaryFileData());
  return b.Ok();
}

auto SignVerify(BattleContext& ctx) -> bool {
  Battle b(ctx, u"file sign"_s);
  b.Tick({b.Own()});
  const auto [plain, signature] =
      Prim::SignFileDetached(b, Prim::BinaryFileData());
  b.DoFiles(Op::kVERIFY, {signature}, {plain});
  return b.Ok();
}

/// A file changed after it was signed must not verify as good.
auto TamperedDetached(BattleContext& ctx) -> bool {
  Battle b(ctx, u"file tampered"_s);
  b.Tick({b.Own()});
  auto data = Prim::BinaryFileData();
  const auto [plain, signature] = Prim::SignFileDetached(b, data);
  data[0] = 'b';
  b.WriteFile(u"plain.bin"_s, data);
  b.DoFiles(Op::kVERIFY, {signature}, {plain}, true, Want::kNOT_OK);
  return b.Ok();
}

auto EncryptSignDecryptVerify(BattleContext& ctx) -> bool {
  Battle b(ctx, u"file encrypt sign"_s);
  b.Tick({b.Own()});
  Prim::RoundTripFile(b, Op::kENCRYPT_SIGN, Op::kDECRYPT_VERIFY, false,
                      Prim::BinaryFileData());
  return b.Ok();
}

/// No key ticked: the file is encrypted to a passphrase, and opens with it.
auto Symmetric(BattleContext& ctx) -> bool {
  Battle b(ctx, u"file symmetric"_s);
  b.TickNone();
  const auto data = Prim::BinaryFileData();
  const auto plain = b.WriteFile(u"plain.bin"_s, data);
  const auto sealed = plain + u".asc"_s;
  b.Answer(u"symmetric-new"_s, {kSymmetricPassphrase});
  b.DoFiles(Op::kENCRYPT, {plain}, {sealed});
  // GnuPG's agent may still hold the passphrase and not ask again.
  b.Answer(u"symmetric-open"_s, {kSymmetricPassphrase});
  const auto opened = plain + u".out"_s;
  b.DoFiles(Op::kDECRYPT, {sealed}, {opened});
  b.FileIs(opened, data, u"decrypted-bytes-match"_s);
  return b.Ok();
}

/// A folder to encrypt: a text file, and a binary one a level down.
auto FolderFiles() -> QMap<QString, QByteArray> {
  return {{u"notes.txt"_s, QByteArray("Battle folder notes.\n")},
          {u"sub/data.bin"_s, Prim::BinaryFileData()}};
}

/**
 * @brief Encrypt the folder at @p folder, then decrypt what it became beside
 *        it: the folder there is kept as ".bak" after the app asks, and the
 *        new one holds the same files.
 */
auto FolderRoundTrip(Battle& b, const QString& folder,
                     const QString& archive_suffix) -> bool {
  const auto sealed = folder + archive_suffix + u".gpg"_s;
  b.DoFiles(Op::kENCRYPT, {folder}, {}, false);
  if (!b.Ok()) return false;
  const auto data = b.ReadFile(sealed);
  b.Expect(!data.isEmpty() && !data.startsWith("-----BEGIN"),
           u"folder-sealed-binary"_s, sealed);
  Prim::OnMessageBox(
      b.Ctx(), u"folder-exists"_s,
      u"folder \"%1\" already exists"_s.arg(QFileInfo(folder).fileName()),
      QMessageBox::Ok);
  b.DoFiles(Op::kDECRYPT, {sealed}, {});
  b.FolderIs(folder, FolderFiles(), u"folder-came-back"_s);
  return b.FolderIs(folder + u".bak"_s, FolderFiles(), u"old-folder-kept"_s);
}

/// A folder is encrypted into one .tar.gpg, and decrypts to the same files.
auto FolderEncryptDecrypt(BattleContext& ctx) -> bool {
  Battle b(ctx, u"folder"_s);
  b.Tick({b.Own()});
  FolderRoundTrip(b, b.WriteFolder(u"docs"_s, FolderFiles()), u".tar"_s);
  return b.Ok();
}

/// With ZIP chosen in Settings, a folder is encrypted into a .zip.gpg.
auto FolderZip(BattleContext& ctx) -> bool {
  Battle b(ctx, u"folder zip"_s);
  auto settings = b.OpenSettings("GpgFrontend::UI::GeneralTab");
  auto* formats = Prim::Await<QComboBox>(ctx, settings.Page(),
                                         By::Name(u"folderArchiveComboBox"_s),
                                         u"archive-formats-offered"_s);
  const auto zip = formats != nullptr ? formats->findData(u"zip"_s) : -1;
  b.Expect(formats == nullptr || zip >= 0, u"zip-offered"_s);
  if (!b.Ok()) return false;
  Prim::Choose(ctx, formats, formats->itemText(zip), u"archive-format"_s);
  settings.Ok();
  b.Tick({b.Own()});
  FolderRoundTrip(b, b.WriteFolder(u"docs"_s, FolderFiles()), u".zip"_s);
  return b.Ok();
}

/**
 * @brief Encrypting where the result already is asks first: Cancel leaves
 *        the file there as it was, OK replaces it.
 */
auto OverwriteConfirm(BattleContext& ctx) -> bool {
  Battle b(ctx, u"overwrite"_s);
  b.Tick({b.Own()});
  const auto plain = b.WriteFile(u"report.txt"_s, "Battle report.\n");
  const auto sealed = plain + u".asc"_s;
  b.DoFiles(Op::kENCRYPT, {plain}, {});
  const auto first = b.ReadFile(sealed);
  b.Expect(first.startsWith("-----BEGIN PGP MESSAGE-----"),
           u"first-result-written"_s, sealed);

  const auto question = u"target file \"report.txt.asc\" already exists"_s;
  Prim::OnMessageBox(ctx, u"replace-declined"_s, question, QMessageBox::Cancel);
  b.DoFiles(Op::kENCRYPT, {plain}, {}, true, Want::kCANCELLED);
  b.FileIs(sealed, first, u"result-left-as-it-was"_s);

  Prim::OnMessageBox(ctx, u"replace-accepted"_s, question, QMessageBox::Ok);
  b.DoFiles(Op::kENCRYPT, {plain}, {});
  const auto second = b.ReadFile(sealed);
  b.Expect(second.startsWith("-----BEGIN PGP MESSAGE-----") && second != first,
           u"result-replaced"_s);
  const auto opened = plain + u".out"_s;
  b.DoFiles(Op::kDECRYPT, {sealed}, {opened});
  b.FileIs(opened, "Battle report.\n", u"replaced-result-opens"_s);
  return b.Ok();
}

/**
 * @brief A detached signature whose data file was moved: the app asks where
 *        the data is, and checks the signature against what it is given.
 */
auto VerifyDetachedMoved(BattleContext& ctx) -> bool {
  Battle b(ctx, u"moved"_s);
  b.Tick({b.Own()});
  const auto data = Prim::BinaryFileData();
  // A binary .sig: an .asc with nothing beside it is taken for a whole
  // signed message, and verified alone.
  const auto plain = b.WriteFile(u"plain.bin"_s, data);
  const auto signature = plain + u".sig"_s;
  b.DoFiles(Op::kSIGN, {plain}, {signature}, false);
  if (!b.Ok()) return false;
  const auto moved = b.NewPath(u"moved.bin"_s);
  b.Expect(QFile::rename(plain, moved), u"data-moved"_s, moved);

  const auto point_to = [&ctx](const QString& path) {
    Prim::OnWindow(
        ctx, u"data-file-asked"_s, u"QInputDialog"_s,
        [path](QWidget* w) {
          auto* dialog = qobject_cast<QInputDialog*>(w);
          if (dialog == nullptr) return;
          dialog->setTextValue(path);
          dialog->accept();
        },
        u"File to be Verified"_s);
  };
  point_to(moved);
  b.DoFiles(Op::kVERIFY, {signature}, {});

  auto changed = data;
  changed[0] = 'b';
  b.WriteFile(u"moved.bin"_s, changed);
  point_to(moved);
  b.DoFiles(Op::kVERIFY, {signature}, {}, true, Want::kNOT_OK);
  return b.Ok();
}

/**
 * @brief The File Panel's own file handling: a new folder, a rename, and
 *        Move to Trash.
 */
auto PanelManage(BattleContext& ctx) -> bool {
  Battle b(ctx, u"panel"_s);
  const auto root = b.WriteFolder(
      u"panel"_s, {{u"keep.txt"_s, "kept\n"}, {u"old.txt"_s, "renamed\n"}});
  auto panel = Prim::FilePanel::Open(b, root);
  panel.NewFolder(u"Reports"_s);
  panel.Rename(u"old.txt"_s, u"new.txt"_s);
  b.FileIs(QDir(root).filePath(u"new.txt"_s), "renamed\n",
           u"renamed-file-kept-its-bytes"_s);
  panel.Trash(u"keep.txt"_s);
  return b.Ok();
}

/**
 * @brief "Encrypt Folders File by File" on a folder in the File Panel: the
 *        app lists what it found and asks, then each file gets its own
 *        result beside it, which decrypts to it.
 */
auto FolderEach(BattleContext& ctx) -> bool {
  Battle b(ctx, u"each"_s);
  b.Tick({b.Own()});
  const auto parent = b.WriteFolder(u"each"_s, {});
  const auto docs = b.WriteFolder(u"each/docs"_s, FolderFiles());
  auto panel = Prim::FilePanel::Open(b, parent);
  panel.EachFileInside(true);
  panel.Select({u"docs"_s});
  Prim::OnWindow(
      ctx, u"each-file-asked"_s, u"QDialog"_s,
      [&ctx](QWidget* w) {
        Prim::Click(ctx, w, By::Text(u"Start"_s), u"each-file-start"_s);
      },
      u"Encrypt Each File Inside"_s);
  b.DoAction(u"encrypt"_s);
  const auto files = FolderFiles();
  for (auto it = files.cbegin(); it != files.cend(); ++it) {
    const auto sealed = QDir(docs).filePath(it.key() + u".gpg"_s);
    const auto opened = sealed + u".out"_s;
    b.DoFiles(Op::kDECRYPT, {sealed}, {opened});
    b.FileIs(opened, it.value(), u"each-file-came-back"_s);
  }
  return b.Ok();
}

}  // namespace

void RegisterFileBattles(QList<BattleScenario>& scenarios) {
  const auto windows = BattleBaseWindows();
  const QList<BattleEngine> both{BattleEngine::kGNUPG, BattleEngine::kRPGP};
  scenarios.append(
      {u"file-encrypt-decrypt"_s, {u"smoke"_s}, both, windows, EncryptDecrypt});
  scenarios.append(
      {u"file-sign-verify"_s, {u"smoke"_s}, both, windows, SignVerify});
  scenarios.append({u"file-encrypt-sign-decrypt-verify"_s,
                    {u"full"_s},
                    both,
                    windows,
                    EncryptSignDecryptVerify});
  scenarios.append({u"file-tampered-detached"_s,
                    {u"full"_s},
                    both,
                    windows,
                    TamperedDetached});
  scenarios.append({u"file-symmetric"_s,
                    {u"full"_s, u"needs:pinentry"_s},
                    both,
                    windows,
                    Symmetric});
  scenarios.append({u"file-folder-encrypt-decrypt"_s,
                    {u"smoke"_s},
                    both,
                    windows,
                    FolderEncryptDecrypt});
  auto settings_windows = windows;
  settings_windows.append(QString::fromLatin1(Prim::kSettingsDialogClass));
  scenarios.append({u"file-folder-zip"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    settings_windows,
                    FolderZip});
  scenarios.append({u"file-overwrite-confirm"_s,
                    {u"full"_s},
                    both,
                    windows,
                    OverwriteConfirm});
  scenarios.append({u"file-verify-detached-moved"_s,
                    {u"full"_s},
                    both,
                    windows,
                    VerifyDetachedMoved});
  scenarios.append({u"file-panel-manage"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    windows,
                    PanelManage});
  scenarios.append(
      {u"file-folder-each"_s, {u"full"_s}, both, windows, FolderEach});
}

}  // namespace GpgFrontend::Screenshot
