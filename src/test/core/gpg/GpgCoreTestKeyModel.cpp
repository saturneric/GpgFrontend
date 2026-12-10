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

#include "GpgCoreTest.h"
#include "core/function/gpg/GpgData.h"
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/model/GFDataExchanger.h"
#include "core/model/GpgKey.h"
#include "core/utils/GpgUtils.h"
#include "shell/models/GpgKeyTableModel.h"

namespace GpgFrontend::Test {

TEST_F(GpgCoreTest, CoreInitTest) {
  auto& ctx = OpenPGPContext::GetInstance(kGpgFrontendDefaultChannel);
  ASSERT_TRUE(ctx.Good());
}

TEST_F(GpgCoreTest, GpgDataTest) {
  auto data_buff = QString(
      "cqEh8fyKWtmiXrW2zzlszJVGJrpXDDpzgP7ZELGxhfZYFi8rMrSVKDwrpFZBSWMG");

  GpgData data(data_buff.data(), data_buff.size());

  auto out_buffer = data.Read2GFBuffer();
  ASSERT_EQ(out_buffer.Size(), 64);
}

// gpg's output is read back in one piece. It was appended 4 KiB at a time,
// each append copying and wiping all read so far: 16 MiB took 12 s.
TEST_F(GpgCoreTest, GpgDataReadsLargeOutputInOnePassTest) {
  QByteArray input(16 * 1024 * 1024 + 123, Qt::Uninitialized);
  for (qsizetype i = 0; i < input.size(); ++i) {
    input[i] = static_cast<char>(i * 31 + 7);
  }
  GpgData data(input.constData(), input.size());

  QElapsedTimer timer;
  timer.start();
  auto out_buffer = data.Read2GFBuffer();
  EXPECT_LT(timer.elapsed(), 3000);

  ASSERT_EQ(out_buffer.Size(), static_cast<size_t>(input.size()));
  EXPECT_TRUE(out_buffer.ConvertToQByteArray() == input);

  // Read again from the start: the same bytes, not what is left after them.
  EXPECT_EQ(data.Read2GFBuffer().Size(), static_cast<size_t>(input.size()));

  GpgData empty;
  EXPECT_TRUE(empty.Read2GFBuffer().Empty());
}

// The data's release callback closes the exchanger. With the data holding
// the only reference, the exchanger used to be freed before that callback ran
// (an ASan build reports the use after free).
TEST_F(GpgCoreTest, GpgDataClosesItsOnlyExchangerBeforeLettingItGo) {
  auto exchanger = CreateStandardGFDataExchanger();
  const QWeakPointer<GFDataExchanger> weak = exchanger;
  {
    GpgData data(std::move(exchanger));
  }
  EXPECT_TRUE(weak.isNull());
}

TEST_F(GpgCoreTest, GpgKeyTest) {
  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKey("9490795B78F8AFE9F93BD09281704859182661FB");
  ASSERT_TRUE(key.IsGood());
  ASSERT_TRUE(key.IsPrivateKey());
  ASSERT_TRUE(key.IsHasMasterKey());

  ASSERT_FALSE(key.IsDisabled());
  ASSERT_FALSE(key.IsRevoked());

  ASSERT_EQ(key.Protocol(), "OpenPGP");

  ASSERT_EQ(key.SubKeys().size(), 2);
  ASSERT_EQ(key.UIDs().size(), 1);

  ASSERT_FALSE(key.IsHasCertCap());
  ASSERT_FALSE(key.IsHasEncrCap());
  ASSERT_FALSE(key.IsHasSignCap());
  ASSERT_FALSE(key.IsHasAuthCap());
  ASSERT_FALSE(key.IsHasActualCertCap());
  ASSERT_FALSE(key.IsHasActualEncrCap());
  ASSERT_FALSE(key.IsHasActualSignCap());
  ASSERT_FALSE(key.IsHasActualAuthCap());

  ASSERT_EQ(key.Name(), "GpgFrontendTest");
  ASSERT_TRUE(key.Comment().isEmpty());
  ASSERT_EQ(key.Email(), "gpgfrontend@gpgfrontend.pub");
  ASSERT_EQ(key.ID(), "81704859182661FB");
  ASSERT_EQ(key.Fingerprint(), "9490795B78F8AFE9F93BD09281704859182661FB");
  ASSERT_EQ(key.ExpirationTime(),
            QDateTime::fromString("2023-09-05T04:00:00Z", Qt::ISODate));
  ASSERT_EQ(key.PublicKeyAlgo(), "RSA");
  ASSERT_EQ(key.Algo(), "RSA3072");
  ASSERT_EQ(key.PrimaryKeyLength(), 3072);
  ASSERT_EQ(key.LastUpdateTime(),
            QDateTime::fromString("1970-01-01T00:00:00Z", Qt::ISODate));
  ASSERT_EQ(key.CreationTime(),
            QDateTime::fromString("2021-09-05T06:01:53Z", Qt::ISODate));

  ASSERT_EQ(key.OwnerTrust(), "Unknown");
  ASSERT_EQ(key.IsExpired(),
            key.ExpirationTime() < QDateTime::currentDateTime());
}

TEST_F(GpgCoreTest, GpgSubKeyTest) {
  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKey("9490795B78F8AFE9F93BD09281704859182661FB");
  auto s_keys = key.SubKeys();
  ASSERT_EQ(s_keys.size(), 2);

  auto& p_key = s_keys.front();

  ASSERT_EQ(p_key.ID(), "81704859182661FB");
  ASSERT_EQ(p_key.Fingerprint(), "9490795B78F8AFE9F93BD09281704859182661FB");
  ASSERT_EQ(p_key.ExpirationTime(),
            QDateTime::fromString("2023-09-05T04:00:00Z", Qt::ISODate));
  ASSERT_EQ(p_key.PublicKeyAlgo(), "RSA");
  ASSERT_EQ(p_key.Algo(), "RSA3072");
  ASSERT_EQ(p_key.KeyLength(), 3072);
  ASSERT_EQ(p_key.CreationTime(),
            QDateTime::fromString("2021-09-05T06:01:53Z", Qt::ISODate));
  ASSERT_FALSE(p_key.IsCardKey());

  auto& s_key = s_keys.back();

  ASSERT_FALSE(s_key.IsRevoked());
  ASSERT_FALSE(s_key.IsDisabled());
  ASSERT_EQ(s_key.CreationTime(),
            QDateTime::fromString("2021-09-05T06:01:53Z", Qt::ISODate));

  ASSERT_FALSE(s_key.IsCardKey());
  ASSERT_TRUE(s_key.IsPrivateKey());
  ASSERT_EQ(s_key.ID(), "2B36803235B5E25B");
  ASSERT_EQ(s_key.Fingerprint(), "50D37E8F8EE7340A6794E0592B36803235B5E25B");
  ASSERT_EQ(s_key.KeyLength(), 3072);
  ASSERT_EQ(s_key.Algo(), "RSA3072");
  ASSERT_EQ(s_key.PublicKeyAlgo(), "RSA");
  ASSERT_FALSE(s_key.IsHasCertCap());
  ASSERT_FALSE(s_key.IsHasAuthCap());
  ASSERT_FALSE(s_key.IsHasSignCap());
  ASSERT_TRUE(s_key.IsHasEncrCap());
  ASSERT_EQ(s_key.ExpirationTime(),
            QDateTime::fromString("2023-09-05T04:00:00Z", Qt::ISODate));

  ASSERT_EQ(s_key.IsExpired(),
            s_key.ExpirationTime() < QDateTime::currentDateTime());
}

// The keygrip is how a single subkey is addressed in gpg-agent, which is the
// only way GnuPG can change one subkey's passphrase on its own. It only arrives
// if the context sets GPGME_KEYLIST_MODE_WITH_KEYGRIP.
TEST_F(GpgCoreTest, GpgSubKeyKeygripTest) {
  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKey("9490795B78F8AFE9F93BD09281704859182661FB");
  auto s_keys = key.SubKeys();
  ASSERT_EQ(s_keys.size(), 2);

  QSet<QString> keygrips;
  for (const auto& s_key : s_keys) {
    auto keygrip = s_key.Keygrip();
    EXPECT_FALSE(keygrip.isEmpty())
        << "no keygrip for subkey " << s_key.Fingerprint().toStdString();
    keygrips.insert(keygrip);
  }

  // Each key has its own agent-side secret, so the keygrips must differ --
  // otherwise a per-subkey PASSWD would hit the wrong key.
  EXPECT_EQ(keygrips.size(), s_keys.size());
}

TEST_F(GpgCoreTest, GpgUIDTest) {
  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKey("9490795B78F8AFE9F93BD09281704859182661FB");
  auto uids = key.UIDs();
  ASSERT_EQ(uids.size(), 1);
  auto& uid = uids.front();

  ASSERT_EQ(uid.GetName(), "GpgFrontendTest");
  ASSERT_TRUE(uid.GetComment().isEmpty());
  ASSERT_EQ(uid.GetEmail(), "gpgfrontend@gpgfrontend.pub");
  ASSERT_EQ(uid.GetUID(), "GpgFrontendTest <gpgfrontend@gpgfrontend.pub>");
  ASSERT_FALSE(uid.GetInvalid());
  ASSERT_FALSE(uid.GetRevoked());
}

TEST_F(GpgCoreTest, GpgKeySignatureTest) {
  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKey("9490795B78F8AFE9F93BD09281704859182661FB");
  auto uids = key.UIDs();
  ASSERT_EQ(uids.size(), 1);
  auto& uid = uids.front();

  auto signatures = uid.GetSignatures();
  ASSERT_EQ(signatures->size(), 1);
  auto& signature = signatures->front();

  ASSERT_EQ(signature.GetName(), "GpgFrontendTest");
  ASSERT_TRUE(signature.GetComment().isEmpty());
  ASSERT_EQ(signature.GetEmail(), "gpgfrontend@gpgfrontend.pub");
  ASSERT_EQ(signature.GetKeyID(), "81704859182661FB");
  ASSERT_EQ(signature.GetPubkeyAlgo(), "RSA");

  ASSERT_FALSE(signature.IsRevoked());
  ASSERT_FALSE(signature.IsInvalid());
  ASSERT_TRUE(signature.GetStatus().Ok());
  ASSERT_EQ(signature.GetUID(),
            "GpgFrontendTest <gpgfrontend@gpgfrontend.pub>");
}

TEST_F(GpgCoreTest, GpgKeyGetterTest) {
  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKeyPtr("9490795B78F8AFE9F93BD09281704859182661FB");
  ASSERT_TRUE(key != nullptr);
  auto keys = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel).Fetch();

  EXPECT_GT(keys.size(), 0);
  ASSERT_TRUE(std::find(keys.begin(), keys.end(), key) != keys.end());
}

// GPGME exposes no key version, so it is derived: a 40-hex (SHA-1)
// fingerprint can only belong to a v4 key, which settles it without exporting
// or parsing anything. Every fixture key is v4.
TEST_F(GpgCoreTest, GpgKeyVersionIsDerivedFromTheFingerprint) {
  auto& repo = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel);

  auto key = repo.GetKeyPtr("9490795B78F8AFE9F93BD09281704859182661FB");
  ASSERT_TRUE(key != nullptr);
  ASSERT_EQ(key->Fingerprint().size(), 40);

  // the model itself still cannot answer -- this is the gap being filled
  EXPECT_EQ(key->KeyVersion(), 0);
  EXPECT_EQ(repo.GetKeyVersion(key->Fingerprint()), 4);

  // second call comes from the memo and must agree
  EXPECT_EQ(repo.GetKeyVersion(key->Fingerprint()), 4);
}

TEST_F(GpgCoreTest, GpgKeyVersionOfEveryKeyInTheKeyringIsKnown) {
  auto& repo = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel);

  auto keys = repo.Fetch();
  ASSERT_GT(keys.size(), 0);

  for (const auto& key : keys) {
    EXPECT_EQ(repo.GetKeyVersion(key->Fingerprint()), 4)
        << "key " << key->ID().toStdString() << " reported no version";
  }
}

// A fingerprint that belongs to no key must not be guessed at from its length
// alone -- but a 40-hex one still can be, because only v4 uses SHA-1.
TEST_F(GpgCoreTest, GpgKeyVersionOfAMalformedFingerprintIsUnknown) {
  auto& repo = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel);

  EXPECT_EQ(repo.GetKeyVersion(""), 0);
  EXPECT_EQ(repo.GetKeyVersion("81704859182661FB"), 0);  // key id, not a fpr
  EXPECT_EQ(repo.GetKeyVersion(QString(64, 'A')), 0);    // v5/v6 length, no key
}

TEST_F(GpgCoreTest, GpgKeyTableModelCheckedKeyIdsRoundTrip) {
  auto model = MakeGpgKeyTableModel(kGpgFrontendDefaultChannel);
  ASSERT_TRUE(model != nullptr);

  const auto rows = model->rowCount({});
  ASSERT_GT(rows, 0);
  ASSERT_TRUE(model->GetCheckedKeyIds().isEmpty());

  const auto id = model->GetAllKeys().front()->ID();
  model->SetCheckedKeyIds({id});

  ASSERT_EQ(model->GetCheckedKeyIds(), QStringList{id});
  ASSERT_EQ(model->data(model->index(0, 0, {}), Qt::CheckStateRole).toInt(),
            Qt::Checked);
}

TEST_F(GpgCoreTest, GpgKeyTableModelCheckedKeyIdsReplacesAndIgnoresUnknown) {
  auto model = MakeGpgKeyTableModel(kGpgFrontendDefaultChannel);
  ASSERT_TRUE(model != nullptr);
  ASSERT_GT(model->rowCount({}), 0);

  const auto id = model->GetAllKeys().front()->ID();
  model->SetCheckedKeyIds({id});
  ASSERT_EQ(model->GetCheckedKeyIds().size(), 1);

  // A later call defines the whole checked set, and ids that are not in the
  // model (a key deleted between sessions) are ignored rather than reported.
  model->SetCheckedKeyIds({"NOTAREALKEYID000"});
  ASSERT_TRUE(model->GetCheckedKeyIds().isEmpty());
  ASSERT_EQ(model->data(model->index(0, 0, {}), Qt::CheckStateRole).toInt(),
            Qt::Unchecked);
}

// Single-recipient mode: checking a key must drop every other one, so a
// recipient left over from the last message never rides along on the next.
TEST_F(GpgCoreTest, GpgKeyTableModelExclusiveCheckKeepsOne) {
  auto model = MakeGpgKeyTableModel(kGpgFrontendDefaultChannel);
  ASSERT_TRUE(model != nullptr);
  ASSERT_GE(model->rowCount({}), 2);
  ASSERT_FALSE(model->IsExclusiveCheck());

  model->SetExclusiveCheck(true);
  ASSERT_TRUE(model->IsExclusiveCheck());

  const auto a = model->index(0, 0, {});
  const auto b = model->index(1, 0, {});
  ASSERT_TRUE(model->setData(a, Qt::Checked, Qt::CheckStateRole));
  ASSERT_TRUE(model->setData(b, Qt::Checked, Qt::CheckStateRole));

  ASSERT_EQ(model->GetCheckedKeyIds(),
            QStringList{model->GetAllKeys().at(1)->ID()});
  ASSERT_EQ(model->data(a, Qt::CheckStateRole).toInt(), Qt::Unchecked);
  ASSERT_EQ(model->data(b, Qt::CheckStateRole).toInt(), Qt::Checked);
}

TEST_F(GpgCoreTest, GpgKeyTableModelExclusiveUncheckLeavesNone) {
  auto model = MakeGpgKeyTableModel(kGpgFrontendDefaultChannel);
  ASSERT_TRUE(model != nullptr);
  ASSERT_GT(model->rowCount({}), 0);

  model->SetExclusiveCheck(true);
  const auto a = model->index(0, 0, {});
  ASSERT_TRUE(model->setData(a, Qt::Checked, Qt::CheckStateRole));
  ASSERT_TRUE(model->setData(a, Qt::Unchecked, Qt::CheckStateRole));

  ASSERT_TRUE(model->GetCheckedKeyIds().isEmpty());
}

// A remembered multi-key working set is cut down to one key on restore.
TEST_F(GpgCoreTest, GpgKeyTableModelExclusiveSetCheckedKeyIdsKeepsFirst) {
  auto model = MakeGpgKeyTableModel(kGpgFrontendDefaultChannel);
  ASSERT_TRUE(model != nullptr);
  ASSERT_GE(model->rowCount({}), 2);

  QStringList all;
  for (const auto& key : model->GetAllKeys()) all.append(key->ID());

  model->SetExclusiveCheck(true);
  model->SetCheckedKeyIds(all);

  ASSERT_EQ(model->GetCheckedKeyIds(), QStringList{all.front()});
}

// Turning the mode on while several keys are checked must not leave the old
// multi-selection behind.
TEST_F(GpgCoreTest, GpgKeyTableModelEnablingExclusiveCollapsesExisting) {
  auto model = MakeGpgKeyTableModel(kGpgFrontendDefaultChannel);
  ASSERT_TRUE(model != nullptr);
  ASSERT_GE(model->rowCount({}), 2);

  QStringList all;
  for (const auto& key : model->GetAllKeys()) all.append(key->ID());

  model->SetCheckedKeyIds(all);
  ASSERT_EQ(model->GetCheckedKeyIds().size(), all.size());

  int emitted = 0;
  QObject::connect(model.get(), &GpgKeyTableModel::dataChanged,
                   [&emitted]() { ++emitted; });
  model->SetExclusiveCheck(true);

  ASSERT_EQ(model->GetCheckedKeyIds(), QStringList{all.front()});
  ASSERT_EQ(emitted, 1);
}

// The default stays plain multi-check, and switching the mode off again
// restores it.
TEST_F(GpgCoreTest, GpgKeyTableModelNonExclusiveAllowsMany) {
  auto model = MakeGpgKeyTableModel(kGpgFrontendDefaultChannel);
  ASSERT_TRUE(model != nullptr);
  ASSERT_GE(model->rowCount({}), 2);

  ASSERT_TRUE(
      model->setData(model->index(0, 0, {}), Qt::Checked, Qt::CheckStateRole));
  ASSERT_TRUE(
      model->setData(model->index(1, 0, {}), Qt::Checked, Qt::CheckStateRole));
  ASSERT_EQ(model->GetCheckedKeyIds().size(), 2);

  // On collapses to the first key; off keeps that, then allows many again.
  model->SetExclusiveCheck(true);
  model->SetExclusiveCheck(false);
  ASSERT_EQ(model->GetCheckedKeyIds().size(), 1);

  ASSERT_TRUE(
      model->setData(model->index(1, 0, {}), Qt::Checked, Qt::CheckStateRole));
  ASSERT_EQ(model->GetCheckedKeyIds().size(), 2);
}

// The Expire Date column was inserted between Create Date and Algorithm. This
// guards both the header order and the renumbering of every column after it.
TEST_F(GpgCoreTest, GpgKeyTableModelExpireColumnLayout) {
  auto model = MakeGpgKeyTableModel(kGpgFrontendDefaultChannel);
  ASSERT_TRUE(model != nullptr);

  ASSERT_EQ(model->columnCount({}), 13);

  auto header = [&](int col) {
    return model->headerData(col, Qt::Horizontal, Qt::DisplayRole).toString();
  };
  EXPECT_EQ(header(7), QObject::tr("Create Date"));
  EXPECT_EQ(header(8), QObject::tr("Expire Date"));
  EXPECT_EQ(header(9), QObject::tr("Algorithm"));
  EXPECT_EQ(header(10), QObject::tr("Subkey(s)"));
  EXPECT_EQ(header(11), QObject::tr("Comment"));
  // Status was *appended*, deliberately: inserting it would have shifted every
  // column after it and invalidated the persisted column widths, which are
  // keyed by source column index.
  EXPECT_EQ(header(12), QObject::tr("Status"));
}

// A key that carries an actual expiry renders the formatted date, and the
// columns after the insertion point still return the right values.
TEST_F(GpgCoreTest, GpgKeyTableModelExpireColumnData) {
  auto model = MakeGpgKeyTableModel(kGpgFrontendDefaultChannel);
  ASSERT_TRUE(model != nullptr);

  const auto rows = model->rowCount({});
  int target_row = -1;
  for (int r = 0; r < rows; ++r) {
    if (model->data(model->index(r, 6, {}), Qt::DisplayRole).toString() ==
        "81704859182661FB") {
      target_row = r;
      break;
    }
  }
  ASSERT_GE(target_row, 0);

  auto cell = [&](int col) {
    return model->data(model->index(target_row, col, {}), Qt::DisplayRole)
        .toString();
  };

  // The column shows the local date, as the key's expiry is a local time.
  const auto expected = QLocale().toString(
      QDateTime::fromString("2023-09-05T04:00:00Z", Qt::ISODate).toLocalTime(),
      "yyyy-MM-dd");
  EXPECT_EQ(cell(8), expected);
  EXPECT_NE(cell(8), QObject::tr("Never"));
  // Renumbering guard: Algorithm and Comment must still land where expected.
  EXPECT_EQ(cell(9), "RSA3072");
  EXPECT_TRUE(cell(11).isEmpty());
}

// SubKeys() lists the primary key first. The Subkey(s) column counted it, and
// its tooltip listed the primary's own ID as a subkey; the key tree leaves it
// out.
TEST_F(GpgCoreTest, GpgKeyTableModelSubkeysLeaveOutThePrimary) {
  auto model = MakeGpgKeyTableModel(kGpgFrontendDefaultChannel);
  ASSERT_TRUE(model != nullptr);

  int target_row = -1;
  for (int r = 0; r < model->rowCount({}); ++r) {
    if (model->data(model->index(r, 6, {}), Qt::DisplayRole).toString() ==
        "81704859182661FB") {
      target_row = r;
      break;
    }
  }
  ASSERT_GE(target_row, 0);
  // The primary key and one subkey.
  const auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                       .GetKey("9490795B78F8AFE9F93BD09281704859182661FB");
  ASSERT_EQ(key.SubKeys().size(), 2);
  const auto subkey_id = key.SubKeys().at(1).ID();

  const auto index = model->index(target_row, 10, {});
  EXPECT_EQ(model->data(index, Qt::DisplayRole).toInt(), 1);
  EXPECT_EQ(model->data(index, GpgKeyTableModel::kSortKeyRole).toInt(), 1);

  const auto tooltip = model->data(index, Qt::ToolTipRole).toString();
  EXPECT_TRUE(tooltip.contains(subkey_id)) << tooltip.toStdString();
  EXPECT_FALSE(tooltip.contains(u"- ID: 81704859182661FB"_s))
      << tooltip.toStdString();
}

// Key status used to be conveyed by the row background tint alone: not
// readable by a screen reader, not sortable, and expired and revoked shared one
// colour. The Status column says it in words.
TEST_F(GpgCoreTest, GpgKeyTableModelStatusColumnIsNeverBlank) {
  auto model = MakeGpgKeyTableModel(kGpgFrontendDefaultChannel);
  ASSERT_TRUE(model != nullptr);

  const auto rows = model->rowCount({});
  ASSERT_GT(rows, 0);

  for (int r = 0; r < rows; ++r) {
    const auto status =
        model->data(model->index(r, 12, {}), Qt::DisplayRole).toString();
    EXPECT_FALSE(status.isEmpty()) << "row " << r << " has no status";
  }
}

// The columns whose display text does not sort the way a reader expects expose
// a comparable value instead; the proxy sorts on that.
TEST_F(GpgCoreTest, GpgKeyTableModelExposesSortKeysForTheAwkwardColumns) {
  auto model = MakeGpgKeyTableModel(kGpgFrontendDefaultChannel);
  ASSERT_TRUE(model != nullptr);
  ASSERT_GT(model->rowCount({}), 0);

  auto sort_key = [&](int col) {
    return model->data(model->index(0, col, {}),
                       GpgKeyTableModel::kSortKeyRole);
  };

  // Trust: a level, not the translated word shown in the cell.
  EXPECT_TRUE(sort_key(5).isValid());
  // Create and expire dates: real QDateTimes, so they order chronologically.
  // userType() rather than typeId(): the latter is Qt 6 only.
  EXPECT_EQ(sort_key(7).userType(), QMetaType::QDateTime);
  EXPECT_EQ(sort_key(8).userType(), QMetaType::QDateTime);
  // Subkey count: a number, so "10" does not sort before "2".
  EXPECT_TRUE(sort_key(10).isValid());
  // Status: ranked by severity rather than alphabetically.
  EXPECT_TRUE(sort_key(12).isValid());

  // Columns that already sort correctly as text leave the role unset, and
  // lessThan() falls back to the display value for them.
  EXPECT_FALSE(sort_key(2).isValid());
  EXPECT_FALSE(sort_key(3).isValid());
}

// "Never" is not a date and as text lands wherever the alphabet puts it; the
// model reports a sentinel far past any real expiry so those keys gather at the
// end of an ascending sort.
TEST_F(GpgCoreTest, GpgKeyTableModelNeverExpiresSortsAfterRealExpiries) {
  auto model = MakeGpgKeyTableModel(kGpgFrontendDefaultChannel);
  ASSERT_TRUE(model != nullptr);

  const auto rows = model->rowCount({});
  QDateTime never_key;
  QDateTime dated_key;

  for (int r = 0; r < rows; ++r) {
    const auto index = model->index(r, 8, {});
    const auto shown = model->data(index, Qt::DisplayRole).toString();
    const auto key =
        model->data(index, GpgKeyTableModel::kSortKeyRole).toDateTime();

    if (shown == QObject::tr("Never")) {
      never_key = key;
    } else if (!dated_key.isValid()) {
      dated_key = key;
    }
  }

  if (never_key.isValid() && dated_key.isValid()) {
    EXPECT_GT(never_key, dated_key);
  }
}

}  // namespace GpgFrontend::Test