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

#include "core/GpgCoreEngineTest.h"
#include "core/function/openpgp/KeyGroupRepository.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/function/openpgp/KeyNoteRepository.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgKeyGroup.h"
#include "shell/models/GpgKeyTableModel.h"
#include "shell/models/GpgKeyTreeModel.h"
#include "shell/models/KeySearchMatcher.h"
#include "shell/present/KeyPresentation.h"
#include "shell/rules/KeyGroupRules.h"
#include "shell/rules/RecipientConfirm.h"

namespace GpgFrontend::Test {

namespace {

auto NotedKey() -> GpgAbstractKeyPtr {
  GFKeyMetadata meta;
  meta.fpr = u"FFEEDDCCBBAA99887766554433221100FFEEDDCC"_s;
  meta.key_id = meta.fpr.right(16);
  meta.key_ver = 4;
  GFSubKeyMetadata primary;
  primary.fpr = meta.fpr;
  primary.key_id = meta.key_id;
  meta.subkeys.append(primary);
  return QSharedPointer<GpgKey>::create(meta);
}

}  // namespace

TEST(ShellKeyNoteTest, AnExcerptIsShortAndSaysWhenThereIsMore) {
  EXPECT_EQ(Shell::KeyNoteExcerpt(u"  met at the fair \n"_s),
            u"met at the fair"_s);
  EXPECT_EQ(Shell::KeyNoteExcerpt(u"1\n2\n3"_s), u"1\n2\n3"_s);
  EXPECT_EQ(Shell::KeyNoteExcerpt(u"1\n2\n3\n4"_s), u"1\n2\n3\u2026"_s);
  EXPECT_EQ(Shell::KeyNoteExcerpt(QString(500, u'x')),
            QString(200, u'x') + u'\u2026');
  EXPECT_TRUE(Shell::KeyNoteExcerpt({}).isEmpty());

  // One long line is folded between words, and loses nothing but its width.
  const auto words = u"met at the zebra fair in May "_s.repeated(6).trimmed();
  const auto folded = Shell::KeyNoteExcerpt(words);
  for (const auto& line : folded.split(u'\n')) EXPECT_LE(line.size(), 80);
  EXPECT_EQ(QString(folded).remove(u'\n'), words);
}

TEST(ShellKeyNoteTest, DeletingANotedKeySaysTheNoteGoesToo) {
  const auto without =
      Shell::DescribeKeyDeletion({{.label = u"Bob"_s}}).consequence;
  EXPECT_FALSE(without.contains(u"note"_s));

  const auto with =
      Shell::DescribeKeyDeletion({{.label = u"Bob"_s, .note = true}});
  EXPECT_TRUE(with.consequence.startsWith(without));
  EXPECT_TRUE(with.consequence.contains(u"Your note on this key"_s));

  EXPECT_TRUE(Shell::DescribeKeyDeletion(
                  {{.label = u"Bob"_s, .note = true}, {.label = u"Ann"_s}})
                  .consequence.contains(u"Your notes on these keys"_s));
}

// What finds a key again when its user ID says nothing: the search, the
// tooltip and the deletion prompt all see the note.
TEST_P(GpgCoreEngineTest, ShellANoteIsFoundShownAndCounted) {
  auto& notes = KeyNoteRepository::GetInstance(Channel());
  const auto key = NotedKey();
  const auto tooltip = [&]() {
    const GpgKeyTableModel model(Channel(), {key});
    return model
        .data(model.index(0, GpgKeyTableModel::kNAME_COLUMN, {}),
              Qt::ToolTipRole)
        .toString();
  };

  EXPECT_TRUE(KeySearchNotes(Channel(), key.get()).isEmpty());
  EXPECT_FALSE(tooltip().contains(u"fair"_s));
  EXPECT_FALSE(Shell::KeyDeletionFactsOf({key}, Channel()).first().note);

  ASSERT_TRUE(notes.SetNote(key->Fingerprint(), u"<b>Eve</b> from the fair"_s));
  const auto cleanup =
      qScopeGuard([&] { notes.SetNote(key->Fingerprint(), {}); });

  EXPECT_TRUE(KeySearchMatches(KeySearchNotes(Channel(), key.get()),
                               key->Fingerprint(), u"FAIR"_s));
  EXPECT_TRUE(tooltip().contains(u"<b>Eve</b> from the fair"_s));
  // Shown as written: Qt must not take the tooltip for rich text.
  EXPECT_FALSE(Qt::mightBeRichText(tooltip()));
  EXPECT_TRUE(Shell::KeyDeletionFactsOf({key}, Channel()).first().note);
  EXPECT_FALSE(Shell::KeyDeletionFactsOf({key}).first().note);

  EXPECT_TRUE(KeySearchNotes(Channel(), nullptr).isEmpty());
}

// Nothing about a key decides whether it can carry a note.
TEST_P(GpgCoreEngineTest, ShellEveryKindOfKeyCanCarryANote) {
  auto& notes = KeyNoteRepository::GetInstance(Channel());

  const auto kind = [](QChar digit, int version, const auto& configure) {
    GFKeyMetadata meta;
    meta.fpr = QString(version == 6 ? 64 : 40, digit);
    meta.key_id = version == 6 ? meta.fpr.left(16) : meta.fpr.right(16);
    meta.key_ver = version;
    configure(meta);
    GFSubKeyMetadata primary;
    primary.fpr = meta.fpr;
    primary.key_id = meta.key_id;
    primary.has_secret = meta.has_secret && meta.primary_has_secret;
    primary.is_disabled = meta.is_disabled;
    meta.subkeys.append(primary);
    return GpgAbstractKeyPtr{QSharedPointer<GpgKey>::create(meta)};
  };
  const GpgAbstractKeyPtrList keys = {
      kind(u'1', 4, [](GFKeyMetadata& m) { m.is_disabled = true; }),
      kind(u'2', 4,
           [](GFKeyMetadata& m) {
             m.has_secret = true;
             m.primary_has_secret = false;
           }),
      kind(u'3', 4, [](GFKeyMetadata& m) { m.is_revoked = true; }),
      kind(u'4', 4, [](GFKeyMetadata& m) { m.expires_at = 1; }),
      kind(u'5', 6, [](GFKeyMetadata&) {}),
  };
  const auto cleanup = qScopeGuard([&] {
    for (const auto& key : keys) notes.SetNote(key->Fingerprint(), {});
  });

  for (const auto& key : keys) {
    ASSERT_TRUE(notes.SetNote(key->Fingerprint(), key->Fingerprint().left(3)));
  }
  const GpgKeyTableModel model(Channel(), keys);
  for (int row = 0; row < keys.size(); ++row) {
    const auto& key = keys.at(row);
    const auto note = key->Fingerprint().left(3);
    SCOPED_TRACE(note.toStdString());
    EXPECT_EQ(KeySearchNotes(Channel(), key.get()), QStringList{note});
    EXPECT_TRUE(model
                    .data(model.index(row, GpgKeyTableModel::kNAME_COLUMN, {}),
                          Qt::ToolTipRole)
                    .toString()
                    .contains(note));
    EXPECT_TRUE(Shell::KeyDeletionFactsOf({key}, Channel()).first().note);
  }
}

// A key group carries a note as a key does; nothing else about it is worth a
// tooltip.
TEST_P(GpgCoreEngineTest, ShellANoteOnAGroupIsFoundShownAndCounted) {
  auto& notes = KeyNoteRepository::GetInstance(Channel());
  const GpgAbstractKeyPtr group = QSharedPointer<GpgKeyGroup>::create(
      u"Zebra team"_s, QString{}, QString{}, QStringList{});
  const auto tooltip = [&]() {
    const GpgKeyTableModel model(Channel(), {group});
    return model
        .data(model.index(0, GpgKeyTableModel::kNAME_COLUMN, {}),
              Qt::ToolTipRole)
        .toString();
  };

  EXPECT_TRUE(KeySearchNotes(Channel(), group.get()).isEmpty());
  EXPECT_TRUE(tooltip().isEmpty());

  ASSERT_TRUE(notes.SetNote(group->Fingerprint(), u"<i>the</i> fair"_s));
  const auto cleanup =
      qScopeGuard([&] { notes.SetNote(group->Fingerprint(), {}); });

  EXPECT_EQ(KeySearchNotes(Channel(), group.get()),
            QStringList{u"<i>the</i> fair"_s});
  EXPECT_TRUE(tooltip().contains(u"<i>the</i> fair"_s));
  EXPECT_FALSE(Qt::mightBeRichText(tooltip()));

  const auto facts = Shell::KeyDeletionFactsOf({group}, Channel());
  EXPECT_TRUE(facts.first().note);
  EXPECT_TRUE(Shell::DescribeKeyDeletion(facts).consequence.contains(
      u"Your note on this group"_s));
}

// Deleted from the list or from its own dialog, a group takes its note along;
// the others keep theirs.
TEST_P(GpgCoreEngineTest, ShellANoteGoesWithTheDeletedGroupOnly) {
  auto& groups = KeyGroupRepository::GetInstance(Channel());
  auto& notes = KeyNoteRepository::GetInstance(Channel());
  const GpgKeyGroup listed(u"Noted one"_s, {}, {}, {});
  const GpgKeyGroup own(u"Noted two"_s, {}, {}, {});
  const GpgKeyGroup kept(u"Noted three"_s, {}, {}, {});
  for (const auto& group : {listed, own, kept}) {
    groups.AddKeyGroup(group);
    ASSERT_TRUE(notes.SetNote(group.ID(), u"for the fair"_s));
  }
  const auto cleanup =
      qScopeGuard([&] { Shell::DeleteKeyGroup(Channel(), kept.ID()); });

  EXPECT_TRUE(KeyManagementOperation::GetInstance(Channel()).DeleteKeys(
      {groups.KeyGroup(listed.ID())}));
  EXPECT_TRUE(Shell::DeleteKeyGroup(Channel(), own.ID()));

  EXPECT_TRUE(notes.FlushCache());
  EXPECT_TRUE(notes.NoteOf(listed.ID()).isEmpty());
  EXPECT_TRUE(notes.NoteOf(own.ID()).isEmpty());
  EXPECT_EQ(notes.NoteOf(kept.ID()), u"for the fair"_s);

  // Renamed, it is still the same group.
  EXPECT_TRUE(groups.Rename(kept.ID(), u"Another name"_s));
  EXPECT_EQ(notes.NoteOf(kept.ID()), u"for the fair"_s);
}

// A list shows the nickname in the name's place; wherever it matters whose key
// it is, the key's own name stands beside it.
TEST_P(GpgCoreEngineTest, ShellANicknameStandsForTheNameInLists) {
  GFKeyMetadata meta;
  meta.fpr = u"EEEEDDCCBBAA99887766554433221100FFEEDDCC"_s;
  meta.key_id = meta.fpr.right(16);
  meta.key_ver = 4;
  GFUserId uid;
  uid.name = u"Robert Smith"_s;
  uid.email = u"r.smith@example.org"_s;
  uid.is_primary = true;
  meta.user_ids.append(uid);
  GFSubKeyMetadata primary;
  primary.fpr = meta.fpr;
  primary.key_id = meta.key_id;
  meta.subkeys.append(primary);
  GFSubKeyMetadata sub;
  sub.fpr = QString(40, u'7');
  sub.key_id = sub.fpr.right(16);
  sub.can_encrypt = true;
  meta.subkeys.append(sub);
  const GpgAbstractKeyPtr key = QSharedPointer<GpgKey>::create(meta);
  const auto part = qSharedPointerDynamicCast<GpgKey>(key)->SubKeys().at(1);
  auto& notes = KeyNoteRepository::GetInstance(Channel());

  GpgKeyTableModel table(Channel(), {key});
  GpgKeyTreeModel tree(Channel(), {key}, [](GpgAbstractKey*) { return true; });
  const auto cell = [&](int role) {
    return table.data(table.index(0, GpgKeyTableModel::kNAME_COLUMN, {}), role)
        .toString();
  };
  const auto root = tree.index(0, 0, {});
  const auto identity = [&](const QModelIndex& parent) {
    return tree.data(tree.index(0, 2, parent), Qt::DisplayRole).toString();
  };

  EXPECT_EQ(cell(Qt::DisplayRole), u"Robert Smith"_s);
  EXPECT_FALSE(cell(Qt::ToolTipRole).contains(u"Robert Smith"_s));
  EXPECT_EQ(Shell::KeyNameWithNickname(Channel(), key.get()),
            u"Robert Smith"_s);

  int renamed = 0;
  QObject::connect(&table, &QAbstractItemModel::dataChanged, &table,
                   [&renamed]() { ++renamed; });
  // What a second arg() would fill in, and what a prompt would read as markup.
  ASSERT_TRUE(notes.SetNickname(key->Fingerprint(), u"<b>Bob</b> %2"_s));
  const auto cleanup =
      qScopeGuard([&] { notes.RemoveNotes({key->Fingerprint()}); });
  table.RefreshNames();
  EXPECT_EQ(renamed, 1);
  // A note is saved: no name changed, so no row is sorted in anew.
  table.RefreshNames();
  EXPECT_EQ(renamed, 1);

  EXPECT_EQ(cell(Qt::DisplayRole), u"<b>Bob</b> %2"_s);
  EXPECT_TRUE(cell(Qt::ToolTipRole).contains(u"Robert Smith"_s));
  EXPECT_FALSE(Qt::mightBeRichText(cell(Qt::ToolTipRole)));
  {
    // No name to give: no line that says nothing.
    auto bare = meta;
    bare.user_ids.clear();
    GpgKeyTableModel other(Channel(), {QSharedPointer<GpgKey>::create(bare)});
    const auto at = other.index(0, GpgKeyTableModel::kNAME_COLUMN, {});
    EXPECT_EQ(other.data(at, Qt::DisplayRole), u"<b>Bob</b> %2"_s);
    EXPECT_FALSE(
        other.data(at, Qt::ToolTipRole).toString().contains(u"Name:"_s));
  }
  EXPECT_EQ(identity({}), u"<b>Bob</b> %2 <r.smith@example.org>"_s);
  EXPECT_EQ(identity(root), identity({}));
  EXPECT_EQ(Shell::KeyNickname(Channel(), &part), u"<b>Bob</b> %2"_s);

  EXPECT_EQ(Shell::KeyNameWithNickname(Channel(), key.get()),
            u"<b>Bob</b> %2 (Robert Smith)"_s);
  const auto html =
      Shell::BuildRecipientConfirmHtml(Channel(), {key}, Qt::gray);
  EXPECT_TRUE(html.contains(u"&lt;b&gt;Bob&lt;/b&gt; %2 (Robert Smith)"_s))
      << html.toStdString();
  EXPECT_TRUE(html.contains(u"r.smith@example.org"_s));
  EXPECT_EQ(Shell::KeyDeletionFactsOf({key}, Channel()).first().label,
            u"<b>Bob</b> %2 (Robert Smith <r.smith@example.org>)"_s);

  // A right-to-left one keeps its side of the line.
  ASSERT_TRUE(notes.SetNickname(key->Fingerprint(), u"\u05d3\u05e0\u05d9"_s));
  EXPECT_EQ(Shell::KeyNickname(Channel(), key.get()), u"\u05d3\u05e0\u05d9"_s);
  EXPECT_EQ(Shell::KeyNameWithNickname(Channel(), key.get()),
            u"\u2068\u05d3\u05e0\u05d9\u2069 (Robert Smith)"_s);
  EXPECT_EQ(Shell::KeyLabelWithNickname(Channel(), key.get()),
            u"\u2068\u05d3\u05e0\u05d9\u2069 (Robert Smith "
            u"<r.smith@example.org>)"_s);

  // What leaves the program is named by the key alone.
  EXPECT_EQ(key->Name(), u"Robert Smith"_s);
  EXPECT_TRUE(Shell::KeyNickname(-1, key.get()).isEmpty());
  EXPECT_TRUE(Shell::KeyNickname(Channel(), nullptr).isEmpty());
}

}  // namespace GpgFrontend::Test
