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

#include <QFileInfo>

#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"
#include "ui/main_window/MainWindow.h"

/**
 * @file FileBattles.cpp
 * @brief File operations, each with its way back, on files the run writes.
 */

namespace GpgFrontend::Screenshot {

namespace {

using UI::MainWindow;

/// Bytes a text round trip could not carry: every byte value, twice.
auto FileData() -> QByteArray {
  QByteArray data("Battle test file.\n");
  for (int round = 0; round < 2; ++round) {
    for (int b = 0; b < 256; ++b) data.append(static_cast<char>(b));
  }
  return data;
}

const auto kSymmetricPassphrase = u"battle-symmetric-1"_s;

auto CheckOk(BattleContext& ctx, const std::optional<BattleStatus>& status,
             const QString& label) -> bool {
  return ctx.Check(status && *status == kINFO_ERROR_OK, label,
                   status ? QString::number(*status) : u"none"_s);
}

/// @p path exists and starts with @p head.
auto CheckFileStarts(BattleContext& ctx, const QString& path,
                     const QByteArray& head, const QString& label) -> bool {
  const auto data = ReadBattleFile(path);
  return ctx.Check(data.startsWith(head), label,
                   u"%1: %2"_s.arg(path, QString::fromLatin1(data.left(40))));
}

auto CheckSameFile(BattleContext& ctx, const QString& path,
                   const QByteArray& want, const QString& label) -> bool {
  const auto data = ReadBattleFile(path);
  return ctx.Check(
      data == want, label,
      u"%1: %2 bytes, want %3"_s.arg(path).arg(data.size()).arg(want.size()));
}

auto OpenWithOwnKey(BattleContext& ctx, const QString& tab) -> MainWindow* {
  auto* window = OpenBattleWindow(ctx, tab);
  if (window == nullptr || !CheckOnly(ctx, window, ctx.Keys().own_email)) {
    return nullptr;
  }
  return window;
}

auto EncryptDecrypt(BattleContext& ctx) -> bool {
  auto* window = OpenWithOwnKey(ctx, u"file encrypt"_s);
  const auto data = FileData();
  const auto plain = WriteBattleFile(ctx, u"plain.bin"_s, data);
  if (window == nullptr || plain.isEmpty()) return false;

  const auto sealed = plain + u".asc"_s;
  if (!CheckOk(ctx,
               RunOperation(
                   ctx, window,
                   [&]() { window->SlotFileEncrypt({plain}, true, {sealed}); },
                   u"file-encrypt"_s),
               u"file-encrypt-ok"_s) ||
      !CheckFileStarts(ctx, sealed, "-----BEGIN PGP MESSAGE-----",
                       u"output-is-armored-message"_s)) {
    return false;
  }

  const auto opened = plain + u".out"_s;
  return CheckOk(ctx,
                 RunOperation(
                     ctx, window,
                     [&]() { window->SlotFileDecrypt({sealed}, {opened}); },
                     u"file-decrypt"_s),
                 u"file-decrypt-ok"_s) &&
         CheckSameFile(ctx, opened, data, u"decrypted-bytes-match"_s);
}

/// Sign @p plain detached; the signature's path, or empty after failing.
auto SignDetached(BattleContext& ctx, MainWindow* window, const QString& plain)
    -> QString {
  const auto signature = plain + u".sig.asc"_s;
  if (!CheckOk(ctx,
               RunOperation(
                   ctx, window,
                   [&]() { window->SlotFileSign({plain}, true, {signature}); },
                   u"file-sign"_s),
               u"file-sign-ok"_s) ||
      !CheckFileStarts(ctx, signature, "-----BEGIN PGP SIGNATURE-----",
                       u"output-is-armored-signature"_s)) {
    return {};
  }
  return signature;
}

auto SignVerify(BattleContext& ctx) -> bool {
  auto* window = OpenWithOwnKey(ctx, u"file sign"_s);
  const auto plain = WriteBattleFile(ctx, u"plain.bin"_s, FileData());
  if (window == nullptr || plain.isEmpty()) return false;
  const auto signature = SignDetached(ctx, window, plain);
  if (signature.isEmpty()) return false;
  return CheckOk(
      ctx,
      RunOperation(
          ctx, window, [&]() { window->SlotFileVerify({signature}, {plain}); },
          u"file-verify"_s),
      u"file-verify-ok"_s);
}

/// A file changed after it was signed must not verify as good.
auto TamperedDetached(BattleContext& ctx) -> bool {
  auto* window = OpenWithOwnKey(ctx, u"file tampered"_s);
  auto data = FileData();
  const auto plain = WriteBattleFile(ctx, u"plain.bin"_s, data);
  if (window == nullptr || plain.isEmpty()) return false;
  const auto signature = SignDetached(ctx, window, plain);
  if (signature.isEmpty()) return false;

  data[0] = 'b';
  if (WriteBattleFile(ctx, u"plain.bin"_s, data).isEmpty()) return false;
  const auto verified = RunOperation(
      ctx, window, [&]() { window->SlotFileVerify({signature}, {plain}); },
      u"file-verify"_s);
  return ctx.Check(verified && *verified != kINFO_ERROR_OK,
                   u"tampered-file-not-good"_s,
                   verified ? QString::number(*verified) : u"none"_s);
}

auto EncryptSignDecryptVerify(BattleContext& ctx) -> bool {
  auto* window = OpenWithOwnKey(ctx, u"file encrypt sign"_s);
  const auto data = FileData();
  const auto plain = WriteBattleFile(ctx, u"plain.bin"_s, data);
  if (window == nullptr || plain.isEmpty()) return false;

  const auto sealed = plain + u".gpg"_s;
  ExpectSigningKeyPicker(ctx, ctx.Keys().own_email);
  if (!CheckOk(
          ctx,
          RunOperation(
              ctx, window,
              [&]() { window->SlotFileEncryptSign({plain}, false, {sealed}); },
              u"file-encrypt-sign"_s),
          u"file-encrypt-sign-ok"_s) ||
      !ctx.Check(!ReadBattleFile(sealed).startsWith("-----BEGIN"),
                 u"output-is-binary"_s)) {
    return false;
  }
  const auto opened = plain + u".out"_s;
  return CheckOk(
             ctx,
             RunOperation(
                 ctx, window,
                 [&]() { window->SlotFileDecryptVerify({sealed}, {opened}); },
                 u"file-decrypt-verify"_s),
             u"file-decrypt-verify-ok"_s) &&
         CheckSameFile(ctx, opened, data, u"decrypted-bytes-match"_s);
}

/// No key ticked: the file is encrypted to a passphrase, and opens with it.
auto Symmetric(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"file symmetric"_s);
  const auto data = FileData();
  const auto plain = WriteBattleFile(ctx, u"plain.bin"_s, data);
  if (window == nullptr || plain.isEmpty()) return false;

  const auto sealed = plain + u".asc"_s;
  AnswerPassphrases(ctx, u"symmetric-new"_s, {kSymmetricPassphrase});
  if (!CheckOk(ctx,
               RunOperation(
                   ctx, window,
                   [&]() { window->SlotFileEncrypt({plain}, true, {sealed}); },
                   u"file-encrypt"_s),
               u"file-encrypt-ok"_s) ||
      !CheckFileStarts(ctx, sealed, "-----BEGIN PGP MESSAGE-----",
                       u"output-is-armored-message"_s)) {
    return false;
  }
  // GnuPG's agent may still hold the passphrase and not ask again.
  AnswerPassphrases(ctx, u"symmetric-open"_s, {kSymmetricPassphrase});
  const auto opened = plain + u".out"_s;
  return CheckOk(ctx,
                 RunOperation(
                     ctx, window,
                     [&]() { window->SlotFileDecrypt({sealed}, {opened}); },
                     u"file-decrypt"_s),
                 u"file-decrypt-ok"_s) &&
         CheckSameFile(ctx, opened, data, u"decrypted-bytes-match"_s);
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
}

}  // namespace GpgFrontend::Screenshot
