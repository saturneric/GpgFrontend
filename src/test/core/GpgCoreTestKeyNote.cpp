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

#include <atomic>
#include <thread>

#include "GpgCoreEngineTest.h"
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/function/openpgp/KeyNoteRepository.h"
#include "core/model/GpgKey.h"
#include "core/struct/cache_object/KeyNotesCO.h"

namespace GpgFrontend::Test {

namespace {
const auto kNotedFpr = u"00112233445566778899AABBCCDDEEFF00112233"_s;
}  // namespace

TEST(KeyNotesCOTest, NotesSurviveARoundTrip) {
  KeyNotesCO co;
  co.key_db_name = u"work"_s;
  co.notes.insert(kNotedFpr,
                  {u"from the fair,\nTuesday \u2014 \u5f20\u4f1f"_s, {}});
  co.notes.insert(u"AA"_s, {{}, u"\u5f20\u4f1f"_s});
  co.notes.insert(u"BB"_s, {u"both"_s, u"Bob"_s});

  const KeyNotesCO back(co.ToJson());
  EXPECT_EQ(back.key_db_name, co.key_db_name);
  EXPECT_EQ(back.notes, co.notes);
}

// Damaged or newer entries are skipped, never read as something else.
TEST(KeyNotesCOTest, WhatIsNotANoteIsSkipped) {
  const KeyNotesCO co(QJsonObject{
      {"notes",
       QJsonObject{{"A", u"bare text"_s},
                   {"B", QJsonObject{{"text", 7}}},
                   {"C", QJsonObject{{"text", u""_s}}},
                   {"D", QJsonObject{{"text", u"kept"_s}, {"later", true}}},
                   {"E", QJsonObject{{"text", 7}, {"nickname", u"Bob"_s}}},
                   {"F", QJsonObject{{"nickname", QJsonArray{u"Bob"_s}}}}}}});
  EXPECT_EQ(co.notes,
            (QMap<QString, KeyNotesCO::Entry>{{u"D"_s, {u"kept"_s, {}}},
                                              {u"E"_s, {{}, u"Bob"_s}}}));
}

TEST(KeyNoteRepositoryTest, ALongNoteIsCutBetweenCharacters) {
  const auto fits = QString(kMaxKeyNoteLength, u'a');
  EXPECT_EQ(KeyNoteRepository::Clamp(fits), fits);
  EXPECT_EQ(KeyNoteRepository::Clamp(fits + u'b'), fits);

  // The limit falls between the two halves of an emoji: it goes whole.
  const auto split = QString(kMaxKeyNoteLength - 1, u'a') + u"\U0001F511"_s;
  EXPECT_EQ(KeyNoteRepository::Clamp(split),
            QString(kMaxKeyNoteLength - 1, u'a'));
}

TEST_P(GpgCoreEngineTest, KeyNoteIsWrittenChangedAndCleared) {
  auto& notes = KeyNoteRepository::GetInstance(Channel());
  const auto cleanup = qScopeGuard([&] { notes.SetNote(kNotedFpr, {}); });

  EXPECT_TRUE(notes.NoteOf(kNotedFpr).isEmpty());
  EXPECT_TRUE(notes.SetNote(kNotedFpr, u"met at the fair"_s));
  // Whatever case a fingerprint is written in, it names the same key.
  EXPECT_EQ(notes.NoteOf(kNotedFpr.toLower()), u"met at the fair"_s);

  // Read back from what was stored, as the next start does.
  EXPECT_TRUE(notes.SetNote(kNotedFpr.toLower(), u"Bob's new key"_s));
  EXPECT_TRUE(notes.FlushCache());
  EXPECT_EQ(notes.NoteOf(kNotedFpr), u"Bob's new key"_s);

  // Emptied, or left with nothing but space: no note.
  EXPECT_TRUE(notes.SetNote(kNotedFpr, u" \n "_s));
  EXPECT_TRUE(notes.NoteOf(kNotedFpr).isEmpty());
  EXPECT_TRUE(notes.FlushCache());
  EXPECT_TRUE(notes.NoteOf(kNotedFpr).isEmpty());

  EXPECT_FALSE(notes.SetNote({}, u"on no key"_s));
}

// One line, short, and nothing unseen in it that would reorder or hide the
// words it is shown among.
TEST(KeyNoteRepositoryTest, ANicknameIsOneCleanLine) {
  const auto clean = [](const QString& s) {
    return KeyNoteRepository::CleanNickname(s);
  };
  EXPECT_EQ(clean(u"  Bob \n the\tbuilder "_s), u"Bob the builder"_s);
  EXPECT_EQ(clean(u"Bob\u2028\u2029Smith"_s), u"Bob Smith"_s);
  EXPECT_EQ(clean(u"\u202ebob\u202c \u2066x\u2069\u0007"_s), u"bob x"_s);
  EXPECT_TRUE(clean(u" \u200b\u202e "_s).isEmpty());
  // Marks that turn the direction of a whole line around.
  EXPECT_EQ(clean(u"\u200fBob\u200e \u061cSmith"_s), u"Bob Smith"_s);
  // Letters and symbols that are drawn as nothing at all.
  for (const auto& blank : {u"\u3164"_s, u"\u2800 \u2800"_s, u"\u115f\u1160"_s,
                            u"\uffa0"_s, u"\u00ad"_s, u"\u034f\ufe0f"_s}) {
    EXPECT_TRUE(clean(blank).isEmpty()) << blank.toStdString();
  }
  // Right-to-left, joined and accented names stay whole.
  for (const auto& name :
       {u"\u05d3\u05e0\u05d9"_s, u"\u0646\u06cc\u200c\u0645\u0627"_s,
        u"Zoe\u0308"_s, u"\u5f20\u4f1f"_s, u"\u2764\ufe0f"_s}) {
    EXPECT_EQ(clean(name), name);
  }
  // An emoji made of several joined ones stays as it is.
  const auto family = u"\U0001F468\u200D\U0001F469"_s;
  EXPECT_EQ(clean(family), family);

  EXPECT_EQ(clean(QString(200, u'a')), QString(kMaxKeyNicknameLength, u'a'));
  const auto split = QString(kMaxKeyNicknameLength - 1, u'a') + u"\U0001F511"_s;
  EXPECT_EQ(clean(split), QString(kMaxKeyNicknameLength - 1, u'a'));
  // As a text box with that limit leaves it: the character cut in half.
  EXPECT_EQ(clean(split.left(kMaxKeyNicknameLength)),
            QString(kMaxKeyNicknameLength - 1, u'a'));
}

// The note and the nickname share a place in the store and nothing else.
TEST_P(GpgCoreEngineTest, KeyNoteAndNicknameAreKeptApart) {
  auto& notes = KeyNoteRepository::GetInstance(Channel());
  const auto cleanup = qScopeGuard([&] { notes.RemoveNotes({kNotedFpr}); });

  EXPECT_TRUE(notes.NicknameOf(kNotedFpr).isEmpty());
  EXPECT_TRUE(notes.SetNickname(kNotedFpr.toLower(), u" Bob "_s));
  EXPECT_EQ(notes.NicknameOf(kNotedFpr), u"Bob"_s);
  EXPECT_TRUE(notes.NoteOf(kNotedFpr).isEmpty());

  EXPECT_TRUE(notes.SetNote(kNotedFpr, u"met at the fair"_s));
  EXPECT_TRUE(notes.FlushCache());
  EXPECT_EQ(notes.NicknameOf(kNotedFpr.toLower()), u"Bob"_s);
  EXPECT_TRUE(notes.SetNote(kNotedFpr, {}));
  EXPECT_TRUE(notes.FlushCache());
  EXPECT_EQ(notes.NicknameOf(kNotedFpr), u"Bob"_s);

  EXPECT_TRUE(notes.SetNote(kNotedFpr, u"met at the fair"_s));
  EXPECT_TRUE(notes.SetNickname(kNotedFpr, u"  "_s));
  EXPECT_TRUE(notes.FlushCache());
  EXPECT_TRUE(notes.NicknameOf(kNotedFpr).isEmpty());
  EXPECT_EQ(notes.NoteOf(kNotedFpr), u"met at the fair"_s);

  // Both go with the key.
  EXPECT_TRUE(notes.SetNickname(kNotedFpr, u"Bob"_s));
  notes.RemoveNotes({kNotedFpr});
  EXPECT_TRUE(notes.FlushCache());
  EXPECT_TRUE(notes.NicknameOf(kNotedFpr).isEmpty());
  EXPECT_TRUE(notes.NoteOf(kNotedFpr).isEmpty());

  EXPECT_FALSE(notes.SetNickname({}, u"nobody"_s));
}

// A deleted key leaves no text about it behind; the others keep theirs.
TEST_P(GpgCoreEngineTest, KeyNoteGoesWithTheDeletedKeyOnly) {
  const auto doomed = GenerateFullKey("noted_doomed");
  const auto kept = GenerateFullKey("noted_kept");
  ASSERT_TRUE(doomed != nullptr);
  ASSERT_TRUE(kept != nullptr);

  auto& notes = KeyNoteRepository::GetInstance(Channel());
  ASSERT_TRUE(notes.SetNote(doomed->Fingerprint(), u"one-off"_s));
  ASSERT_TRUE(notes.SetNickname(doomed->Fingerprint(), u"Doomed"_s));
  ASSERT_TRUE(notes.SetNote(kept->Fingerprint(), u"for work"_s));

  EXPECT_TRUE(
      KeyManagementOperation::GetInstance(Channel()).DeleteKeys({doomed}));
  EXPECT_TRUE(notes.NoteOf(doomed->Fingerprint()).isEmpty());
  EXPECT_TRUE(notes.NicknameOf(doomed->Fingerprint()).isEmpty());
  EXPECT_EQ(notes.NoteOf(kept->Fingerprint()), u"for work"_s);
  EXPECT_TRUE(notes.FlushCache());
  EXPECT_TRUE(notes.NoteOf(doomed->Fingerprint()).isEmpty());

  DeleteKey(kept);
  notes.SetNote(kept->Fingerprint(), {});
}

// Stored notes that are damaged, or another database's, are none; the next
// note is kept as ever.
TEST_P(GpgCoreEngineTest, KeyNoteSurvivesADamagedStore) {
  auto& notes = KeyNoteRepository::GetInstance(Channel());
  auto& cache = CacheManager::GetInstance();
  const auto stored = u"knotes:"_s + EngineTestDatabaseId(Channel());
  const auto cleanup = qScopeGuard([&] {
    cache.ResetDurableCache(stored);
    notes.FlushCache();
  });

  ASSERT_TRUE(notes.SetNote(kNotedFpr, u"kept"_s));
  const auto good = cache.LoadDurableCache(stored).object();
  ASSERT_FALSE(good.isEmpty());

  auto foreign = good;
  foreign["key_db_id"] = u"another"_s;
  auto wrong = good;
  wrong["notes"] = u"not an object"_s;
  for (const auto& bad :
       {QJsonDocument(QJsonArray{1, 2}), QJsonDocument(foreign),
        QJsonDocument(wrong), QJsonDocument(QJsonObject{})}) {
    cache.SaveDurableCache(stored, bad, true);
    notes.FlushCache();
    EXPECT_TRUE(notes.NoteOf(kNotedFpr).isEmpty());
    EXPECT_TRUE(notes.SetNote(kNotedFpr, u"written after"_s));
    notes.FlushCache();
    EXPECT_EQ(notes.NoteOf(kNotedFpr), u"written after"_s);
  }
}

// What is stored may not be this program's own work: a damaged profile, or one
// received from somebody. It is held to the same rules as what is typed.
TEST_P(GpgCoreEngineTest, KeyNoteAndNicknameAreCleanedWhenLoaded) {
  auto& notes = KeyNoteRepository::GetInstance(Channel());
  auto& cache = CacheManager::GetInstance();
  const auto stored = u"knotes:"_s + EngineTestDatabaseId(Channel());
  const auto cleanup = qScopeGuard([&] {
    cache.ResetDurableCache(stored);
    notes.FlushCache();
  });
  ASSERT_TRUE(notes.SetNickname(kNotedFpr, u"Bob"_s));
  auto json = cache.LoadDurableCache(stored).object();
  const auto blank = QString(40, u'A');
  json["notes"] = QJsonObject{
      {kNotedFpr,
       QJsonObject{{"nickname", u"Bob\n\u202eKey ID: 0"_s + QString(99, u'x')},
                   {"text", QString(kMaxKeyNoteLength + 9, u'n')}}},
      {blank, QJsonObject{{"nickname", u"\u202e"_s}}}};
  cache.SaveDurableCache(stored, QJsonDocument(json), true);

  EXPECT_TRUE(notes.FlushCache());
  const auto nickname = notes.NicknameOf(kNotedFpr);
  EXPECT_TRUE(nickname.startsWith(u"Bob Key ID: 0x"_s))
      << nickname.toStdString();
  EXPECT_EQ(nickname.size(), kMaxKeyNicknameLength);
  EXPECT_EQ(notes.NoteOf(kNotedFpr).size(), kMaxKeyNoteLength);
  EXPECT_TRUE(notes.NicknameOf(blank).isEmpty());
}

// Brought in again, a deleted key starts without the note it once had.
TEST_P(GpgCoreEngineTest, KeyNoteDoesNotComeBackWithTheKey) {
  const auto key = GenerateFullKey("noted_returns");
  ASSERT_TRUE(key != nullptr);
  auto [err, data] = KeyImportExportOperation::GetInstance(Channel()).ExportKey(
      key, true, true, false);
  ASSERT_TRUE(err.Ok());

  auto& notes = KeyNoteRepository::GetInstance(Channel());
  ASSERT_TRUE(notes.SetNote(key->Fingerprint(), u"a secret of mine"_s));
  EXPECT_TRUE(KeyManagementOperation::GetInstance(Channel()).DeleteKeys({key}));

  KeyImportExportOperation::GetInstance(Channel()).ImportKey(data);
  AbstractKeyRepository::GetInstance(Channel()).FlushCache();
  const auto back =
      GpgKeyRepository::GetInstance(Channel()).GetKeyPtr(key->ID());
  ASSERT_TRUE(back != nullptr);
  EXPECT_TRUE(notes.NoteOf(back->Fingerprint()).isEmpty());
  DeleteKey(back);
}

// The databases are reloaded while a key is being deleted: its note is by
// then on the channel that replaced the one the deletion began on.
TEST(KeyNoteRepositoryTest, ADeletionOutrunByAReloadStillRemovesTheNote) {
  const auto database = u"noted-and-reloaded"_s;
  const auto live = AllocateChannelHandle() + 0x100000;
  ASSERT_TRUE(
      RegisterChannelHandle(live, database, true, CurrentRuntimeGeneration()));
  const auto cleanup = qScopeGuard([&] { RetireChannelHandle(live); });
  ASSERT_EQ(ResolveDatabaseHandle(database), live);

  const auto retired = AllocateChannelHandle() + 0x100000;
  ASSERT_TRUE(RegisterChannelHandle(retired, database, true, 0x7fff0000));
  // Held as the deletion holds it, or it would be gone once retired.
  const auto lease = TryAcquireEngineLease(retired, nullptr, true);
  ASSERT_TRUE(lease.has_value());
  auto& old_notes = KeyNoteRepository::GetInstance(retired);
  ASSERT_TRUE(RetireChannelHandle(retired));

  auto& notes = KeyNoteRepository::GetInstance(live);
  ASSERT_TRUE(notes.SetNote(kNotedFpr, u"one-off"_s));
  EXPECT_FALSE(old_notes.SetNote(kNotedFpr, u"typed too late"_s));
  EXPECT_FALSE(old_notes.SetNickname(kNotedFpr, u"typed too late"_s));
  EXPECT_EQ(notes.NoteOf(kNotedFpr), u"one-off"_s);

  old_notes.RemoveNotes({kNotedFpr});
  EXPECT_TRUE(notes.NoteOf(kNotedFpr).isEmpty());
  EXPECT_TRUE(notes.FlushCache());
  EXPECT_TRUE(notes.NoteOf(kNotedFpr).isEmpty());
}

// Typing, deleting, searching and a reload of the store at once: every
// thread's own notes come out as it left them.
TEST_P(GpgCoreEngineTest, KeyNoteConcurrentUseStress) {
  auto& notes = KeyNoteRepository::GetInstance(Channel());
  constexpr int kWriters = 4;
  constexpr int kRounds = 100;
  const auto fpr = [](int writer, int n) {
    return u"%1%2"_s.arg(writer, 8, 16, u'0').arg(n, 32, 16, u'0').toUpper();
  };

  std::atomic<bool> done{false};
  std::thread reader([&] {
    while (!done) {
      const auto note = notes.NoteOf(fpr(0, 1));
      EXPECT_TRUE(note.isEmpty() || note.startsWith(u"note "_s));
      const auto nickname = notes.NicknameOf(fpr(0, 1));
      EXPECT_TRUE(nickname.isEmpty() || nickname.startsWith(u"name "_s));
    }
  });
  std::vector<std::thread> writers;
  for (int w = 0; w < kWriters; ++w) {
    writers.emplace_back([&, w] {
      for (int i = 0; i < kRounds; ++i) {
        EXPECT_TRUE(notes.SetNote(fpr(w, i % 10), u"note %1"_s.arg(i)));
        EXPECT_TRUE(notes.SetNickname(fpr(w, i % 10), u"name %1"_s.arg(i)));
        if (i % 7 == 0) notes.RemoveNotes({fpr(w, (i + 3) % 10)});
      }
      notes.RemoveNotes({fpr(w, 0)});
      EXPECT_TRUE(notes.SetNote(fpr(w, 1), u"note last"_s));
      EXPECT_TRUE(notes.SetNickname(fpr(w, 1), u"name last"_s));
    });
  }
  for (auto& writer : writers) writer.join();
  done = true;
  reader.join();

  EXPECT_TRUE(notes.FlushCache());
  QStringList all;
  for (int w = 0; w < kWriters; ++w) {
    EXPECT_TRUE(notes.NoteOf(fpr(w, 0)).isEmpty());
    EXPECT_EQ(notes.NoteOf(fpr(w, 1)), u"note last"_s);
    EXPECT_EQ(notes.NicknameOf(fpr(w, 1)), u"name last"_s);
    for (int i = 0; i < 10; ++i) all << fpr(w, i);
  }
  notes.RemoveNotes(all);
}

}  // namespace GpgFrontend::Test
