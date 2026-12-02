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

#include "core/module/ModuleSetVerification.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>

#include "core/module/ModuleDescriptor.h"
#include "core/module/ModuleEntryBinding.h"
#include "core/module/ModuleManager.h"
#include "core/module/ModuleNamespace.h"
#include "core/module/ModuleTrustRoot.h"

namespace GpgFrontend::Module {

auto VerifyModuleNamespace(const ModuleEntryTrustPolicy& policy,
                           const QString& namespace_dir)
    -> ModuleNamespaceVerification {
  ModuleNamespaceVerification result;

  if (policy.origin != ModuleOrigin::kINTEGRATED) {
    result.reason =
        "only an integrated namespace can be verified here; external modules "
        "are judged by the Host, against the user's trust decisions";
    return result;
  }

  // Cleaned, so `dir/` names the same namespace as `dir`: fileName() of a
  // path with a trailing separator is empty, and the key check below would
  // refuse a correctly placed module for how its path was typed.
  const QFileInfo ns(
      QDir::cleanPath(QFileInfo(namespace_dir).absoluteFilePath()));
  const auto descriptor =
      ns.absoluteFilePath() + "/" + kModuleDescriptorFileName;
  if (!QFileInfo(descriptor).isFile()) {
    result.reason = "it holds no module.gfmodule";
    return result;
  }

  result.descriptor = VerifyModuleDescriptor(descriptor);
  if (!result.descriptor.ok) {
    result.reason = QString("its descriptor was refused: %1 (%2)")
                        .arg(result.descriptor.reason,
                             QString::fromUtf8(ModuleDescriptorStatusToString(
                                 result.descriptor.status)));
    return result;
  }

  const auto& manifest = result.descriptor.manifest;

  const auto expected_key = ModuleDirectoryKey(manifest.id);
  if (ns.fileName() != expected_key) {
    result.reason = QString("it declares \"%1\", whose namespace is \"%2\"")
                        .arg(manifest.id, expected_key);
    return result;
  }

  // Where the natives live is ModuleNamespace's to answer. On macOS a
  // namespace is split across Resources and Frameworks, and a hardcoded
  // "<ns>/native" finds nothing there -- which is how a bundle full of
  // correctly placed modules reports every one of them as missing.
  const ModuleNativeRoot native{ModuleNativeRootFor(descriptor)};
  result.entry = ResolveAndVerifyNativeEntry(manifest, native, policy);
  if (!result.entry.ok) {
    result.reason = QString("its entry native was refused: %1 (%2)")
                        .arg(result.entry.reason,
                             QString::fromUtf8(ModuleEntryStatusToString(
                                 result.entry.status)));
    return result;
  }

  // Compared canonically: the entry's path is resolved, the listing's is
  // not, and a namespace reached through a link listed its own entry native
  // as a stray helper.
  const QDir native_dir(native.path);
  const auto entry_canonical = QFileInfo(result.entry.path).canonicalFilePath();
  for (const auto& file : native_dir.entryInfoList(QDir::Files)) {
    if (file.absoluteFilePath() == result.entry.path ||
        (!entry_canonical.isEmpty() &&
         file.canonicalFilePath() == entry_canonical)) {
      continue;
    }
    result.helpers.append(file.absoluteFilePath());
  }

  result.ok = true;
  return result;
}

auto VerifyModuleSet(const ModuleEntryTrustPolicy& policy, const QString& root,
                     int expected_count) -> ModuleSetVerification {
  ModuleSetVerification result;

  const QDir dir(root);
  if (!dir.exists()) {
    result.problems.append({root, "this directory does not exist"});
    return result;
  }

  // Which namespace declared which id, so a duplicate can name both sides.
  for (const auto& ns :
       dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
    const auto descriptor =
        ns.absoluteFilePath() + "/" + kModuleDescriptorFileName;

    if (!QFileInfo(descriptor).isFile()) {
      // Not fatal on its own: a tree may legitimately hold something else.
      // It becomes fatal below only if it holds native libraries, which would
      // make it a module namespace with no descriptor to bind them.
      const QDir native(ModuleNativeRootFor(descriptor));
      if (native.exists() && !native.entryInfoList(QDir::Files).isEmpty()) {
        result.problems.append(
            {ns.fileName(),
             "it holds native libraries but no module.gfmodule, so nothing "
             "vouches for them"});
      } else {
        result.warnings.append(
            {ns.fileName(), "not a module namespace; it holds no descriptor"});
      }
      continue;
    }

    const auto checked = VerifyModuleNamespace(policy, ns.absoluteFilePath());
    if (!checked.ok) {
      result.problems.append({ns.fileName(), checked.reason});
      continue;
    }

    const auto& id = checked.descriptor.manifest.id;

    // Anything else in native/ is a private helper: legitimate, unlisted by
    // design, and the platform loader's business rather than the descriptor's.
    // A stale one left by a rename is worth saying out loud, and nothing more:
    // making it fatal would invent a requirement the format does not have.
    for (const auto& helper : checked.helpers) {
      const QFileInfo file(helper);
      result.warnings.append(
          {ns.fileName() + "/" + file.dir().dirName() + "/" + file.fileName(),
           "a private helper the descriptor does not bind; the platform "
           "loader resolves it, and nothing here vouches for it"});
    }

    // The namespace key is derived from the id, so two namespaces claiming
    // one id should not exist -- and if they do, the second must not
    // silently replace the first.
    if (const auto earlier = result.verified.constFind(id);
        earlier != result.verified.constEnd()) {
      result.problems.append(
          {ns.fileName(), QString("it declares \"%1\", which %2 declares too")
                              .arg(id, earlier.value())});
      continue;
    }

    const auto& entry = checked.entry;
    result.verified.insert(id, descriptor);
    result.entries.insert(ns.fileName(), entry.path);
  }

  if (expected_count >= 0 && result.verified.size() != expected_count) {
    result.problems.append(
        {root, QString("%1 modules verified, and %2 were expected")
                   .arg(result.verified.size())
                   .arg(expected_count)});
  }

  result.ok = result.problems.isEmpty();
  return result;
}

auto FindNativeModuleBinariesOutside(const QString& root,
                                     const QString& namespace_root)
    -> QStringList {
  QStringList found;

  const auto allowed = QFileInfo(namespace_root).canonicalFilePath();

  QDirIterator it(root, QDir::Files | QDir::NoDotAndDotDot,
                  QDirIterator::Subdirectories);
  while (it.hasNext()) {
    const QFileInfo info(it.next());

    // By name rather than by header: a module library that failed to link, or
    // was truncated by a staging step, is exactly as much of a leak as one
    // that would load.
    if (!IsModuleLibraryFileName(info.fileName())) continue;

    const auto path = info.canonicalFilePath();
    if (!allowed.isEmpty() && path.startsWith(allowed + "/")) continue;

    found.append(path);
  }

  found.sort();
  return found;
}

}  // namespace GpgFrontend::Module
