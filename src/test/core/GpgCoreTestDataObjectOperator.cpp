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

#include "core/function/DataObjectOperator.h"
#include "core/model/SettingsObject.h"
#include "core/profile/ProfileAreaTraits.h"

namespace GpgFrontend::Test {

namespace {

auto StoredObjectPath(const QString& ref_hex) -> QString {
  return GetGSS().GetDataObjectsDir() + "/" + ref_hex;
}

auto ReadStoredObject(const QString& ref_hex) -> QByteArray {
  QFile file(StoredObjectPath(ref_hex));
  if (!file.open(QIODevice::ReadOnly)) return {};
  return file.readAll();
}

// Damage the ciphertext of a stored object while leaving its 32-byte key-id
// prefix intact, so the object still resolves to a key we hold and fails at
// decryption rather than at lookup. That is the shape a profile takes when the
// bytes are fine but the key that wrote them is gone.
auto CorruptStoredObjectBody(const QString& ref_hex) -> bool {
  auto bytes = ReadStoredObject(ref_hex);
  if (bytes.size() <= 40) return false;

  bytes[40] = static_cast<char>(bytes[40] ^ 0xFF);

  QFile file(StoredObjectPath(ref_hex));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
  return file.write(bytes) == bytes.size();
}

}  // namespace

TEST(DataObjectOperatorSingletonTest, StoreAndLoadJson) {
  auto& op = DataObjectOperator::GetInstance();

  QJsonObject obj{{"testKey", 123}};
  QJsonDocument doc(obj);

  // The open profile is the user's own on an unsharded run.
  const auto forget =
      qScopeGuard([&op] { op.RemoveDataObj("singleton-key1"); });

  auto ref = op.StoreDataObj("singleton-key1", doc);
  EXPECT_FALSE(ref.isEmpty());

  auto result = op.GetDataObject("singleton-key1");
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(result.value().toJson(), doc.toJson());
}

TEST(DataObjectOperatorSingletonTest, StoreAndLoadBuffer) {
  auto& op = DataObjectOperator::GetInstance();

  GFBuffer plain("singleton-secret");
  // The open profile is the user's own on an unsharded run.
  const auto forget =
      qScopeGuard([&op] { op.RemoveDataObj("singleton-sec-key"); });
  auto ref = op.StoreSecDataObj("singleton-sec-key", plain);
  EXPECT_FALSE(ref.isEmpty());

  auto got = op.GetSecDataObject("singleton-sec-key");
  ASSERT_TRUE(got.has_value());
  EXPECT_EQ(*got, plain);
}

// An object that decrypts but is not JSON is damaged. It used to come back as
// an empty document, which a reader cannot tell from "nothing stored yet".
TEST(DataObjectOperatorSingletonTest, AnObjectThatIsNotJsonReadsAsAbsent) {
  auto& op = DataObjectOperator::GetInstance();

  ASSERT_FALSE(op.StoreSecDataObj("singleton-not-json", GFBuffer("{not json"))
                   .isEmpty());
  EXPECT_FALSE(op.GetDataObject("singleton-not-json").has_value());
  EXPECT_TRUE(op.HasDataObj("singleton-not-json"));
  EXPECT_TRUE(op.RemoveDataObj("singleton-not-json"));
}

TEST(DataObjectOperatorSingletonTest, GetByRef) {
  auto& op = DataObjectOperator::GetInstance();

  QJsonObject obj{{"foo", 321}};
  QJsonDocument doc(obj);

  // The open profile is the user's own on an unsharded run.
  const auto forget =
      qScopeGuard([&op] { op.RemoveDataObj("singleton-key2"); });

  auto ref = op.StoreDataObj("singleton-key2", doc);
  ASSERT_FALSE(ref.isEmpty());

  auto result = op.GetDataObjectByRef(ref);
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(result.value().toJson(), doc.toJson());
}

TEST(DataObjectOperatorSingletonTest, SealingForAPackageMatchesStoringIt) {
  // What makes a rewritten data object readable on the other machine. The
  // package carries a copy built rather than copied -- key database paths in
  // the portable form -- and it is only found and opened there if it lands
  // under the same name, sealed the same way, as the store would have written.
  // The name is derived from the profile's own key, and that key travels.
  auto& op = DataObjectOperator::GetInstance();

  QJsonDocument doc(QJsonObject{{"key_databases", QJsonArray{}}});

  // The open profile is the user's own on an unsharded run.
  const auto forget =
      qScopeGuard([&op] { op.RemoveDataObj("singleton-seal-key"); });

  auto sealed = op.SealDataObjForPackage("singleton-seal-key", doc);
  ASSERT_TRUE(sealed.has_value());

  const auto ref = op.StoreDataObj("singleton-seal-key", doc);
  ASSERT_FALSE(ref.isEmpty());
  EXPECT_EQ(sealed->first, ref) << "the package would carry it under a name "
                                   "the recipient never looks for";

  // Sealing writes nothing of its own, and the bytes it produced open as the
  // object they claim to be.
  auto read = op.GetDataObjectByRef(sealed->first);
  ASSERT_TRUE(read.has_value());
  EXPECT_EQ(read->toJson(), doc.toJson());

  // Not byte-identical to the stored file -- every seal draws a fresh nonce --
  // so the sizes are what can be compared, and a mismatch there would mean the
  // two went through different framing.
  EXPECT_EQ(static_cast<qint64>(sealed->second.Size()),
            QFileInfo(StoredObjectPath(ref)).size());
}

TEST(DataObjectOperatorSingletonTest, SealingRefusesAnObjectWithNoName) {
  // An empty name would otherwise take get_object_ref()'s random branch and
  // produce a member nothing on the other side can ever ask for.
  auto& op = DataObjectOperator::GetInstance();

  EXPECT_FALSE(
      op.SealDataObjForPackage({}, QJsonDocument(QJsonObject{})).has_value());
}

TEST(DataObjectOperatorSingletonTest, InvalidRefReturnsEmpty) {
  auto& op = DataObjectOperator::GetInstance();

  auto result = op.GetDataObjectByRef("badref");
  EXPECT_FALSE(result.has_value());
}

TEST(DataObjectOperatorSingletonTest, GetDataObjectByRefRejectsNonHexRef) {
  auto& op = DataObjectOperator::GetInstance();

  // exactly 64 characters, but not hex. QByteArray::fromHex() silently skips
  // invalid characters rather than failing, so a length-only check would let
  // this through and resolve it to a different, shorter filename.
  const QString ref(64, 'z');
  ASSERT_EQ(ref.size(), 64);

  EXPECT_FALSE(op.GetDataObjectByRef(ref).has_value());
}

TEST(DataObjectOperatorSingletonTest, GetSecDataObjectByRefRejectsNonHexRef) {
  auto& op = DataObjectOperator::GetInstance();

  const QString ref(64, 'z');
  ASSERT_EQ(ref.size(), 64);

  EXPECT_FALSE(op.GetSecDataObjectByRef(ref).has_value());
}

TEST(DataObjectOperatorSingletonTest, RefWithEmbeddedNonHexIsRejected) {
  auto& op = DataObjectOperator::GetInstance();

  QJsonObject obj{{"bar", 42}};
  QJsonDocument doc(obj);

  // The open profile is the user's own on an unsharded run.
  const auto forget =
      qScopeGuard([&op] { op.RemoveDataObj("singleton-key3"); });

  auto ref = op.StoreDataObj("singleton-key3", doc);
  ASSERT_EQ(ref.size(), 64);

  // corrupt a single character into a non-hex one, keeping the length at 64.
  // fromHex() would drop it and shift the remaining nibbles, silently pointing
  // at an unrelated object instead of reporting failure.
  auto corrupted = ref;
  corrupted[10] = QChar('!');
  ASSERT_EQ(corrupted.size(), 64);

  EXPECT_FALSE(op.GetDataObjectByRef(corrupted).has_value());
}

TEST(DataObjectOperatorSingletonTest, GetDataObjectByRefRejectsWrongLengthRef) {
  auto& op = DataObjectOperator::GetInstance();

  EXPECT_FALSE(op.GetDataObjectByRef(QString(63, 'a')).has_value());
  EXPECT_FALSE(op.GetDataObjectByRef(QString(65, 'a')).has_value());
  EXPECT_FALSE(op.GetDataObjectByRef(QString{}).has_value());
}

TEST(DataObjectOperatorSingletonTest, GetSecDataObjectByRefRoundTripsValidRef) {
  auto& op = DataObjectOperator::GetInstance();

  GFBuffer plain("singleton-sec-by-ref");
  // The open profile is the user's own on an unsharded run.
  const auto forget =
      qScopeGuard([&op] { op.RemoveDataObj("singleton-sec-key2"); });
  auto ref = op.StoreSecDataObj("singleton-sec-key2", plain);
  ASSERT_EQ(ref.size(), 64);

  auto got = op.GetSecDataObjectByRef(ref);
  ASSERT_TRUE(got.has_value());
  EXPECT_EQ(*got, plain);
}

TEST(SettingsObjectTest, ModifiedSettingsReachDisk) {
  auto& op = DataObjectOperator::GetInstance();
  const QString name = "so-write-test";

  {
    SettingsObject so(name);
    so.insert("k", 7);
  }  // destructor writes the changed object through

  auto stored = op.GetDataObject(name);
  ASSERT_TRUE(stored.has_value());
  ASSERT_TRUE(stored->isObject());
  EXPECT_EQ(stored->object().value("k").toInt(), 7);
}

TEST(SettingsObjectTest, UnchangedSettingsSkipDiskWrite) {
  auto& op = DataObjectOperator::GetInstance();
  const QString name = "so-unchanged-test";

  {
    SettingsObject so(name);
    so.insert("k", 1);
  }
  ASSERT_TRUE(op.GetDataObject(name).has_value());

  // Drop the on-disk object behind the object's back, then construct a
  // read-only SettingsObject that mutates nothing. Because its contents match
  // what was loaded, the destructor must be a no-op -- the disk copy stays
  // gone.
  op.RemoveDataObj(name);
  ASSERT_FALSE(op.GetDataObject(name).has_value());

  {
    SettingsObject so(name);
    (void)so;
  }
  EXPECT_FALSE(op.GetDataObject(name).has_value());
}

TEST(SettingsObjectTest, ChangedSettingsWriteThrough) {
  auto& op = DataObjectOperator::GetInstance();
  const QString name = "so-changed-test";

  {
    SettingsObject so(name);
    so.insert("v", 1);
  }
  ASSERT_TRUE(op.GetDataObject(name).has_value());

  // Remove behind its back, then load-and-mutate: a genuine change must still
  // be written through even though the on-disk copy is absent at load time.
  op.RemoveDataObj(name);
  ASSERT_FALSE(op.GetDataObject(name).has_value());

  {
    SettingsObject so(name);
    so.insert("v", 2);
  }

  auto stored = op.GetDataObject(name);
  ASSERT_TRUE(stored.has_value());
  ASSERT_TRUE(stored->isObject());
  EXPECT_EQ(stored->object().value("v").toInt(), 2);
}

// A name nothing was ever stored under must stay writable. "Absent" and
// "unreadable" both surface as an empty load, and conflating them here would
// mean no profile could ever write its first settings object.
TEST(SettingsObjectTest, StoresNormallyWhenObjectAbsent) {
  auto& op = DataObjectOperator::GetInstance();
  const QString name = "so-absent-test";

  op.RemoveDataObj(name);
  ASSERT_FALSE(op.HasDataObj(name));

  {
    SettingsObject so(name);
    EXPECT_FALSE(so.LoadFailed());
    so.insert("fresh", 1);
  }

  auto stored = op.GetDataObject(name);
  ASSERT_TRUE(stored.has_value());
  ASSERT_TRUE(stored->isObject());
  EXPECT_EQ(stored->object().value("fresh").toInt(), 1);
}

// The Leg B regression test: a stored object that cannot be decrypted must
// survive a load-and-mutate cycle untouched. Overwriting it would replace the
// user's only copy with the empty object we fell back to.
TEST(SettingsObjectTest, RefusesToOverwriteUnreadableObject) {
  auto& op = DataObjectOperator::GetInstance();
  const QString name = "so-unreadable-test";

  const QJsonObject original{{"v", 1},
                             {"pad", "some padding to grow the body"}};
  const auto ref = op.StoreDataObj(name, QJsonDocument(original));
  ASSERT_FALSE(ref.isEmpty());
  ASSERT_TRUE(CorruptStoredObjectBody(ref));

  const auto before = ReadStoredObject(ref);
  ASSERT_FALSE(before.isEmpty());

  ASSERT_TRUE(op.HasDataObj(name));
  ASSERT_FALSE(op.GetDataObject(name).has_value());

  {
    SettingsObject so(name);
    EXPECT_TRUE(so.LoadFailed());
    so.insert("v", 2);
  }  // destructor must decline to write

  EXPECT_EQ(ReadStoredObject(ref), before);
}

TEST(SettingsObjectTest, StoreReturnsFalseAfterFailedLoad) {
  auto& op = DataObjectOperator::GetInstance();
  const QString name = "so-store-refused-test";

  const QJsonObject original{{"v", 1},
                             {"pad", "some padding to grow the body"}};
  const auto ref = op.StoreDataObj(name, QJsonDocument(original));
  ASSERT_FALSE(ref.isEmpty());
  ASSERT_TRUE(CorruptStoredObjectBody(ref));

  const auto before = ReadStoredObject(ref);

  {
    SettingsObject so(name);
    ASSERT_TRUE(so.LoadFailed());
    EXPECT_FALSE(so.Store(QJsonObject{{"replaced", true}}));
    EXPECT_FALSE(so.contains("replaced"));
  }

  EXPECT_EQ(ReadStoredObject(ref), before);
}

// The escape hatch: without it the guard above would lock a user out of the
// one screen that can repair a broken profile.
TEST(SettingsObjectTest, StoreOverridingUnreadableWritesThrough) {
  auto& op = DataObjectOperator::GetInstance();
  const QString name = "so-override-test";

  const QJsonObject original{{"v", 1},
                             {"pad", "some padding to grow the body"}};
  const auto ref = op.StoreDataObj(name, QJsonDocument(original));
  ASSERT_FALSE(ref.isEmpty());
  ASSERT_TRUE(CorruptStoredObjectBody(ref));

  {
    SettingsObject so(name);
    ASSERT_TRUE(so.LoadFailed());
    so.StoreOverridingUnreadable(QJsonObject{{"repaired", 42}});
  }

  auto stored = op.GetDataObject(name);
  ASSERT_TRUE(stored.has_value());
  ASSERT_TRUE(stored->isObject());
  EXPECT_EQ(stored->object().value("repaired").toInt(), 42);
}

TEST(SettingsObjectTest, CommitWritesBeforeDestruction) {
  auto& op = DataObjectOperator::GetInstance();
  const QString name = "so-commit-test";
  op.RemoveDataObj(name);

  {
    SettingsObject so(name);
    so.insert("v", 3);
    ASSERT_TRUE(so.Commit());

    auto stored = op.GetDataObject(name);
    ASSERT_TRUE(stored.has_value());
    EXPECT_EQ(stored->object().value("v").toInt(), 3);

    // Committed is clean: the destructor must not write it again.
    op.RemoveDataObj(name);
  }
  EXPECT_FALSE(op.GetDataObject(name).has_value());
}

// A write that does not reach the disk must not be reported as saved: trust
// decisions and the key database list are answered from Commit().
TEST(SettingsObjectTest, CommitReportsAFailedWrite) {
  auto& op = DataObjectOperator::GetInstance();
  const QString name = "so-commit-fails-test";

  const auto ref = op.StoreDataObj(name, QJsonDocument(QJsonObject{}));
  ASSERT_FALSE(ref.isEmpty());
  ASSERT_TRUE(op.RemoveDataObj(name));

  SettingsObject so(name);
  ASSERT_FALSE(so.LoadFailed());

  // A non-empty directory where the object goes: no write can replace it.
  const auto blocker = StoredObjectPath(ref);
  ASSERT_TRUE(QDir().mkpath(blocker));
  {
    QFile pin(blocker + "/pin");
    ASSERT_TRUE(pin.open(QIODevice::WriteOnly));
  }

  so.insert("v", 4);
  EXPECT_FALSE(so.Commit());

  ASSERT_TRUE(QDir(blocker).removeRecursively());
  EXPECT_TRUE(so.Commit());
  auto stored = op.GetDataObject(name);
  ASSERT_TRUE(stored.has_value());
  EXPECT_EQ(stored->object().value("v").toInt(), 4);
}

// Nothing decrypted, but objects are asking for a key we do not hold: the key
// is wrong, not the objects. Collecting here is what destroyed profiles.
TEST(DataObjectGCTest, KeySetSuspectWhenNothingDecrypts) {
  EXPECT_TRUE(IsWholesaleKeyFailure(/*ok=*/0, /*missing_key=*/10));
}

// One healthy object proves the active key works, so the stragglers really are
// orphans and may be collected.
TEST(DataObjectGCTest, KeySetNotSuspectWithAnyHealthyObject) {
  EXPECT_FALSE(IsWholesaleKeyFailure(/*ok=*/9, /*missing_key=*/1));
}

TEST(DataObjectGCTest, KeySetNotSuspectWhenNothingIsMissing) {
  EXPECT_FALSE(IsWholesaleKeyFailure(/*ok=*/10, /*missing_key=*/0));
}

TEST(DataObjectGCTest, KeySetNotSuspectOnEmptyProfile) {
  EXPECT_FALSE(IsWholesaleKeyFailure(/*ok=*/0, /*missing_key=*/0));
}

// A save under way is "<ref>.<random>" until it is renamed: the collector must
// not take it for a badly named object and move it away from the writer.
TEST(DataObjectGCTest, ASaveUnderWayIsLeftAlone) {
  const QString ref(64, QLatin1Char('a'));
  const auto now = QDateTime::currentDateTimeUtc();
  EXPECT_TRUE(IsDataObjectSaveInFlight(ref + ".KlOdoD", now.addSecs(-1), now));
  // Left by a crash an hour or more ago: the collector's to clean up.
  EXPECT_FALSE(
      IsDataObjectSaveInFlight(ref + ".KlOdoD", now.addSecs(-7200), now));
  // Only beside a real object's name.
  EXPECT_FALSE(IsDataObjectSaveInFlight("notes.KlOdoD", now, now));
  EXPECT_FALSE(IsDataObjectSaveInFlight(ref, now, now));
  EXPECT_FALSE(IsDataObjectSaveInFlight(ref + ".", now, now));
}

namespace {

// A data object folder of its own, with the quarantine and the collector's
// state beside it as they are beside the profile's: the collector is never
// pointed at the profile the tests run in.
class GcScratch {
 public:
  GcScratch() : objects_(root_.path() + "/data_objs") {
    QDir().mkpath(objects_);
  }

  [[nodiscard]] auto Objects() const -> QString { return objects_; }
  [[nodiscard]] auto Quarantine() const -> QString {
    return objects_ + ".quarantine";
  }
  [[nodiscard]] auto StatePath() const -> QString {
    return objects_ + ".gc.json";
  }

  // An object the open profile can read, last written at @p when.
  auto Put(const QString& name, const QDateTime& when, const QString& dir = {})
      -> QString {
    auto sealed = DataObjectOperator::GetInstance().SealDataObjForPackage(
        name, QJsonDocument(QJsonObject{{"name", name}}));
    if (!sealed) return {};
    Write((dir.isEmpty() ? objects_ : dir) + "/" + sealed->first,
          sealed->second.ConvertToQByteArray(), when);
    return sealed->first;
  }

  // An object filed under a key this profile does not hold.
  auto PutOrphan(const QString& name, const QDateTime& when) -> QString {
    auto sealed = DataObjectOperator::GetInstance().SealDataObjForPackage(
        name, QJsonDocument(QJsonObject{{"name", name}}));
    if (!sealed) return {};
    auto bytes = sealed->second.ConvertToQByteArray();
    bytes.replace(0, kDataObjectKeyIdLen,
                  QByteArray(kDataObjectKeyIdLen, static_cast<char>(0xAB)));
    Write(objects_ + "/" + sealed->first, bytes, when);
    return sealed->first;
  }

  static void Write(const QString& path, const QByteArray& bytes,
                    const QDateTime& when) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    {
      QFile f(path);
      ASSERT_TRUE(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
      ASSERT_EQ(f.write(bytes), bytes.size());
    }
    // Set once the bytes are on disk: closing a file can move its time again.
    QFile f(path);
    ASSERT_TRUE(f.open(QIODevice::ReadWrite));
    ASSERT_TRUE(f.setFileTime(when, QFileDevice::FileModificationTime));
  }

  [[nodiscard]] auto InObjects(const QString& ref) const -> bool {
    return QFileInfo::exists(objects_ + "/" + ref);
  }
  [[nodiscard]] auto InQuarantine(const QString& ref) const -> bool {
    return QFileInfo::exists(Quarantine() + "/" + ref);
  }

  [[nodiscard]] auto State() const -> QJsonObject {
    QFile f(StatePath());
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QJsonDocument::fromJson(f.readAll()).object();
  }

  [[nodiscard]] auto ActionOf(const QString& ref) const -> QString {
    return State().value(ref).toObject().value("action").toString();
  }

  auto Run(const QDateTime& session_start, const QDateTime& now)
      -> DataObjectGCReport {
    return RunDataObjectGCForTesting(objects_, false, session_start, now);
  }

 private:
  QTemporaryDir root_;
  QString objects_;
};

}  // namespace

// The collector as a whole: an object whose key is gone waits out its grace,
// is set aside, and is deleted only once it has sat in quarantine as long.
TEST(DataObjectGCTest, AnOrphanWaitsThenIsSetAsideThenDeleted) {
  GcScratch gc;
  const auto t = QDateTime::currentDateTimeUtc();

  const auto healthy = gc.Put("gc-e2e-healthy", t.addDays(-1));
  const auto orphan = gc.PutOrphan("gc-e2e-orphan", t.addDays(-1));
  ASSERT_FALSE(healthy.isEmpty());
  ASSERT_FALSE(orphan.isEmpty());

  auto r = gc.Run(t, t);
  EXPECT_EQ(r.ok, 1);
  EXPECT_EQ(r.ok_from_earlier_sessions, 1);
  EXPECT_EQ(r.missing_key, 1);
  EXPECT_FALSE(r.key_set_suspect);
  EXPECT_EQ(r.quarantined, 0);
  EXPECT_EQ(gc.ActionOf(orphan), "missing_key_waiting");
  EXPECT_TRUE(gc.InObjects(orphan));

  r = gc.Run(t, t.addDays(8));
  EXPECT_EQ(r.quarantined, 1);
  EXPECT_FALSE(gc.InObjects(orphan));
  EXPECT_TRUE(gc.InQuarantine(orphan));

  // Its time in quarantine counts from when it was set aside.
  r = gc.Run(t, t.addDays(8 + 29));
  EXPECT_EQ(r.deleted, 0);
  EXPECT_TRUE(gc.InQuarantine(orphan));

  r = gc.Run(t, t.addDays(8 + 31));
  EXPECT_EQ(r.deleted, 1);
  EXPECT_FALSE(gc.InQuarantine(orphan));
  EXPECT_FALSE(gc.State().contains(orphan));

  EXPECT_TRUE(gc.InObjects(healthy));
}

// The application writes objects on every start under the key it has. Those
// must not vouch for a key set that lost every older key, on this start or on
// any later one, when this start's objects have become older ones.
TEST(DataObjectGCTest, ObjectsWrittenThisSessionDoNotVouchForTheKeys) {
  GcScratch gc;
  const auto t = QDateTime::currentDateTimeUtc();

  const auto orphan_a = gc.PutOrphan("gc-e2e-old-a", t.addDays(-1));
  const auto orphan_b = gc.PutOrphan("gc-e2e-old-b", t.addDays(-1));
  ASSERT_FALSE(gc.Put("gc-e2e-fresh", t.addSecs(1)).isEmpty());

  auto r = gc.Run(t, t);
  EXPECT_EQ(r.ok, 1);
  EXPECT_EQ(r.ok_from_earlier_sessions, 0);
  EXPECT_TRUE(r.key_set_suspect);
  EXPECT_EQ(gc.ActionOf(orphan_a), "record_only");

  // The next start, long past every grace period.
  const auto next = t.addDays(1);
  r = gc.Run(next, t.addDays(9));
  EXPECT_EQ(r.ok_from_earlier_sessions, 1);
  EXPECT_TRUE(r.key_set_suspect);
  EXPECT_EQ(r.quarantined, 0);

  r = gc.Run(next, t.addDays(60));
  EXPECT_TRUE(r.key_set_suspect);
  EXPECT_EQ(r.quarantined + r.deleted, 0);
  EXPECT_TRUE(gc.InObjects(orphan_a));
  EXPECT_TRUE(gc.InObjects(orphan_b));
}

// Once no object misses its key any more, the record goes and so does the
// state file it was the last thing in.
TEST(DataObjectGCTest, TheSuspicionEndsWhenNothingMissesItsKey) {
  GcScratch gc;
  const auto t = QDateTime::currentDateTimeUtc();

  const auto orphan = gc.PutOrphan("gc-e2e-gone", t.addDays(-1));
  ASSERT_FALSE(gc.Put("gc-e2e-fresh", t.addSecs(1)).isEmpty());
  EXPECT_TRUE(gc.Run(t, t).key_set_suspect);
  EXPECT_TRUE(QFileInfo::exists(gc.StatePath()));

  ASSERT_TRUE(QFile::remove(gc.Objects() + "/" + orphan));
  EXPECT_FALSE(gc.Run(t.addDays(1), t.addDays(1)).key_set_suspect);
  EXPECT_FALSE(QFileInfo::exists(gc.StatePath()));
}

// What a previous run set aside is not deleted while the keys look broken.
TEST(DataObjectGCTest, TheQuarantineIsNotSweptWhileTheKeysLookBroken) {
  GcScratch gc;
  const auto t = QDateTime::currentDateTimeUtc();

  ASSERT_FALSE(gc.Put("gc-e2e-healthy", t.addDays(-1)).isEmpty());
  GcScratch::Write(gc.Quarantine() + "/leftover", "junk", t.addDays(-1));
  EXPECT_FALSE(gc.Run(t, t).key_set_suspect);
  EXPECT_EQ(gc.ActionOf("leftover"), "quarantined_waiting_delete");

  // The healthy object is this session's on this start, so nothing vouches.
  const auto orphan = gc.PutOrphan("gc-e2e-orphan", t.addDays(-1));
  EXPECT_TRUE(gc.Run(t.addDays(-2), t.addDays(40)).key_set_suspect);
  EXPECT_TRUE(QFileInfo::exists(gc.Quarantine() + "/leftover"));

  ASSERT_TRUE(QFile::remove(gc.Objects() + "/" + orphan));
  const auto r = gc.Run(t, t.addDays(40));
  EXPECT_FALSE(r.key_set_suspect);
  EXPECT_EQ(r.deleted, 1);
  EXPECT_FALSE(QFileInfo::exists(gc.Quarantine() + "/leftover"));
}

// An object set aside because its key was missing goes home once it opens.
TEST(DataObjectGCTest, AQuarantinedObjectThatOpensAgainGoesHome) {
  GcScratch gc;
  const auto t = QDateTime::currentDateTimeUtc();

  const auto ref = gc.Put("gc-e2e-back", t.addDays(-1), gc.Quarantine());
  ASSERT_FALSE(ref.isEmpty());

  gc.Run(t, t.addDays(90));
  EXPECT_TRUE(gc.InObjects(ref));
  EXPECT_FALSE(gc.InQuarantine(ref));
}

// A file that is no object is set aside at once; a save under way is not.
TEST(DataObjectGCTest, ABadNameIsSetAsideButASaveUnderWayIsNot) {
  GcScratch gc;
  const auto t = QDateTime::currentDateTimeUtc();

  ASSERT_FALSE(gc.Put("gc-e2e-healthy", t.addDays(-1)).isEmpty());
  GcScratch::Write(gc.Objects() + "/notes.txt", "junk", t.addDays(-1));
  const auto saving = QString(64, QLatin1Char('c')) + ".KlOdoD";
  GcScratch::Write(gc.Objects() + "/" + saving, "half", t);

  const auto r = gc.Run(t, t);
  EXPECT_EQ(r.quarantined, 1);
  EXPECT_TRUE(gc.InQuarantine("notes.txt"));
  EXPECT_TRUE(gc.InObjects(saving));
}

}  // namespace GpgFrontend::Test
