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

#include "model/AboutInfo.h"

#include <QFile>
#include <QLocale>
#include <QSysInfo>

#include "core/utils/BuildInfoUtils.h"
#include "core/utils/RustUtils.h"
#include "shell/present/ProfileStatus.h"
#include "shell/present/ProjectLinks.h"

#ifdef Q_OS_ANDROID
#include <android/ndk-version.h>

#include <array>
#endif

namespace GpgFrontend::Mobile {

namespace {

/// One fact: which it is (never shown), its caption and its value.
struct Fact {
  QString id;
  QString label;
  QString value;
};

/// The facts with a value, as rows.
auto Rows(const QList<Fact>& facts) -> QVariantList {
  QVariantList rows;
  for (const auto& [id, label, value] : facts) {
    if (value.isEmpty()) continue;
    rows.append(QVariantMap{{QStringLiteral("id"), id},
                            {QStringLiteral("label"), label},
                            {QStringLiteral("value"), value}});
  }
  return rows;
}

/// Which build fact @p kind is, for a row's id.
auto FactId(BuildInfoFactKind kind) -> QString {
  switch (kind) {
    case BuildInfoFactKind::kVERSION:
      return QStringLiteral("version");
    case BuildInfoFactKind::kQT:
      return QStringLiteral("qt");
    case BuildInfoFactKind::kGPGME:
      return QStringLiteral("gpgme");
    case BuildInfoFactKind::kASSUAN:
      return QStringLiteral("assuan");
    case BuildInfoFactKind::kLIBARCHIVE:
      return QStringLiteral("libarchive");
    case BuildInfoFactKind::kOPENSSL:
      return QStringLiteral("openssl");
    case BuildInfoFactKind::kSODIUM:
      return QStringLiteral("sodium");
    case BuildInfoFactKind::kGIT_BRANCH:
      return QStringLiteral("git_branch");
    case BuildInfoFactKind::kGIT_COMMIT:
      return QStringLiteral("git_commit");
    case BuildInfoFactKind::kBUILT_AT:
      return QStringLiteral("built_at");
  }
  return {};
}

#ifdef Q_OS_ANDROID

/// "Android 9 (API 28)": the release an API level shipped with, as the
/// platform names them; the level alone past those known here.
auto AndroidRelease(int api) -> QString {
  struct Release {
    int api;
    const char* name;
  };
  static constexpr std::array<Release, 9> kReleases{{
      {28, "9"},
      {29, "10"},
      {30, "11"},
      {31, "12"},
      {32, "12L"},
      {33, "13"},
      {34, "14"},
      {35, "15"},
      {36, "16"},
  }};
  for (const auto& release : kReleases) {
    if (release.api == api) {
      return AboutInfo::tr("Android %1 (API %2)")
          .arg(QString::fromLatin1(release.name))
          .arg(api);
    }
  }
  return AboutInfo::tr("API %1").arg(api);
}

#endif

}  // namespace

auto AboutInfo::BuildTimeUtc(const QDateTime& when) -> QString {
  return when.toUTC().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss 'UTC'"));
}

AboutInfo::AboutInfo(QObject* parent) : QObject(parent) {}

auto AboutInfo::build() const -> QVariantList {
  // The desktop's list and captions (BuildInfoFacts), shown without the
  // colon the desktop's form puts after them.
  QVariantList rows;
  for (const auto& fact : BuildInfoFacts()) {
    if (fact.value.isEmpty()) continue;
    QVariantMap row{
        {QStringLiteral("id"), FactId(fact.kind)},
        {QStringLiteral("label"), CaptionWithoutColon(fact.Caption())},
        {QStringLiteral("value"), fact.value}};
    switch (fact.kind) {
      // The commit as git abbreviates it, beside its name like the others;
      // the whole of it is what is copied.
      case BuildInfoFactKind::kGIT_COMMIT:
        row.insert(QStringLiteral("full"), fact.value);
        row.insert(QStringLiteral("value"), fact.value.left(12));
        break;
      // Short and in UTC, the zone said: the desktop's long, local form takes
      // three lines here.
      case BuildInfoFactKind::kBUILT_AT:
        if (const auto built = GetProjectBuildTimestamp(); built.isValid()) {
          row.insert(QStringLiteral("value"), BuildTimeUtc(built));
        }
        break;
      default:
        break;
    }
    rows.append(row);
  }
  return rows;
}

auto AboutInfo::androidBuild() const -> QVariantList {
#ifdef Q_OS_ANDROID
  return Rows({
#ifdef GF_ANDROID_VERSION_CODE
      {QStringLiteral("version_code"), tr("Version code"),
       QString::number(GF_ANDROID_VERSION_CODE)},
#endif
      {QStringLiteral("processor"), tr("Processor"),
       QSysInfo::buildCpuArchitecture()},
#ifdef GF_ANDROID_MIN_SDK
      {QStringLiteral("min_sdk"), tr("Needs at least"),
       AndroidRelease(GF_ANDROID_MIN_SDK)},
#endif
#ifdef GF_ANDROID_TARGET_SDK
      {QStringLiteral("target_sdk"), tr("Made for"),
       AndroidRelease(GF_ANDROID_TARGET_SDK)},
#endif
      {QStringLiteral("ndk"), tr("NDK"),
       QStringLiteral("%1.%2.%3")
           .arg(__NDK_MAJOR__)
           .arg(__NDK_MINOR__)
           .arg(__NDK_BUILD__)},
      // The version alone: the full string names the toolchain's sources.
      {QStringLiteral("compiler"), tr("Compiler"),
       QStringLiteral("Clang %1.%2.%3")
           .arg(__clang_major__)
           .arg(__clang_minor__)
           .arg(__clang_patchlevel__)},
  });
#else
  return {};
#endif
}

auto AboutInfo::engine() const -> QVariantList {
  const auto info = RustEngineBuildInfo();
  const auto or_unknown = [](const QString& value) {
    return value.isEmpty() ? tr("Unknown") : value;
  };
  return Rows({
      {QStringLiteral("engine_version"), tr("Engine version"),
       or_unknown(info.engine_version)},
      {QStringLiteral("rust_compiler"), tr("Rust compiler"),
       or_unknown(info.rustc_version)},
      {QStringLiteral("target"), tr("Target"), info.target},
      {QStringLiteral("build_profile"), tr("Build profile"), info.profile},
  });
}

auto AboutInfo::engineDependencies() const -> QVariantList {
  // A crate is its own name.
  QList<Fact> facts;
  for (const auto& [name, version] : RustEngineBuildInfo().dependencies) {
    facts.append({name, name, version});
  }
  return Rows(facts);
}

auto AboutInfo::translators() const -> QString {
  QFile file(QStringLiteral(":/TRANSLATORS"));
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
  return QString::fromUtf8(file.readAll()).trimmed();
}

auto AboutInfo::links() const -> QVariantMap {
  return {
      {QStringLiteral("website"), Shell::kProjectWebsiteUrl.toString()},
      {QStringLiteral("websiteShown"), Shell::kProjectWebsiteShown.toString()},
      {QStringLiteral("docs"), Shell::kProjectDocsUrl.toString()},
      {QStringLiteral("contact"), Shell::kProjectContactUrl.toString()},
      {QStringLiteral("source"), Shell::kProjectSourceUrl.toString()},
      {QStringLiteral("sourceShown"), Shell::kProjectSourceShown.toString()},
      {QStringLiteral("issues"), Shell::kProjectIssuesUrl.toString()},
      {QStringLiteral("releases"), Shell::kProjectReleasesUrl.toString()},
      {QStringLiteral("email"), Shell::kProjectEmail.toString()},
      {QStringLiteral("copyright"), Shell::kProjectCopyright.toString()},
  };
}

}  // namespace GpgFrontend::Mobile
