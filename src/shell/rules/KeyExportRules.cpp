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

#include "shell/rules/KeyExportRules.h"

#include "core/function/KeyPackageOperator.h"
#include "core/utils/FilesystemUtils.h"
#include "plat/common/PlatformFs.h"

namespace GpgFrontend::Shell {

namespace {

/// "Name<email>(id)" in @p style, without its extension.
auto KeyFileStem(const QString& name, const QString& email, const QString& id,
                 FileNameStyle style) -> QString {
  // The angle brackets are part of the conventional "Name <email>" shape, so
  // they go in from the template rather than surviving inside a field; Windows
  // will not take them at all, hence the square brackets there. On Android a
  // document named with brackets or parentheses is created by the picker but
  // cannot be opened again through its content URI (Qt's content file engine
  // takes it for a missing file and fails to create it), so the export came
  // out empty: plain underscores there.
  QString stem;
  switch (style) {
    case FileNameStyle::kAndroid:
      stem = u"%1_%2_%3"_s;
      break;
    case FileNameStyle::kWindows:
      stem = u"%1[%2](%3)"_s;
      break;
    case FileNameStyle::kPosix:
      stem = u"%1<%2>(%3)"_s;
      break;
  }
  return stem.arg(SanitiseFileNameField(name, style),
                  SanitiseFileNameField(email, style),
                  SanitiseFileNameField(id, style));
}

}  // namespace

auto NativeFileNameStyle() -> FileNameStyle {
#if defined(Q_OS_ANDROID)
  return FileNameStyle::kAndroid;
#else
  return Platform::RefusesWindowsUnsafeNames() ? FileNameStyle::kWindows
                                               : FileNameStyle::kPosix;
#endif
}

auto CanExportSecret(const GpgAbstractKey* key, OpenPGPEngine engine) -> bool {
  if (key == nullptr || !key->IsPrivateKey()) return false;
  return engine == OpenPGPEngine::kGNUPG ||
         KeyPackageOperator::HasExportableSecret(*key);
}

auto SanitiseFileNameField(const QString& field, FileNameStyle style)
    -> QString {
  QString out;
  out.reserve(field.size());

  for (const auto c : field) {
    // What no filesystem takes, or none of the three templates can keep in
    // a field without breaking its shape. Android's names keep no brackets
    // or parentheses at all (see KeyFileStem()).
    if (c == '/' || c == '\\' || IsWindowsForbiddenFileNameCharacter(c) ||
        c.category() == QChar::Other_Control) {
      continue;
    }
    if (style == FileNameStyle::kAndroid &&
        (c == '(' || c == ')' || c == '[' || c == ']')) {
      continue;
    }
    out.append(c == ' ' ? QChar('_') : c);
  }
  return out.trimmed();
}

auto KeyExportOptionsFor(KeyExportKind kind) -> KeyExportOptions {
  switch (kind) {
    case KeyExportKind::kPublic:
      return {.secret = false, .shortest = false, .type = u"pub"_s};
    case KeyExportKind::kShortSecret:
      return {.secret = true, .shortest = true, .type = u"short_secret"_s};
    case KeyExportKind::kFullSecret:
      return {.secret = true, .shortest = false, .type = u"full_secret"_s};
  }
  return {};
}

auto ExportKeyFileName(const QString& name, const QString& email,
                       const QString& id, const QString& type) -> QString {
  return ExportKeyFileName(name, email, id, type, NativeFileNameStyle());
}

auto ExportKeyFileName(const QString& name, const QString& email,
                       const QString& id, const QString& type,
                       FileNameStyle style) -> QString {
  return KeyFileStem(name, email, id, style) + u"_"_s +
         SanitiseFileNameField(type, style) + u".asc"_s;
}

auto RevocationCertFileName(const QString& name, const QString& email,
                            const QString& id, FileNameStyle style) -> QString {
  return KeyFileStem(name, email, id, style) + u".rev"_s;
}

}  // namespace GpgFrontend::Shell
