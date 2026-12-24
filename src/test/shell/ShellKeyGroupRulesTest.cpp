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

#include <gtest/gtest.h>

#include "core/GpgCoreEngineTest.h"
#include "core/function/openpgp/KeyCategoryRepository.h"
#include "core/function/openpgp/KeyGroupRepository.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/model/GpgAbstractKey.h"
#include "core/model/GpgKeyGroup.h"
#include "shell/rules/KeyGroupRules.h"

namespace GpgFrontend::Test {

namespace {

/// A key that is only its answers; nothing else about it is asked.
struct CapabilityKey : GpgAbstractKey {
  bool encr = true;

  [[nodiscard]] auto ID() const -> QString override { return u"AAAA0001"_s; }
  [[nodiscard]] auto Fingerprint() const -> QString override {
    return u"AAAA0001AAAA0001AAAA0001AAAA0001AAAA0001"_s;
  }
  [[nodiscard]] auto KeyType() const -> GpgAbstractKeyType override {
    return GpgAbstractKeyType::kGPG_KEY;
  }
  [[nodiscard]] auto Name() const -> QString override { return u"Ann"_s; }
  [[nodiscard]] auto Email() const -> QString override { return {}; }
  [[nodiscard]] auto Comment() const -> QString override { return {}; }
  [[nodiscard]] auto IsPrivateKey() const -> bool override { return false; }
  [[nodiscard]] auto IsHasEncrCap() const -> bool override { return encr; }
  [[nodiscard]] auto IsHasSignCap() const -> bool override { return true; }
  [[nodiscard]] auto IsHasCertCap() const -> bool override { return true; }
  [[nodiscard]] auto IsHasAuthCap() const -> bool override { return false; }
  [[nodiscard]] auto IsRevoked() const -> bool override { return false; }
  [[nodiscard]] auto IsDisabled() const -> bool override { return false; }
  [[nodiscard]] auto IsExpired() const -> bool override { return false; }
  [[nodiscard]] auto IsGood() const -> bool override { return true; }
  [[nodiscard]] auto PublicKeyAlgo() const -> QString override {
    return u"EdDSA"_s;
  }
  [[nodiscard]] auto Algo() const -> QString override { return u"ED25519"_s; }
  [[nodiscard]] auto CreationTime() const -> QDateTime override {
    return QDateTime::fromSecsSinceEpoch(1700000000);
  }
  [[nodiscard]] auto ExpirationTime() const -> QDateTime override { return {}; }
};

// Never reached: a key refused for what it is never asks the repository.
constexpr int kUnusedChannel = 4099;

}  // namespace

TEST(ShellKeyGroupRulesTest, AKeyThatCannotEncryptStaysOutOfAGroup) {
  CapabilityKey sign_only;
  sign_only.encr = false;
  EXPECT_FALSE(
      Shell::CanJoinKeyGroup(kUnusedChannel, u"#&GROUP"_s, &sign_only));
}

TEST(ShellKeyGroupRulesTest, NoKeyJoinsAGroup) {
  EXPECT_FALSE(Shell::CanJoinKeyGroup(kUnusedChannel, u"#&GROUP"_s, nullptr));
}

TEST(ShellKeyGroupRulesTest, DeletionPromptNamesTheGroup) {
  const auto text = Shell::DescribeKeyGroupDeletion("Team Alpha", {});
  EXPECT_TRUE(text.contains("Team Alpha"));
  // Nothing to warn about when no other group holds it.
  EXPECT_FALSE(text.contains("member of"));
}

TEST(ShellKeyGroupRulesTest, DeletionPromptListsEveryParentGroup) {
  const auto text =
      Shell::DescribeKeyGroupDeletion("Team Alpha", {"Ops", "Release"});
  EXPECT_TRUE(text.contains("Ops"));
  EXPECT_TRUE(text.contains("Release"));
}

TEST(ShellKeyGroupRulesTest, DeletionPromptSaysTheNoteGoesToo) {
  EXPECT_FALSE(
      Shell::DescribeKeyGroupDeletion("Team Alpha", {}).contains("note"));
  EXPECT_TRUE(Shell::DescribeKeyGroupDeletion("Team Alpha", {"Ops"}, true)
                  .endsWith("Your note on this group is deleted too."));
}

TEST(ShellKeyGroupRulesTest, DeletionPromptDoesNotEscapeTheName) {
  // The caller shows this as plain text; escaping here would double up.
  const auto text = Shell::DescribeKeyGroupDeletion("a<b>c", {});
  EXPECT_TRUE(text.contains("a<b>c"));
}

TEST(ShellKeyGroupRulesTest, ThePhonesDeletionNamesTheParentsInTheSameWords) {
  EXPECT_TRUE(Shell::DescribeKeyGroupDeletionParents({}).isEmpty());
  const auto parents =
      Shell::DescribeKeyGroupDeletionParents({"Ops", "Release"});
  EXPECT_TRUE(parents.contains("Ops, Release"));
  EXPECT_TRUE(Shell::DescribeKeyGroupDeletion("Team Alpha", {"Ops", "Release"})
                  .endsWith(parents));
}

// A key group deleted from the key manager's list, with other keys or alone,
// leaves its categories as it does from the group dialog, and the groups
// holding it are named before it goes.
TEST_P(GpgCoreEngineTest, ShellAKeyGroupDeletedFromTheListLeavesItsCategories) {
  auto& groups = KeyGroupRepository::GetInstance(Channel());
  auto& categories = KeyCategoryRepository::GetInstance(Channel());

  GpgKeyGroup child("listed child", {}, {}, {});
  const auto child_id = child.ID();
  groups.AddKeyGroup(child);
  GpgKeyGroup parent("holding parent", {}, {}, {});
  const auto parent_id = parent.ID();
  groups.AddKeyGroup(parent);
  ASSERT_TRUE(groups.AddKey2KeyGroup(parent_id, groups.KeyGroup(child_id)));
  const auto category_id = categories.AddCategory(u"Listed Work"_s);
  ASSERT_FALSE(category_id.isEmpty());
  ASSERT_TRUE(categories.AddKey2Category(category_id, child_id));

  const GpgAbstractKeyPtrList doomed{groups.KeyGroup(child_id)};
  EXPECT_EQ(Shell::KeyGroupParentNames(Channel(), doomed),
            QStringList{u"holding parent"_s});
  // A parent deleted along with it loses nothing worth naming.
  EXPECT_TRUE(
      Shell::KeyGroupParentNames(
          Channel(), {groups.KeyGroup(child_id), groups.KeyGroup(parent_id)})
          .isEmpty());

  // Not gone yet: its place stays.
  Shell::ForgetDeletedKeyGroups(Channel(), doomed);
  EXPECT_TRUE(categories.Contains(category_id, child_id));

  EXPECT_TRUE(
      KeyManagementOperation::GetInstance(Channel()).DeleteKeys(doomed));
  Shell::ForgetDeletedKeyGroups(Channel(), doomed);
  EXPECT_FALSE(categories.Contains(category_id, child_id));

  categories.Remove(category_id);
  groups.Remove(parent_id);
}

// Deleting a group by its id takes it out of every category it was put in,
// and only it: another key in the same category stays. Its parents are named
// before, so a front end can say what loses a member.
TEST_P(GpgCoreEngineTest, ShellDeleteKeyGroupLeavesOnlyItsCategories) {
  auto& groups = KeyGroupRepository::GetInstance(Channel());
  auto& categories = KeyCategoryRepository::GetInstance(Channel());

  GpgKeyGroup child("deleted child", {}, {}, {});
  const auto child_id = child.ID();
  groups.AddKeyGroup(child);
  GpgKeyGroup parent("named parent", {}, {}, {});
  const auto parent_id = parent.ID();
  groups.AddKeyGroup(parent);
  ASSERT_TRUE(groups.AddKey2KeyGroup(parent_id, groups.KeyGroup(child_id)));

  const auto work = categories.AddCategory(u"Delete Work"_s);
  const auto home = categories.AddCategory(u"Delete Home"_s);
  ASSERT_FALSE(work.isEmpty());
  ASSERT_FALSE(home.isEmpty());
  const auto cleanup = qScopeGuard([&] {
    categories.Remove(work);
    categories.Remove(home);
    groups.Remove(child_id);
    groups.Remove(parent_id);
  });
  ASSERT_TRUE(categories.AddKey2Category(work, child_id));
  ASSERT_TRUE(categories.AddKey2Category(home, child_id));
  ASSERT_TRUE(categories.AddKey2Category(work, parent_id));

  EXPECT_EQ(Shell::KeyGroupParentNames(Channel(), child_id),
            QStringList{u"named parent"_s});
  EXPECT_TRUE(Shell::KeyGroupParentNames(Channel(), parent_id).isEmpty());

  EXPECT_TRUE(Shell::DeleteKeyGroup(Channel(), child_id));
  EXPECT_EQ(groups.KeyGroup(child_id), nullptr);
  EXPECT_FALSE(categories.Contains(work, child_id));
  EXPECT_FALSE(categories.Contains(home, child_id));
  EXPECT_TRUE(categories.Contains(work, parent_id));

  // One that is not there is not deleted, and changes nothing.
  EXPECT_FALSE(Shell::DeleteKeyGroup(Channel(), child_id));
  EXPECT_TRUE(categories.Contains(work, parent_id));
}

}  // namespace GpgFrontend::Test
