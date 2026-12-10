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

#include "BuildInfoUtils.h"

#include <archive.h>
#if GF_ENGINE_GNUPG
#include <assuan.h>
#include <gpg-error.h>
#include <gpgme.h>
#endif
// The OpenSSL a build was made beside; the Android build has none.
#if __has_include(<openssl/opensslv.h>)
#include <openssl/opensslv.h>
#endif
#include <sodium.h>

#include "GpgFrontendBuildInfo.h"
#include "core/utils/CommonUtils.h"

namespace GpgFrontend {

auto GetProjectName() -> QString { return {PROJECT_NAME}; }

auto GetProjectOrganization() -> QString { return {PROJECT_ORGANIZATION}; }

auto GetProjectVersion() -> QString {
  return QStringLiteral("v") + QStringLiteral(VERSION_FULL);
}

auto GetProjectVersionCore() -> QString {
  return (QStringList{} << "v" << VERSION_MAJOR << "." << VERSION_MINOR << "."
                        << VERSION_PATCH)
      .join("");
}

auto GetProjectBuildVersion() -> QString { return BUILD_VERSION; }

auto GetProjectBuildTimestamp() -> QDateTime {
  return QDateTime::fromString(BUILD_TIMESTAMP, Qt::ISODate);
}

auto GetProjectBuildGitBranchName() -> QString { return GIT_BRANCH_NAME; }

auto GetProjectBuildGitCommitHash() -> QString { return GIT_COMMIT_HASH; }

auto GetProjectBuildGitVersion() -> QString { return GIT_VERSION; }

auto GetProjectQtVersion() -> QString { return {qVersion()}; }

auto GetProjectOpenSSLVersion() -> QString {
#ifdef OPENSSL_FULL_VERSION_STR
  return {OPENSSL_FULL_VERSION_STR};
#else
  return {};
#endif
}

#if GF_ENGINE_GNUPG
auto GetProjectGpgMEVersion() -> QString { return {GPGME_VERSION}; }

auto GetProjectAssuanVersion() -> QString { return {ASSUAN_VERSION}; }

auto GetProjectGpgErrorVersion() -> QString { return {GPG_ERROR_VERSION}; }
#else
// A build without the GnuPG engine links none of them.
auto GetProjectGpgMEVersion() -> QString { return {}; }

auto GetProjectAssuanVersion() -> QString { return {}; }

auto GetProjectGpgErrorVersion() -> QString { return {}; }
#endif

auto GetProjectLibarchiveVersion() -> QString {
  return {ARCHIVE_VERSION_ONLY_STRING};
}

auto GetHttpRequestUserAgent() -> QString { return HTTP_REQUEST_USER_AGENT; }

auto HasRustSupport() -> bool {
#ifdef HAS_RUST_SUPPORT
  return true;
#else
  return false;
#endif
}

auto GetAppDisplayName() -> QString { return {APP_DISPLAY_NAME}; }

auto GetAppProfileName() -> QString { return {APP_PROFILE_NAME}; }

auto IsStableBuild() -> bool { return APP_BUILD_STABLE != 0; }

auto IsPortableBuild() -> bool { return APP_BUILD_PORTABLE != 0; }

auto GetInstallKind() -> QString { return QStringLiteral(APP_INSTALL_KIND); }

auto GetAppProfileSchemaVersion() -> int { return APP_PROFILE_SCHEMA_VERSION; }

auto GetAppProfileMinReaderSchema() -> int {
  return APP_PROFILE_MIN_READER_SCHEMA;
}

auto GetSodiumVersion() -> QString {
  if (!EnsureSodiumInit()) return {};

  return QString::fromLatin1(sodium_version_string());
}
// The captions keep the desktop's translate() context, spelled out at every
// one: lupdate only sees a literal.
auto BuildInfoFact::Caption() const -> QString {
  return QCoreApplication::translate("GpgFrontend::UI::BuildInfoTab", caption);
}

auto BuildInfoFacts() -> QList<BuildInfoFact> {
  return {
      {BuildInfoFactKind::kVERSION,
       QT_TRANSLATE_NOOP("GpgFrontend::UI::BuildInfoTab", "GpgFrontend:"),
       GetProjectVersion()},
      {BuildInfoFactKind::kQT,
       QT_TRANSLATE_NOOP("GpgFrontend::UI::BuildInfoTab", "Qt:"),
       GetProjectQtVersion()},
      {BuildInfoFactKind::kGPGME,
       QT_TRANSLATE_NOOP("GpgFrontend::UI::BuildInfoTab", "GPGME:"),
       GetProjectGpgMEVersion()},
      {BuildInfoFactKind::kASSUAN,
       QT_TRANSLATE_NOOP("GpgFrontend::UI::BuildInfoTab", "Assuan:"),
       GetProjectAssuanVersion()},
      {BuildInfoFactKind::kLIBARCHIVE,
       QT_TRANSLATE_NOOP("GpgFrontend::UI::BuildInfoTab", "Libarchive:"),
       GetProjectLibarchiveVersion()},
      {BuildInfoFactKind::kOPENSSL,
       QT_TRANSLATE_NOOP("GpgFrontend::UI::BuildInfoTab", "OpenSSL:"),
       GetProjectOpenSSLVersion()},
      {BuildInfoFactKind::kSODIUM,
       QT_TRANSLATE_NOOP("GpgFrontend::UI::BuildInfoTab", "Sodium:"),
       GetSodiumVersion()},
      {BuildInfoFactKind::kGIT_BRANCH,
       QT_TRANSLATE_NOOP("GpgFrontend::UI::BuildInfoTab", "Git Branch:"),
       GetProjectBuildGitBranchName()},
      {BuildInfoFactKind::kGIT_COMMIT,
       QT_TRANSLATE_NOOP("GpgFrontend::UI::BuildInfoTab", "Git Commit:"),
       GetProjectBuildGitCommitHash()},
      {BuildInfoFactKind::kBUILT_AT,
       QT_TRANSLATE_NOOP("GpgFrontend::UI::BuildInfoTab", "Built at:"),
       QLocale().toString(GetProjectBuildTimestamp())},
  };
}

auto BuildInfoText() -> QString {
  QStringList lines;
  for (const auto& fact : BuildInfoFacts()) {
    lines << QString::fromLatin1(fact.caption) + QLatin1Char(' ') + fact.value;
  }
  return lines.join(QLatin1Char('\n'));
}

};  // namespace GpgFrontend