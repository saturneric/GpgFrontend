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

#include "GFKeyDatabase.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QThread>
#include <optional>

#include "core/utils/MemoryUtils.h"
#include "plat/common/PlatformFs.h"

namespace GpgFrontend {

static constexpr int kCurrentSchemaVersion = 6;

/// The oldest schema whose code still reads and writes a database of
/// kCurrentSchemaVersion correctly. Kept in the database under
/// kMinReaderSchemaName, so an older release that finds a newer database can
/// tell whether it may open it. Whoever bumps the schema sets this: leave it
/// for a change older code tolerates (v4 only widened subkey_metadata's
/// primary key, v5 only added key_metadata.primary_has_secret and v6 the two
/// card_serial columns, which older code leaves at their defaults), raise it
/// to the new version for one it does not.
static constexpr int kMinReaderSchemaVersion = 3;
static constexpr auto kMinReaderSchemaName = "min_reader_schema";

namespace {

/// Whether a database at @p version, naming @p min_reader as the oldest
/// schema that may read it, can be opened by this release.
auto IsReadableSchema(int version, const QString& min_reader) -> bool {
  if (version <= kCurrentSchemaVersion) return true;
  bool ok = false;
  const auto floor = min_reader.toInt(&ok);
  return ok && floor > 0 && floor <= kCurrentSchemaVersion;
}

auto PrimaryKeyAsSubKey(const GFKeyMetadata& meta) -> GFSubKeyMetadata {
  GFSubKeyMetadata sub;
  sub.marked = false;
  sub.fpr = meta.fpr;
  sub.key_id = meta.key_id;
  sub.algo = meta.algo;
  sub.created_at = meta.created_at;
  sub.expires_at = meta.expires_at;
  sub.is_card_key = !meta.card_serial.isEmpty();
  sub.card_serial = meta.card_serial;
  sub.has_secret =
      meta.has_secret && (meta.primary_has_secret || sub.is_card_key);
  sub.can_sign = meta.can_sign;
  sub.can_encrypt = meta.can_encrypt;
  sub.can_auth = meta.can_auth;
  sub.can_certify = meta.can_certify;
  sub.key_length = meta.key_length;
  // The key's own revocation and disabling are its primary key's: GnuPG
  // lists the primary as the first subkey with both, and a revoked key's
  // primary must not read as usable. (is_revoked is the primary key's own
  // revocation, not that of its User IDs.)
  sub.is_revoked = meta.is_revoked;
  sub.is_disabled = meta.is_disabled;
  return sub;
}

/// The key_metadata columns ReadKeyMetadataRow() reads, in its order.
constexpr auto kKeyMetadataColumns =
    "fpr, key_id, algo, created_at, has_secret, is_revoked, is_disabled, "
    "key_length, can_sign, can_encrypt, can_auth, can_certify, update_time, "
    "key_ver, expires_at, primary_has_secret, card_serial";

/// The primary key's own columns of the current row of @p query, selected
/// as kKeyMetadataColumns; user IDs and subkeys are loaded separately.
auto ReadKeyMetadataRow(const QSqlQuery& query) -> GFKeyMetadata {
  GFKeyMetadata meta;
  meta.fpr = query.value(0).toString();
  meta.key_id = query.value(1).toString();
  meta.algo = query.value(2).toInt();
  meta.created_at = query.value(3).toLongLong();
  meta.has_secret = query.value(4).toBool();
  meta.is_revoked = query.value(5).toBool();
  meta.is_disabled = query.value(6).toBool();
  meta.key_length = static_cast<unsigned int>(query.value(7).toUInt());
  meta.can_sign = query.value(8).toBool();
  meta.can_encrypt = query.value(9).toBool();
  meta.can_auth = query.value(10).toBool();
  meta.can_certify = query.value(11).toBool();
  meta.update_time =
      QDateTime::fromString(query.value(12).toString(), Qt::ISODate)
          .toSecsSinceEpoch();
  meta.key_ver = query.value(13).toInt();
  meta.expires_at = query.value(14).toLongLong();
  meta.primary_has_secret = query.value(15).toBool();
  meta.card_serial = query.value(16).toString();
  return meta;
}

/// The bytes of a key block column, read without a detour through QString.
/// The secret block is the secret key, so the buffer the driver handed out
/// is wiped once copied into secure memory; a QString copy of it never was.
auto TakeBlockColumn(const QSqlQuery& query, int column) -> GFBuffer {
  const auto value = query.value(column);
  if (value.isNull()) return {};
  auto bytes = value.toByteArray();
  GFBuffer out(bytes);
  // Wiped in place: shared with the query's own copy, which is wiped too.
  SecureWipeMemory(const_cast<char*>(bytes.constData()),
                   static_cast<size_t>(bytes.size()));
  // A TEXT row (written by an older release) arrives as a QString, which
  // toByteArray() only converted. Its characters are shared with the query's
  // copy in the same way and are wiped where they lie.
  if (value.typeId() == QMetaType::QString) {
    const auto text = value.toString();
    SecureWipeMemory(const_cast<QChar*>(text.constData()),
                     static_cast<size_t>(text.size()) * sizeof(QChar));
  }
  return out;
}
}  // namespace

GFKeyDatabase::~GFKeyDatabase() {
  // Closed and removed by the thread that opened it.
  run_on_owner([this]() {
    if (db_.isOpen()) {
      db_.close();
    }

    if (!connection_name_.isEmpty()) {
      const auto conn_name = connection_name_;
      db_ = QSqlDatabase();
      QSqlDatabase::removeDatabase(conn_name);
      connection_name_.clear();
    }
  });

  if (owner_ != nullptr) {
    owner_->quit();
    owner_->wait();
    delete owner_anchor_;
    owner_anchor_ = nullptr;
  }
}

auto GFKeyDatabase::on_owner_thread() const -> bool {
  return owner_ == nullptr || QThread::currentThread() == owner_.get();
}

template <typename F>
auto GFKeyDatabase::run_on_owner(F&& work) -> std::invoke_result_t<F> {
  using R = std::invoke_result_t<F>;
  if (on_owner_thread()) return work();

  if constexpr (std::is_void_v<R>) {
    QMetaObject::invokeMethod(owner_anchor_, std::forward<F>(work),
                              Qt::BlockingQueuedConnection);
  } else {
    R result{};
    QMetaObject::invokeMethod(
        owner_anchor_, [&result, &work]() { result = work(); },
        Qt::BlockingQueuedConnection);
    return result;
  }
}

auto GFKeyDatabase::RunExclusive(const std::function<bool()>& unit) -> bool {
  return run_on_owner([&unit]() { return unit(); });
}

auto GFKeyDatabase::connect_db(const QString& path) -> bool {
  if (!connection_name_.isEmpty()) {
    LOG_W() << "database connection already initialized:" << connection_name_;
    return db_.isOpen();
  }

  connection_name_ =
      QString("GFKeyDB_%1")
          .arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
  db_ = QSqlDatabase::addDatabase("QSQLITE", connection_name_);
  db_.setDatabaseName(path);

  if (!db_.open()) {
    LOG_E() << "cannot open key database at path: " << path;
    return false;
  }

  return true;
}

auto GFKeyDatabase::GetMetadataList() -> QList<GFKeyMetadata> {
  if (!on_owner_thread()) {
    return run_on_owner([this]() { return GetMetadataList(); });
  }
  QList<GFKeyMetadata> list;
  QSqlQuery query(db_);

  if (query.exec(
          QString("SELECT %1 FROM key_metadata").arg(kKeyMetadataColumns))) {
    while (query.next()) {
      auto meta = ReadKeyMetadataRow(query);

      // Load user IDs for this primary key
      meta.user_ids = load_user_ids_for_parent(meta.fpr);

      // Load subkeys for this primary key
      meta.subkeys = load_subkeys_for_parent(meta.fpr);

      // In gnupg keyring, the primary key is also represented as the first
      // subkey, so we need to add it to the subkeys list when returning the
      // metadata
      meta.subkeys.prepend(PrimaryKeyAsSubKey(meta));

      list.append(meta);
    }
  } else {
    LOG_E() << "failed to execute GetMetadataList query: "
            << query.lastError().text();
  }

  return list;
}

auto GFKeyDatabase::GetKeyBlocks(const QString& identifier)
    -> std::optional<GFKeyBlocks> {
  if (!on_owner_thread()) {
    return run_on_owner([&]() { return GetKeyBlocks(identifier); });
  }
  QString real_primary_fpr = ResolvePrimaryFpr(identifier);

  if (real_primary_fpr.isEmpty()) {
    return std::nullopt;
  }

  QSqlQuery query(db_);
  query.prepare(
      "SELECT public_key, secret_key FROM key_blocks WHERE fpr = :fpr");
  query.bindValue(":fpr", real_primary_fpr);

  if (query.exec() && query.next()) {
    GFKeyBlocks blocks;
    blocks.public_key = TakeBlockColumn(query, 0);
    blocks.secret_key = TakeBlockColumn(query, 1);
    return blocks;
  }

  return std::nullopt;
}

auto GFKeyDatabase::GetKeyByIdentifier(const QString& identifier)
    -> std::optional<GFKey> {
  if (!on_owner_thread()) {
    return run_on_owner([&]() { return GetKeyByIdentifier(identifier); });
  }
  QString real_primary_fpr = ResolvePrimaryFpr(identifier);
  if (real_primary_fpr.isEmpty()) {
    return std::nullopt;
  }

  auto meta = GetKeyMetadata(real_primary_fpr);
  if (!meta) {
    return std::nullopt;
  }

  auto blocks = GetKeyBlocks(real_primary_fpr);
  if (!blocks) {
    return std::nullopt;
  }

  return GFKey{.metadata = *meta, .blocks = *blocks};
}

auto GFKeyDatabase::GetKeyByPrimaryFpr(const QString& fpr)
    -> std::optional<GFKey> {
  if (!on_owner_thread()) {
    return run_on_owner([&]() { return GetKeyByPrimaryFpr(fpr); });
  }
  QSqlQuery query(db_);
  query.prepare("SELECT fpr FROM key_metadata WHERE fpr = :fpr");
  query.bindValue(":fpr", fpr.trimmed().toUpper());
  if (!query.exec() || !query.next()) return std::nullopt;

  // Resolved to itself: an exact primary fingerprint comes first.
  return GetKeyByIdentifier(query.value(0).toString());
}

auto GFKeyDatabase::Init(const QString& path) -> bool {
  if (owner_ == nullptr) {
    owner_ = std::make_unique<QThread>();
    owner_->setObjectName(u"GFKeyDatabase"_s);
    owner_anchor_ = new QObject();
    owner_anchor_->moveToThread(owner_.get());
    owner_->start();
  }
  if (!on_owner_thread()) {
    return run_on_owner([this, path]() { return Init(path); });
  }

  QFileInfo db_home_info(path);
  if (!db_home_info.exists()) {
    LOG_E() << "key database home does not exist at path: " << path;
    return false;
  }

  // target database file is under the created directory
  QFileInfo key_db_file_info(path + "/gf_keydb.sqlite");

  if (!connect_db(key_db_file_info.absoluteFilePath())) {
    LOG_E() << "failed to connect to key database at path: "
            << key_db_file_info.absoluteFilePath();
    return false;
  }

  if (!enable_pragmas()) {
    LOG_E() << "failed to enable pragmas for key database at path: "
            << key_db_file_info.absoluteFilePath();
    return false;
  }

  if (!ensure_schema()) {
    LOG_E() << "failed to ensure schema for key database at path: "
            << key_db_file_info.absoluteFilePath();
    return false;
  }

  // The database stores key material (including secret keys) in plaintext, so
  // restrict it to the current user via OS permissions by default.
  secure_storage_permissions(db_home_info.absoluteFilePath(),
                             key_db_file_info.absoluteFilePath());

  return true;
}

void GFKeyDatabase::secure_storage_permissions(const QString& db_dir,
                                               const QString& db_file) {
  // Mode bits only keep other accounts out on POSIX. On Windows Qt maps them
  // onto the read-only attribute, and the ACL the folder inherits (the
  // user's profile) decides who can read the database.
  if (!Platform::OwnerOnlyPermissionsAreEnforced()) return;

  // Restrict the storage directory to the owner only (0700) so other local
  // users cannot traverse into it to reach the key material.
  if (!QFile::setPermissions(db_dir, QFileDevice::ReadOwner |
                                         QFileDevice::WriteOwner |
                                         QFileDevice::ExeOwner)) {
    LOG_W() << "failed to restrict permissions on key database directory:"
            << db_dir;
  }

  // Restrict the database file and its WAL/SHM sidecars to the owner only
  // (0600). The sidecars are created lazily, so only touch the ones present.
  const QStringList db_files = {db_file, db_file + "-wal", db_file + "-shm"};
  for (const auto& f : db_files) {
    if (!QFileInfo::exists(f)) continue;
    if (!QFile::setPermissions(
            f, QFileDevice::ReadOwner | QFileDevice::WriteOwner)) {
      LOG_W() << "failed to restrict permissions on key database file:" << f;
    }
  }
}

auto GFKeyDatabase::SaveKey(const GFKeyMetadata& meta,
                            const GFKeyBlocks& blocks, bool update_ts) -> bool {
  if (!on_owner_thread()) {
    return run_on_owner([&]() { return SaveKey(meta, blocks, update_ts); });
  }
  if (!db_.transaction()) {
    return false;
  }

  QSqlQuery query(db_);

  // 1. Save Primary Key Metadata
  query.prepare(R"(
    INSERT OR REPLACE INTO key_metadata
    (fpr, key_id, algo, key_ver, created_at, expires_at, has_secret, primary_has_secret, card_serial, is_revoked, is_disabled, key_length, can_sign, can_encrypt, can_auth, can_certify, update_time)
    VALUES (:fpr, :key_id, :algo, :key_ver, :created_at, :expires_at, :has_secret, :primary_has_secret, :card_serial, :is_revoked, :is_disabled, :key_length, :can_sign, :can_encrypt, :can_auth, :can_certify, :update_time)
  )");
  query.bindValue(":fpr", meta.fpr.toUpper());
  query.bindValue(":key_id", meta.key_id.toUpper());
  query.bindValue(":algo", meta.algo);
  query.bindValue(":key_ver", meta.key_ver);
  query.bindValue(":created_at", meta.created_at);
  query.bindValue(":expires_at", meta.expires_at);
  query.bindValue(":has_secret", meta.has_secret ? 1 : 0);
  query.bindValue(":primary_has_secret", meta.primary_has_secret ? 1 : 0);
  query.bindValue(":card_serial", meta.card_serial);
  query.bindValue(":is_revoked", meta.is_revoked ? 1 : 0);
  query.bindValue(":is_disabled", meta.is_disabled ? 1 : 0);
  query.bindValue(":key_length", meta.key_length);
  query.bindValue(":can_sign", meta.can_sign ? 1 : 0);
  query.bindValue(":can_encrypt", meta.can_encrypt ? 1 : 0);
  query.bindValue(":can_auth", meta.can_auth ? 1 : 0);
  query.bindValue(":can_certify", meta.can_certify ? 1 : 0);
  query.bindValue(":update_time",
                  update_ts
                      ? QDateTime::currentDateTimeUtc().toString(Qt::ISODate)
                      : QDateTime::fromSecsSinceEpoch(meta.update_time)
                            .toString(Qt::ISODate));

  if (!query.exec()) {
    LOG_E() << "SaveKey meta error: " << query.lastError().text();
    db_.rollback();
    return false;
  }

  // 2. Save User IDs
  QSqlQuery uid_del_query(db_);
  uid_del_query.prepare("DELETE FROM user_ids WHERE fpr = :fpr");
  uid_del_query.bindValue(":fpr", meta.fpr.toUpper());
  uid_del_query.exec();

  // A User ID is kept as the key spells it: assembled from its parsed parts,
  // two that differ only in spacing became one, and the UNIQUE constraint
  // then refused the whole key. The same text listed twice is kept once.
  QSqlQuery uid_insert_query(db_);
  uid_insert_query.prepare(R"(
    INSERT OR IGNORE INTO user_ids (fpr, user_id, is_primary, is_revoked) VALUES (:fpr, :user_id, :is_primary, :is_revoked)
  )");

  for (const auto& uid : meta.user_ids) {
    uid_insert_query.bindValue(":fpr", meta.fpr.toUpper());
    uid_insert_query.bindValue(":user_id",
                               uid.raw.isEmpty() ? uid.ToString() : uid.raw);
    uid_insert_query.bindValue(":is_primary", uid.is_primary ? 1 : 0);
    uid_insert_query.bindValue(":is_revoked", uid.is_revoked ? 1 : 0);
    if (!uid_insert_query.exec()) {
      LOG_E() << "SaveKey user_id error: "
              << uid_insert_query.lastError().text();
      db_.rollback();
      return false;
    }
  }

  // 2. Save Subkeys
  QSqlQuery s_key_del_query(db_);
  s_key_del_query.prepare(
      "DELETE FROM subkey_metadata WHERE parent_fpr = :parent_fpr");
  s_key_del_query.bindValue(":parent_fpr", meta.fpr.toUpper());
  s_key_del_query.exec();

  query.prepare(R"(
    INSERT INTO subkey_metadata
    (fpr, parent_fpr, key_id, algo, key_ver, created_at, expires_at, has_secret, card_serial, key_length, can_sign, can_encrypt, can_auth, can_certify, is_revoked)
    VALUES (:fpr, :parent_fpr, :key_id, :algo, :key_ver, :created_at, :expires_at, :has_secret, :card_serial, :key_length, :can_sign, :can_encrypt, :can_auth, :can_certify, :is_revoked)
  )");

  for (const auto& sub : meta.subkeys) {
    if (sub.fpr == meta.fpr) {
      LOG_W() << "subkey fpr is same as primary key fpr: " << sub.fpr
              << ", skipping to save this subkey";
      continue;
    }

    query.bindValue(":fpr", sub.fpr.toUpper());
    query.bindValue(":parent_fpr", meta.fpr.toUpper());
    query.bindValue(":key_id", sub.key_id.toUpper());
    query.bindValue(":algo", sub.algo);
    query.bindValue(":key_ver", sub.key_ver);
    query.bindValue(":created_at", sub.created_at);
    query.bindValue(":expires_at", sub.expires_at);
    query.bindValue(":has_secret", sub.has_secret ? 1 : 0);
    query.bindValue(":card_serial", sub.card_serial);
    query.bindValue(":can_sign", sub.can_sign ? 1 : 0);
    query.bindValue(":can_encrypt", sub.can_encrypt ? 1 : 0);
    query.bindValue(":can_auth", sub.can_auth ? 1 : 0);
    query.bindValue(":can_certify", sub.can_certify ? 1 : 0);
    query.bindValue(":key_length", sub.key_length);
    query.bindValue(":is_revoked", sub.is_revoked ? 1 : 0);

    if (!query.exec()) {
      LOG_E() << "SaveKey subkey error: " << query.lastError().text();
      db_.rollback();
      return false;
    }
  }

  // 3. Save Key Blocks
  query.prepare(R"(
    INSERT OR REPLACE INTO key_blocks (fpr, public_key, secret_key)
    VALUES (:fpr, :public_key, :secret_key)
  )");
  query.bindValue(":fpr", meta.fpr.toUpper());
  query.bindValue(":public_key", blocks.public_key.ConvertToQString());
  // As bytes, never as a QString that is freed unwiped; wiped once written.
  // An armored block is ASCII, so a reader taking it as text sees the same.
  auto secret_bytes = blocks.secret_key.Empty()
                          ? QByteArray()
                          : blocks.secret_key.ConvertToQByteArray();
  query.bindValue(":secret_key", secret_bytes);

  const bool blocks_saved = query.exec();
  if (!blocks_saved) {
    LOG_E() << "SaveKey blocks error: " << query.lastError().text();
  }
  query.finish();
  query.bindValue(":secret_key", QVariant());
  SecureWipeMemory(const_cast<char*>(secret_bytes.constData()),
                   static_cast<size_t>(secret_bytes.size()));
  if (!blocks_saved) {
    db_.rollback();
    return false;
  }

  return db_.commit();
}

auto GFKeyDatabase::GetKeyMetadata(const QString& identifier)
    -> std::optional<GFKeyMetadata> {
  if (!on_owner_thread()) {
    return run_on_owner([&]() { return GetKeyMetadata(identifier); });
  }
  // 1. Use the magic resolver to find the true primary fingerprint
  QString real_primary_fpr = ResolvePrimaryFpr(identifier);

  if (real_primary_fpr.isEmpty()) {
    // Key doesn't exist in our database at all
    return std::nullopt;
  }

  // 2. Now securely query the primary key table using the guaranteed primary
  // FPR
  QSqlQuery query(db_);
  query.prepare(QString("SELECT %1 FROM key_metadata WHERE fpr = :fpr")
                    .arg(kKeyMetadataColumns));
  // Bind the resolved fingerprint, not the original identifier!
  query.bindValue(":fpr", real_primary_fpr);

  if (query.exec() && query.next()) {
    auto meta = ReadKeyMetadataRow(query);

    // Load user IDs
    meta.user_ids = load_user_ids_for_parent(meta.fpr);

    // Load subkeys
    meta.subkeys = load_subkeys_for_parent(meta.fpr);

    // In gnupg keyring, the primary key is also represented as the first
    // subkey, so we need to add it to the subkeys list when returning the
    // metadata
    meta.subkeys.prepend(PrimaryKeyAsSubKey(meta));

    return meta;
  }
  return {};
}

auto GFKeyDatabase::create_schema_latest() -> bool {
  QSqlQuery query(db_);

  // 1. Primary key metadata table with new capability fields
  const QString create_metadata_table = R"(
    CREATE TABLE IF NOT EXISTS key_metadata (
      fpr TEXT PRIMARY KEY COLLATE NOCASE,
      key_id TEXT NOT NULL COLLATE NOCASE,
      algo INTEGER,
      key_ver INTEGER NOT NULL DEFAULT 0,
      key_length INTEGER DEFAULT 0,
      created_at INTEGER,
      expires_at INTEGER DEFAULT 0,
      has_secret INTEGER DEFAULT 0,
      primary_has_secret INTEGER DEFAULT 1,
      card_serial TEXT DEFAULT '',
      is_revoked INTEGER DEFAULT 0,
      is_disabled INTEGER DEFAULT 0,
      can_sign INTEGER DEFAULT 0,
      can_encrypt INTEGER DEFAULT 0,
      can_auth INTEGER DEFAULT 0,
      can_certify INTEGER DEFAULT 0,
      update_time DATETIME DEFAULT(datetime('subsec'))
    )
  )";

  // 2. Subkey metadata table (Linked to primary key via parent_fpr)
  const QString create_subkey_table = R"(
    CREATE TABLE IF NOT EXISTS subkey_metadata (
      fpr TEXT NOT NULL COLLATE NOCASE,
      parent_fpr TEXT NOT NULL COLLATE NOCASE,
      key_id TEXT NOT NULL COLLATE NOCASE,
      algo INTEGER,
      key_ver INTEGER NOT NULL DEFAULT 0,
      created_at INTEGER,
      expires_at INTEGER DEFAULT 0,
      key_length INTEGER DEFAULT 0,
      has_secret INTEGER DEFAULT 0,
      card_serial TEXT DEFAULT '',
      is_revoked INTEGER DEFAULT 0,
      can_sign INTEGER DEFAULT 0,
      can_encrypt INTEGER DEFAULT 0,
      can_auth INTEGER DEFAULT 0,
      can_certify INTEGER DEFAULT 0,
      PRIMARY KEY(parent_fpr, fpr),
      FOREIGN KEY(parent_fpr) REFERENCES key_metadata(fpr) ON DELETE CASCADE
    )
  )";

  // 3. Key blocks table
  const QString create_blocks_table = R"(
    CREATE TABLE IF NOT EXISTS key_blocks (
      fpr TEXT PRIMARY KEY COLLATE NOCASE,
      public_key TEXT NOT NULL,
      secret_key TEXT,
      FOREIGN KEY(fpr) REFERENCES key_metadata(fpr) ON DELETE CASCADE
    )
  )";

  // 4. User IDs table (Linked to primary key via fpr)
  const QString create_user_ids_table = R"(
    CREATE TABLE IF NOT EXISTS user_ids (
      fpr TEXT NOT NULL COLLATE NOCASE,
      user_id TEXT NOT NULL,
      is_primary INTEGER DEFAULT 0,
      is_revoked INTEGER DEFAULT 0,
      FOREIGN KEY(fpr) REFERENCES key_metadata(fpr) ON DELETE CASCADE,
      UNIQUE(fpr, user_id)
    )
  )";

  if (!query.exec(create_metadata_table)) {
    LOG_E() << "Failed to create key_metadata table: "
            << query.lastError().text();
    return false;
  }

  if (!query.exec(create_subkey_table)) {
    LOG_E() << "Failed to create subkey_metadata table: "
            << query.lastError().text();
    return false;
  }

  if (!query.exec(create_blocks_table)) {
    LOG_E() << "Failed to create key_blocks table: "
            << query.lastError().text();
    return false;
  }

  if (!query.exec(create_user_ids_table)) {
    LOG_E() << "Failed to create user_ids table: " << query.lastError().text();
    return false;
  }

  return true;
}

auto GFKeyDatabase::load_subkeys_for_parent(const QString& parent_fpr)
    -> QList<GFSubKeyMetadata> {
  QList<GFSubKeyMetadata> subkeys;
  QSqlQuery query(db_);
  query.prepare(R"(
    SELECT fpr, key_id, algo, created_at, has_secret, is_revoked, key_length, can_sign, can_encrypt, can_auth, can_certify, key_ver, expires_at, card_serial
    FROM subkey_metadata WHERE parent_fpr = :parent_fpr
  )");
  query.bindValue(":parent_fpr", parent_fpr);

  if (query.exec()) {
    while (query.next()) {
      GFSubKeyMetadata sub;
      sub.marked = false;
      sub.fpr = query.value(0).toString();
      sub.key_id = query.value(1).toString();
      sub.algo = query.value(2).toInt();
      sub.created_at = query.value(3).toLongLong();
      sub.has_secret = query.value(4).toBool();
      sub.is_revoked = query.value(5).toBool();
      sub.key_length = static_cast<unsigned int>(query.value(6).toUInt());
      sub.can_sign = query.value(7).toBool();
      sub.can_encrypt = query.value(8).toBool();
      sub.can_auth = query.value(9).toBool();
      sub.can_certify = query.value(10).toBool();
      sub.key_ver = query.value(11).toInt();
      sub.expires_at = query.value(12).toLongLong();
      sub.card_serial = query.value(13).toString();
      sub.is_card_key = !sub.card_serial.isEmpty();
      subkeys.append(sub);
    }
  }
  return subkeys;
}

auto GFKeyDatabase::DeleteKey(const QString& fpr) -> bool {
  if (!on_owner_thread()) {
    return run_on_owner([&]() { return DeleteKey(fpr); });
  }
  auto primary_fpr = ResolvePrimaryFpr(fpr);
  if (primary_fpr.isEmpty()) {
    LOG_W() << "Attempted to delete non-existent key with identifier: " << fpr;
    return false;
  }

  QSqlQuery query(db_);
  query.prepare("DELETE FROM key_metadata WHERE fpr = :fpr");
  query.bindValue(":fpr", primary_fpr);

  return query.exec();
}

auto GFKeyDatabase::ResolvePrimaryFpr(const QString& identifier) -> QString {
  if (!on_owner_thread()) {
    return run_on_owner([&]() { return ResolvePrimaryFpr(identifier); });
  }
  // 1. Clean up the identifier (remove spaces and force uppercase)
  QString clean_id = identifier.simplified();
  clean_id.remove(' ');
  clean_id = clean_id.toUpper();

  if (clean_id.isEmpty()) {
    return {};
  }

  QSqlQuery query(db_);

  // 2. First, check if it's already a Primary Key: by its fingerprint, which
  // is exact, then by its key ID. A key ID anyone can collide with names
  // the certificate holding a secret first, then the oldest; without an
  // order, whichever row came first answered, an attacker's key as likely as
  // the user's own.
  query.prepare("SELECT fpr FROM key_metadata WHERE fpr = :id");
  query.bindValue(":id", clean_id);
  if (query.exec() && query.next()) {
    return query.value(0).toString();  // Return itself
  }

  query.prepare(
      "SELECT fpr FROM key_metadata WHERE key_id = :id "
      "ORDER BY has_secret DESC, created_at ASC, fpr ASC");
  query.bindValue(":id", clean_id);
  if (query.exec() && query.next()) {
    return query.value(0).toString();
  }

  // 3. If not found, check if it's a Subkey. If yes, return its parent's FPR.
  // Several certificates may carry one subkey. The one holding a secret key
  // is the one a lookup by that subkey (a recipient ID, say) is after.
  query.prepare(
      "SELECT s.parent_fpr FROM subkey_metadata s "
      "LEFT JOIN key_metadata k ON k.fpr = s.parent_fpr "
      "WHERE s.fpr = :id OR s.key_id = :id "
      "ORDER BY k.has_secret DESC, s.parent_fpr");
  query.bindValue(":id", clean_id);
  if (query.exec() && query.next()) {
    return query.value(0).toString();  // Return the parent primary fingerprint
  }

  // 4. Not found anywhere
  return {};
}
auto GFKeyDatabase::GetSchemaVersion() -> int {
  if (!on_owner_thread()) {
    return run_on_owner([this]() { return GetSchemaVersion(); });
  }
  QSqlQuery query(db_);
  if (!query.exec("PRAGMA user_version;")) {
    LOG_E() << "failed to read PRAGMA user_version:"
            << query.lastError().text();
    return -1;
  }

  if (!query.next()) {
    LOG_E() << "PRAGMA user_version returned no rows";
    return -1;
  }

  return query.value(0).toInt();
}
auto GFKeyDatabase::DisableKey(const QString& fpr) -> bool {
  if (!on_owner_thread()) {
    return run_on_owner([&]() { return DisableKey(fpr); });
  }
  auto real_primary_fpr = ResolvePrimaryFpr(fpr);
  if (real_primary_fpr.isEmpty()) {
    LOG_W() << "Attempted to disable non-existent key with identifier: " << fpr;
    return false;
  }

  QSqlQuery query(db_);
  query.prepare("UPDATE key_metadata SET is_disabled = 1 WHERE fpr = :fpr");
  query.bindValue(":fpr", real_primary_fpr);

  return query.exec();
}

auto GFKeyDatabase::GetMeta(const QString& name) -> QString {
  if (!on_owner_thread()) {
    QString value;
    run_on_owner([&]() {
      value = GetMeta(name);
      return true;
    });
    return value;
  }
  QSqlQuery query(db_);
  // Absent until first written: then there is nothing kept.
  if (!query.exec("SELECT name FROM sqlite_master WHERE type = 'table' AND "
                  "name = 'gf_meta'") ||
      !query.next()) {
    return {};
  }
  query.prepare("SELECT value FROM gf_meta WHERE name = :name");
  query.bindValue(":name", name);
  if (!query.exec() || !query.next()) return {};
  return query.value(0).toString();
}

auto GFKeyDatabase::SetMeta(const QString& name, const QString& value) -> bool {
  if (!on_owner_thread()) {
    return run_on_owner([&]() { return SetMeta(name, value); });
  }
  QSqlQuery query(db_);
  if (!query.exec("CREATE TABLE IF NOT EXISTS gf_meta (name TEXT PRIMARY "
                  "KEY, value TEXT NOT NULL)")) {
    LOG_W() << "cannot make the key database's own table:"
            << query.lastError().text();
    return false;
  }
  query.prepare(
      "INSERT OR REPLACE INTO gf_meta (name, value) VALUES (:name, :value)");
  query.bindValue(":name", name);
  query.bindValue(":value", value);
  return query.exec();
}

auto GFKeyDatabase::load_user_ids_for_parent(const QString& fpr)
    -> QList<GFUserId> {
  // Called with a primary fingerprint read from key_metadata: resolving it
  // again cost a scan of the table for every key listed.
  QList<GFUserId> uids;
  QSqlQuery query(db_);
  query.prepare(
      "SELECT user_id, is_primary, is_revoked FROM user_ids WHERE fpr = :fpr "
      "ORDER BY rowid");
  query.bindValue(":fpr", fpr);

  if (query.exec()) {
    while (query.next()) {
      auto uid_str = query.value(0).toString();
      auto is_primary = query.value(1).toBool();
      auto is_revoked = query.value(2).toBool();

      GFUserId uid(uid_str);
      uid.raw = uid_str;
      uid.is_primary = is_primary;
      uid.is_revoked = is_revoked;

      if (is_primary) {
        // Primary UID is typically listed first, but we can also enforce it
        // here
        uids.prepend(uid);
      } else {
        uids.append(uid);
      }
    }
  }
  return uids;
}
auto GFKeyDatabase::enable_pragmas() -> bool {
  QSqlQuery query(db_);

  if (!query.exec("PRAGMA foreign_keys = ON;")) {
    LOG_E() << "failed to enable foreign_keys:" << query.lastError().text();
    return false;
  }

  if (!query.exec("PRAGMA journal_mode = WAL;")) {
    LOG_W() << "failed to enable WAL journal mode:" << query.lastError().text();
  }

  if (!query.exec("PRAGMA synchronous = NORMAL;")) {
    LOG_W() << "failed to set synchronous=NORMAL:" << query.lastError().text();
  }

  return true;
}

auto GFKeyDatabase::ensure_schema() -> bool {
  int version = GetSchemaVersion();
  if (version < 0) {
    return false;
  }

  // Each step and the version it reaches commit together, so a crash part
  // way leaves the database at the version before, which the next start
  // migrates again. Committed separately, tables made without the version
  // set read as a non-empty database of version 0 that nothing could open.
  const auto step = [this](const std::function<bool()>& migrate,
                           int reached) -> bool {
    if (!db_.transaction()) {
      LOG_E() << "cannot begin a schema migration:" << db_.lastError().text();
      return false;
    }
    if (!migrate() || !set_schema_version(reached)) {
      db_.rollback();
      return false;
    }
    if (!db_.commit()) {
      LOG_E() << "cannot commit a schema migration:" << db_.lastError().text();
      db_.rollback();
      return false;
    }
    return true;
  };

  if (version == 0) {
    if (is_database_empty()) {
      LOG_I() << "empty database detected, creating schema v1";
      if (!step([this]() { return create_schema_latest(); }, 1)) {
        return false;
      }
      version = 1;
    }
  }

  while (version < kCurrentSchemaVersion) {
    switch (version) {
      case 1:
        if (!step([this]() { return migrate_v1_to_v2(); }, 2)) return false;
        version = 2;
        break;
      case 2:
        if (!step([this]() { return migrate_v2_to_v3(); }, 3)) return false;
        version = 3;
        break;
      case 3:
        if (!step([this]() { return migrate_v3_to_v4(); }, 4)) return false;
        version = 4;
        break;
      case 4:
        if (!step([this]() { return migrate_v4_to_v5(); }, 5)) return false;
        version = 5;
        break;
      case 5:
        if (!step([this]() { return migrate_v5_to_v6(); }, 6)) return false;
        version = 6;
        break;
      default:
        LOG_E() << "unsupported schema version:" << version;
        return false;
    }
  }

  if (version > kCurrentSchemaVersion) {
    // A newer release wrote it. Opened only when that release said our schema
    // may still read it, and then left exactly as it is: neither the version
    // nor the marker is lowered, so the newer release finds its own database.
    const auto min_reader = GetMeta(kMinReaderSchemaName);
    if (!IsReadableSchema(version, min_reader)) {
      LOG_E() << "database schema version is newer than application supports:"
              << version << ">" << kCurrentSchemaVersion
              << "min reader:" << min_reader;
      return false;
    }
    LOG_W() << "database schema" << version
            << "is from a newer release, opening it as schema"
            << kCurrentSchemaVersion << "(min reader:" << min_reader << ")";
    return true;
  }

  if (!ensure_indexes()) return false;
  store_secret_blocks_as_bytes();

  if (GetMeta(kMinReaderSchemaName) !=
          QString::number(kMinReaderSchemaVersion) &&
      !SetMeta(kMinReaderSchemaName,
               QString::number(kMinReaderSchemaVersion))) {
    LOG_E() << "failed to record the oldest schema that may read the database";
    return false;
  }

  return true;
}

auto GFKeyDatabase::IsFromNewerRelease(const QString& path) -> bool {
  const auto file = QDir(path).filePath("gf_keydb.sqlite");
  if (!QFileInfo::exists(file)) return false;

  const auto connection = u"GFKeyDBProbe_%1"_s.arg(
      QUuid::createUuid().toString(QUuid::WithoutBraces));
  bool newer = false;
  {
    auto db = QSqlDatabase::addDatabase("QSQLITE", connection);
    db.setDatabaseName(file);
    db.setConnectOptions("QSQLITE_OPEN_READONLY");
    if (db.open()) {
      QSqlQuery query(db);
      int version = 0;
      if (query.exec("PRAGMA user_version;") && query.next()) {
        version = query.value(0).toInt();
      }
      QString min_reader;
      if (version > kCurrentSchemaVersion &&
          query.exec("SELECT name FROM sqlite_master WHERE type = 'table' AND "
                     "name = 'gf_meta'") &&
          query.next()) {
        query.prepare("SELECT value FROM gf_meta WHERE name = :name");
        query.bindValue(":name", QString(kMinReaderSchemaName));
        if (query.exec() && query.next())
          min_reader = query.value(0).toString();
      }
      newer = !IsReadableSchema(version, min_reader);
      query.finish();
      db.close();
    }
  }
  QSqlDatabase::removeDatabase(connection);
  return newer;
}

auto GFKeyDatabase::set_schema_version(int version) -> bool {
  QSqlQuery query(db_);
  const auto sql = QString("PRAGMA user_version = %1;").arg(version);
  if (!query.exec(sql)) {
    LOG_E() << "failed to set PRAGMA user_version to" << version << ":"
            << query.lastError().text();
    return false;
  }
  return true;
}

auto GFKeyDatabase::table_exists(const QString& table_name) -> bool {
  return db_.tables().contains(table_name, Qt::CaseInsensitive);
}

auto GFKeyDatabase::column_exists(const QString& table_name,
                                  const QString& column_name) -> bool {
  QSqlQuery query(db_);
  query.prepare(QString("PRAGMA table_info(%1);").arg(table_name));

  if (!query.exec()) {
    LOG_E() << "failed to query table_info for" << table_name << ":"
            << query.lastError().text();
    return false;
  }

  while (query.next()) {
    if (query.value(1).toString().compare(column_name, Qt::CaseInsensitive) ==
        0) {
      return true;
    }
  }
  return false;
}

auto GFKeyDatabase::is_database_empty() -> bool {
  const auto tables = db_.tables(QSql::Tables);
  return std::all_of(tables.begin(), tables.end(),
                     [](const QString& table) -> bool {
                       return table.startsWith("sqlite_", Qt::CaseInsensitive);
                     });
}

auto GFKeyDatabase::migrate_v1_to_v2() -> bool {
  QSqlQuery query(db_);

  if (!column_exists("key_metadata", "key_ver")) {
    if (!query.exec("ALTER TABLE key_metadata "
                    "ADD COLUMN key_ver INTEGER NOT NULL DEFAULT 0")) {
      LOG_E() << "failed to add key_metadata.key_ver:"
              << query.lastError().text();
      return false;
    }
  }

  if (!column_exists("subkey_metadata", "key_ver")) {
    if (!query.exec("ALTER TABLE subkey_metadata "
                    "ADD COLUMN key_ver INTEGER NOT NULL DEFAULT 0")) {
      LOG_E() << "failed to add subkey_metadata.key_ver:"
              << query.lastError().text();
      return false;
    }
  }

  return true;
}

auto GFKeyDatabase::migrate_v2_to_v3() -> bool {
  QSqlQuery query(db_);

  if (!column_exists("key_metadata", "expires_at")) {
    if (!query.exec("ALTER TABLE key_metadata "
                    "ADD COLUMN expires_at INTEGER DEFAULT 0")) {
      LOG_E() << "failed to add key_metadata.expires_at:"
              << query.lastError().text();
      return false;
    }
  }

  if (!column_exists("subkey_metadata", "expires_at")) {
    if (!query.exec("ALTER TABLE subkey_metadata "
                    "ADD COLUMN expires_at INTEGER DEFAULT 0")) {
      LOG_E() << "failed to add subkey_metadata.expires_at:"
              << query.lastError().text();
      return false;
    }
  }

  return true;
}

auto GFKeyDatabase::migrate_v3_to_v4() -> bool {
  QSqlQuery query(db_);

  // A fresh database is created with the composite key already; only the
  // single-column one is rebuilt.
  int key_columns = 0;
  if (!query.exec("PRAGMA table_info(subkey_metadata);")) {
    LOG_E() << "failed to inspect subkey_metadata:" << query.lastError().text();
    return false;
  }
  while (query.next()) {
    if (query.value(5).toInt() > 0) ++key_columns;
  }

  if (key_columns < 2) {
    // A subkey's fingerprint was the whole key, so the first certificate to
    // claim a subkey owned it: the real certificate could not be imported
    // after a squatter's, and a lookup by the subkey found the squatter.
    // Runs inside ensure_schema()'s transaction.
    const QStringList steps = {
        R"(CREATE TABLE subkey_metadata_v4 (
          fpr TEXT NOT NULL COLLATE NOCASE,
          parent_fpr TEXT NOT NULL COLLATE NOCASE,
          key_id TEXT NOT NULL COLLATE NOCASE,
          algo INTEGER,
          key_ver INTEGER NOT NULL DEFAULT 0,
          created_at INTEGER,
          expires_at INTEGER DEFAULT 0,
          key_length INTEGER DEFAULT 0,
          has_secret INTEGER DEFAULT 0,
          is_revoked INTEGER DEFAULT 0,
          can_sign INTEGER DEFAULT 0,
          can_encrypt INTEGER DEFAULT 0,
          can_auth INTEGER DEFAULT 0,
          can_certify INTEGER DEFAULT 0,
          PRIMARY KEY(parent_fpr, fpr),
          FOREIGN KEY(parent_fpr) REFERENCES key_metadata(fpr) ON DELETE CASCADE
        ))",
        R"(INSERT INTO subkey_metadata_v4
          (fpr, parent_fpr, key_id, algo, key_ver, created_at, expires_at,
           key_length, has_secret, is_revoked, can_sign, can_encrypt,
           can_auth, can_certify)
          SELECT fpr, parent_fpr, key_id, algo, key_ver, created_at,
                 expires_at, key_length, has_secret, is_revoked, can_sign,
                 can_encrypt, can_auth, can_certify
          FROM subkey_metadata)",
        "DROP TABLE subkey_metadata",
        "ALTER TABLE subkey_metadata_v4 RENAME TO subkey_metadata",
    };
    for (const auto& step : steps) {
      if (!query.exec(step)) {
        LOG_E() << "failed to rebuild subkey_metadata:"
                << query.lastError().text();
        return false;
      }
    }
  }

  // Lookups by a subkey no longer hit the primary key's index.
  if (!query.exec("CREATE INDEX IF NOT EXISTS subkey_metadata_by_fpr "
                  "ON subkey_metadata(fpr)") ||
      !query.exec("CREATE INDEX IF NOT EXISTS subkey_metadata_by_key_id "
                  "ON subkey_metadata(key_id)")) {
    LOG_E() << "failed to index subkey_metadata:" << query.lastError().text();
    return false;
  }
  return true;
}

auto GFKeyDatabase::migrate_v4_to_v5() -> bool {
  QSqlQuery query(db_);

  // Whether the primary's own secret is held. Every stored key keeps the old
  // reading (held) until it is next saved.
  if (!column_exists("key_metadata", "primary_has_secret")) {
    if (!query.exec("ALTER TABLE key_metadata "
                    "ADD COLUMN primary_has_secret INTEGER DEFAULT 1")) {
      LOG_E() << "failed to add key_metadata.primary_has_secret:"
              << query.lastError().text();
      return false;
    }
  }
  return true;
}

auto GFKeyDatabase::migrate_v5_to_v6() -> bool {
  QSqlQuery query(db_);

  // Which smart card holds a part's secret. What an imported key says of it is
  // read from the key when a new build derives the metadata again.
  for (const auto& table : {u"key_metadata"_s, u"subkey_metadata"_s}) {
    if (column_exists(table, "card_serial")) continue;
    if (!query.exec(
            u"ALTER TABLE %1 ADD COLUMN card_serial TEXT DEFAULT ''"_s.arg(
                table))) {
      LOG_E() << "failed to add card_serial to" << table << ":"
              << query.lastError().text();
      return false;
    }
  }
  return true;
}

auto GFKeyDatabase::ensure_indexes() -> bool {
  // Not part of the schema version: an index changes no reader's view, so a
  // database of any version gets them, and an older release keeps working.
  QSqlQuery query(db_);
  const QStringList indexes = {
      "CREATE INDEX IF NOT EXISTS key_metadata_by_key_id "
      "ON key_metadata(key_id)",
      "CREATE INDEX IF NOT EXISTS subkey_metadata_by_fpr "
      "ON subkey_metadata(fpr)",
      "CREATE INDEX IF NOT EXISTS subkey_metadata_by_key_id "
      "ON subkey_metadata(key_id)",
  };
  for (const auto& index : indexes) {
    if (!query.exec(index)) {
      LOG_E() << "failed to index the key database:"
              << query.lastError().text();
      return false;
    }
  }
  return true;
}

void GFKeyDatabase::store_secret_blocks_as_bytes() {
  // Not part of the schema version either: the bytes stay the same, and every
  // release that may read this schema reads a BLOB.
  QSqlQuery query(db_);
  if (!query.exec("UPDATE key_blocks SET secret_key = CAST(secret_key AS BLOB) "
                  "WHERE typeof(secret_key) = 'text'")) {
    LOG_W() << "failed to store secret key blocks as bytes:"
            << query.lastError().text();
    return;
  }
  if (query.numRowsAffected() > 0) {
    LOG_I() << "stored" << query.numRowsAffected()
            << "secret key blocks as bytes";
  }
}
}  // namespace GpgFrontend
