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

#include "GpgFrontend.h"

#if defined(Q_OS_LINUX) || defined(Q_OS_FREEBSD)

#include <QDir>
#include <QFileInfo>
#include <QLibrary>
#include <cstring>

#include "core/function/GFBufferFactory.h"
#include "core/function/SystemSecretStore.h"
#include "core/utils/MemoryUtils.h"
#include "plat/common/LibSecretAbi.h"
#include "plat/common/LibSecretLoader.h"
#include "plat/common/LibSecretSearchPath.h"
#include "plat/common/PlatformSecretStore.h"

namespace GpgFrontend {

namespace {

// libsecret is resolved at runtime so that neither the build nor the shipped
// bundle depends on it; LibSecretAbi.h restates the parts of its ABI we touch,
// and LibSecretLoader.h what gfpipe's key store shares of it.
using SecretAbi::GFGError;
using SecretAbi::kSchema;

/// libsecret as this process loaded it, and why it could not.
struct LibSecret : SecretAbi::LibSecretApi {
  /// Why the library is unusable. Empty once it loaded.
  QString error;

  /**
   * @brief Consume a GError, returning its message (LibSecretApi::TakeError()).
   *
   * Every libsecret call here reports failure as a bare false or NULL, which
   * cannot distinguish a locked keyring from an absent daemon from a rejected
   * write. The message is the only thing that can, so it is always collected
   * rather than passed as NULL and discarded.
   */
  [[nodiscard]] auto TakeError(GFGError*& gerror) const -> QString {
    return QString::fromStdString(LibSecretApi::TakeError(gerror));
  }
};

auto ResolveLibSecret() -> const LibSecret& {
  static const LibSecret kLib = []() -> LibSecret {
    // Kept per candidate rather than only for the last one: "no such file" for
    // a bundled copy and "undefined symbol" for the host's are different bugs,
    // and one message can only ever describe one of them.
    QStringList failures;

    const auto candidates =
        LibSecretSearchPaths(qEnvironmentVariable("APPDIR"),
                             qEnvironmentVariable(kLibSecretPathEnv));

    for (const auto& candidate : candidates) {
      // Asked before QLibrary, because QLibrary answers a name it was never
      // given: having failed to open the path verbatim it retries with "lib"
      // and ".so" pasted on, and reports the error from that last attempt. A
      // missing bundled copy would be reported as
      // ".../liblibsecret-1.so.0.so: cannot open shared object file", which
      // sends whoever reads it looking for a file nobody ever asked for.
      if (QDir::isAbsolutePath(candidate) && !QFileInfo::exists(candidate)) {
        failures << u"%1 (no such file)"_s.arg(candidate);
        continue;
      }

      QLibrary library(candidate);

      // RTLD_NOW, not QLibrary's lazy default. The failure this list exists
      // for -- a libsecret older or newer than the glib in front of it on the
      // search path -- is a missing function symbol, and lazy binding defers
      // that to the first call, where it takes the process down from inside a
      // settings page instead of greying out a menu item here.
      library.setLoadHints(QLibrary::ResolveAllSymbolsHint);

      if (!library.load()) {
        // errorString() is the whole point of this branch. A missing package
        // and a package that is present but cannot resolve its own
        // dependencies -- the usual way a bundled build shadows the host's
        // glib -- are the same greyed-out menu item to the user, and only the
        // loader can tell them apart.
        failures << u"%1 (%2)"_s.arg(candidate,
                                     library.errorString().trimmed());
        continue;
      }

      // Declared here, not outside the loop: a candidate that resolves only
      // half its symbols must not leave those behind for the next one.
      LibSecret out;
      out.Resolve(
          [&library](const char* name) { return library.resolve(name); });

      if (!out.Loaded()) {
        failures << u"%1 loaded but its symbols could not be "
                    "resolved"_s.arg(library.fileName());
        // Not left mapped: a half-usable copy has no business staying in the
        // process while the next candidate is tried.
        library.unload();
        continue;
      }

      // Which copy answered matters when several are reachable, and it is the
      // first thing to ask for when the store misbehaves rather than vanishes.
      qDebug().noquote() << "libsecret loaded from" << library.fileName();

      // Not a load failure, so this candidate still wins -- but it is worth
      // saying out loud, because the symptom it produces is the one this whole
      // path exists to remove: a locked keyring that never prompts.
      if (!out.CanUnlock()) {
        qWarning().noquote()
            << library.fileName()
            << "cannot unlock the keyring on demand: it does not export the "
               "secret service entry points";
      }

      return out;
    }

    LibSecret failed;
    failed.error = u"%1 could not be loaded; tried: %2"_s.arg(
        QLatin1StringView(kLibSecretSoname), failures.join(u"; "_s));
    qWarning().noquote() << failed.error;
    return failed;
  }();

  return kLib;
}

/**
 * @brief Secret Service backend, reached through libsecret.
 */
class LinuxSecretStore final : public SystemSecretStore {
 public:
  [[nodiscard]] auto Name() const -> QString override { return u"libsecret"_s; }

  [[nodiscard]] auto IsAvailable() -> bool override {
    const auto& lib = ResolveLibSecret();
    if (!lib.Loaded()) {
      last_error_ = lib.error;
      return false;
    }

    // A missing daemon and a missing entry both come back as NULL, so the only
    // honest check is a full round trip. Kept only while it can be trusted: it
    // can prompt to unlock, and a keyring that was merely locked must not read
    // as unavailable for the rest of the process.
    const auto probe = availability_.Check(*this);
    if (!probe.ok) last_error_ = probe.detail;
    return probe.ok;
  }

  auto Read(const QString& account) -> GFBufferOrNone override {
    const auto& lib = ResolveLibSecret();
    if (!lib.Loaded()) return {};

    const auto account_utf8 = account.toUtf8();
    GFGError* error = nullptr;
    char* raw =
        lib.lookup(&kSchema, nullptr, &error, "service", SystemSecretService(),
                   "account", account_utf8.constData(), nullptr);
    last_error_ = lib.TakeError(error);

    // A missing entry is not a failure and leaves the error unset, so only a
    // populated message means something actually went wrong.
    if (raw == nullptr) return {};

    // Straight into a GFBuffer: a QByteArray in between would be one more copy
    // of the secret that nothing wipes.
    auto decoded = GFBufferFactory::FromBase64(GFBuffer(raw, std::strlen(raw)));
    lib.Release(raw);

    if (!decoded) {
      qWarning() << "stored secret is not valid base64, account:" << account;
      return {};
    }

    return decoded;
  }

  auto Write(const QString& account, const GFBuffer& secret) -> bool override {
    const auto& lib = ResolveLibSecret();
    if (!lib.Loaded()) return false;

    // The API takes a NUL-terminated string, so binary secrets travel base64.
    auto encoded = GFBufferFactory::ToBase64(secret);
    if (!encoded) return false;

    auto encoded_bytes = encoded->ConvertToQByteArray();
    const auto account_utf8 = account.toUtf8();
    const auto label = u"GpgFrontend: %1"_s.arg(account).toUtf8();

    GFGError* error = nullptr;
    const int ok = lib.store(&kSchema, nullptr, label.constData(),
                             encoded_bytes.constData(), nullptr, &error,
                             "service", SystemSecretService(), "account",
                             account_utf8.constData(), nullptr);
    last_error_ = lib.TakeError(error);

    WipeByteArray(encoded_bytes);
    return ok != 0;
  }

  auto Remove(const QString& account) -> bool override {
    const auto& lib = ResolveLibSecret();
    if (!lib.Loaded()) return false;

    const auto account_utf8 = account.toUtf8();
    GFGError* error = nullptr;
    lib.clear(&kSchema, nullptr, &error, "service", SystemSecretService(),
              "account", account_utf8.constData(), nullptr);
    last_error_ = lib.TakeError(error);

    // clear_sync reports false when there was nothing to remove, which is the
    // state the caller wanted either way. A GError is a real failure: the entry
    // may still be there.
    return last_error_.isEmpty();
  }

  /**
   * @brief Unlock the default collection, prompting the user if it is locked.
   *
   * secret_password_lookup_sync() looks like it already does this, and in the
   * common case it does: on finding the wanted item among the ones the daemon
   * reports as locked, it unlocks that item, which raises the prompt. The case
   * it does not cover is the one that matters here -- a collection that has not
   * been opened since boot, whose items the daemon does not report at all.
   * Search comes back with nothing in either list, so nothing is unlocked,
   * nothing is prompted, and the lookup returns NULL without even setting an
   * error. Unlocking the collection by name asks the same question with no
   * search in the way, so the answer no longer depends on what the daemon is
   * willing to enumerate while locked.
   *
   * @return true when the default collection is now unlocked
   */
  [[nodiscard]] auto Unlock() -> bool override {
    const auto& lib = ResolveLibSecret();

    // Recorded rather than merely returned. Everything downstream of a failed
    // unlock ends at the reset prompt, and that dialog shows nothing but
    // LastError(): staying quiet here puts the user in front of the most
    // destructive choice the application offers with an empty detail box,
    // which is the state this whole path exists to end.
    if (!lib.Loaded()) {
      last_error_ = lib.error;
      return false;
    }

    if (!lib.CanUnlock()) {
      last_error_ =
          u"this libsecret cannot unlock the keyring on demand; it does not "
          "export the secret service entry points"_s;
      return false;
    }

    // A no-op when the collection is already open: the service answers with
    // the path and no prompt object, so nobody is asked anything. That is
    // what makes this safe to call before knowing whether it was locked.
    std::string reason;
    const auto outcome = UnlockDefaultCollection(lib, reason);
    last_error_ = QString::fromStdString(reason);
    return outcome == SecretAbi::UnlockOutcome::kUnlocked;
  }

  [[nodiscard]] auto LastError() const -> QString override {
    return last_error_;
  }

 private:
  /// Message from the most recent call, empty when it did not fail.
  QString last_error_;

  SecretStoreAvailability availability_;
};

}  // namespace

void InstallPlatformSecretStore() {
  const auto& lib = ResolveLibSecret();
  if (!lib.Loaded()) {
    RegisterSystemSecretStoreUnavailable(lib.error);
    return;
  }

  RegisterSystemSecretStore(std::make_unique<LinuxSecretStore>());
}

}  // namespace GpgFrontend

#endif
