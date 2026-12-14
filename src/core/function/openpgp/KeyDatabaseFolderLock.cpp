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

#include "core/function/openpgp/KeyDatabaseFolderLock.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <map>
#include <mutex>

#include "plat/common/PlatformFs.h"

namespace GpgFrontend {

namespace {

/// As for ProfileLock: a lock a crashed process left behind is reclaimed once
/// its recorded pid is gone. A live holder keeps its lock past this age; the
/// platform lock under QLockFile says it is still held.
constexpr int kStaleLockTimeoutMs = 30000;

/// One marker per folder and process, however many contexts share it.
struct Marker {
  std::unique_ptr<QLockFile> lock;
  QString dir;

  ~Marker() {
    if (lock != nullptr) lock->unlock();
    // Left for the next process when another marker is still in it.
    QDir().rmdir(dir);
  }
};

struct Markers {
  std::mutex mutex;
  std::map<QString, std::weak_ptr<Marker>> held;
};

auto ProcessMarkers() -> Markers& {
  static Markers markers;
  return markers;
}

/// Made private to this user where the platform has owners and modes: the
/// temporary directory may be shared with other users.
auto PrepareRoot(const QString& root) -> bool {
  if (root.isEmpty()) return false;
  if (!Platform::OwnerOnlyPermissionsAreEnforced()) {
    return QDir().mkpath(root);
  }
  QString reason;
  if (Platform::ClaimPrivateDirectory(root, reason)) return true;
  LOG_W() << "cannot use the key database lock directory:" << root << reason;
  return false;
}

auto ResolveRoot(const QString& root) -> QString {
  if (!root.isEmpty()) return PrepareRoot(root) ? root : QString{};
  static const QString kDefault = [] {
    const auto root = KeyDatabaseFolderLock::DefaultRoot();
    return PrepareRoot(root) ? root : QString{};
  }();
  return kDefault;
}

auto NameFor(const QString& location) -> QString {
  return QString::fromLatin1(
      QCryptographicHash::hash(location.toUtf8(), QCryptographicHash::Sha256)
          .toHex()
          .left(32));
}

auto GateFor(const QString& location, const QString& root)
    -> std::unique_ptr<QLockFile> {
  auto gate =
      std::make_unique<QLockFile>(root + "/" + NameFor(location) + ".lock");
  gate->setStaleLockTime(kStaleLockTimeoutMs);
  return gate;
}

auto OwnMarkerName() -> QString {
  return QString::number(QCoreApplication::applicationPid()) + ".lock";
}

/// Whether a process other than this one holds a marker for the folder. A
/// marker nobody holds any more is cleared on the way.
auto OpenElsewhere(const QString& markers_dir) -> bool {
  const auto own = OwnMarkerName();
  const auto names =
      QDir(markers_dir).entryList({"*.lock"}, QDir::Files | QDir::Hidden);
  for (const auto& name : names) {
    if (name == own) continue;
    QLockFile probe(markers_dir + "/" + name);
    probe.setStaleLockTime(kStaleLockTimeoutMs);
    if (probe.tryLock(0)) {
      probe.unlock();
      continue;
    }
    // Held, or unreadable: either way not provably free.
    return true;
  }
  return false;
}

}  // namespace

auto KeyDatabaseFolderLock::DefaultRoot() -> QString {
  // The XDG runtime directory where there is one: per user, private and
  // cleared at logout. Elsewhere the temporary directory, which is per user on
  // Windows and macOS; not QStandardPaths' RuntimeLocation, which off XDG is a
  // folder the user sees. The user id keeps users apart in a shared /tmp.
  auto base = qEnvironmentVariable("XDG_RUNTIME_DIR");
  if (base.isEmpty()) base = QDir::tempPath();
  if (base.isEmpty()) return {};
  return base + "/gpgfrontend-keydb-locks-" +
         QString::number(Platform::EffectiveUserId());
}

auto KeyDatabaseFolderLock::MarkersDirFor(const QString& location,
                                          const QString& root) -> QString {
  return root + "/" + NameFor(location) + ".open";
}

auto KeyDatabaseFolderLock::MarkInUse(const QString& location,
                                      std::shared_ptr<void>& marker,
                                      const QString& root, int wait_ms)
    -> bool {
  marker.reset();
  const auto dir = ResolveRoot(root);
  if (dir.isEmpty() || location.isEmpty()) return true;

  auto& markers = ProcessMarkers();
  std::lock_guard<std::mutex> const guard(markers.mutex);
  const auto key = dir + "\n" + location;
  if (auto held = markers.held[key].lock()) {
    marker = held;
    return true;
  }

  // Across the marker's creation only: a deletion elsewhere either finished
  // before, or sees the marker and refuses.
  auto gate = GateFor(location, dir);
  if (!gate->tryLock(wait_ms)) {
    if (gate->error() == QLockFile::LockFailedError) return false;
    LOG_W() << "cannot take the key database folder gate for" << location;
    return true;
  }

  auto created = std::make_shared<Marker>();
  created->dir = MarkersDirFor(location, dir);
  created->lock =
      std::make_unique<QLockFile>(created->dir + "/" + OwnMarkerName());
  created->lock->setStaleLockTime(kStaleLockTimeoutMs);
  if (!QDir().mkpath(created->dir) || !created->lock->tryLock(0)) {
    LOG_W() << "cannot mark the key database folder open:" << location;
    created->lock.reset();
    return true;
  }

  markers.held[key] = created;
  marker = created;
  return true;
}

auto KeyDatabaseFolderLock::HoldForDeletion(const QString& location,
                                            const QString& root)
    -> KeyDatabaseFolderDeletionLock {
  KeyDatabaseFolderDeletionLock result;
  const auto dir = ResolveRoot(root);
  if (dir.isEmpty() || location.isEmpty()) return result;

  auto gate = GateFor(location, dir);
  if (!gate->tryLock(0)) {
    if (gate->error() != QLockFile::LockFailedError) return result;
    result.status = KeyDatabaseFolderLockStatus::kBUSY;
    return result;
  }
  if (OpenElsewhere(MarkersDirFor(location, dir))) {
    result.status = KeyDatabaseFolderLockStatus::kBUSY;
    return result;
  }

  result.status = KeyDatabaseFolderLockStatus::kHELD;
  result.gate = std::move(gate);
  return result;
}

}  // namespace GpgFrontend
