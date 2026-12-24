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

#include "GpgKeyTableModel.h"

#include <QColor>

#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgKeyGroup.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/MemoryUtils.h"
#include "shell/models/KeySearchMatcher.h"
#include "shell/present/KeyPresentation.h"
#include "shell/present/KeyStatus.h"

namespace GpgFrontend {

namespace {

/// @p key's subkeys, without the primary key SubKeys() lists first: the key
/// tree leaves it out as well, and its own row already stands for it.
auto SubkeysOf(const GpgKey *key) -> QList<GpgSubKey> {
  auto s_keys = key->SubKeys();
  s_keys.removeIf(
      [key](const GpgSubKey &s_key) { return s_key.ID() == key->ID(); });
  return s_keys;
}

}  // namespace

GpgKeyTableModel::GpgKeyTableModel(int channel,
                                   const GpgAbstractKeyPtrList &keys,
                                   QObject *parent)
    : QAbstractTableModel(parent),
      // In Column order.
      column_headers_({/*Select*/ QString(), tr("Type"), tr("Name"),
                       tr("Email Address"), tr("Usage"), tr("Trust"),
                       tr("Key ID"), tr("Create Date"), tr("Expire Date"),
                       tr("Algorithm"), tr("Subkey(s)"), tr("Comment"),
                       tr("Status")}),
      gpg_context_channel_(channel) {
  for (const auto &key : keys) {
    cached_items_.push_back(GpgKeyTableItem(key));
    nicknames_.push_back(Shell::KeyNickname(channel, key.get()));
  }
}

auto GpgKeyTableModel::index(int row, int column,
                             const QModelIndex &parent) const -> QModelIndex {
  if (!hasIndex(row, column, parent) || parent.isValid()) return {};
  return createIndex(row, column,
                     static_cast<const void *>(&cached_items_[row]));
}

auto GpgKeyTableModel::rowCount(const QModelIndex &parent) const -> int {
  // A table: no row has rows under it.
  if (parent.isValid()) return 0;
  return static_cast<int>(cached_items_.size());
}

auto GpgKeyTableModel::columnCount(const QModelIndex &parent) const -> int {
  if (parent.isValid()) return 0;
  return static_cast<int>(column_headers_.size());
}

auto GpgKeyTableModel::table_data_by_gpg_key(const QModelIndex &index,
                                             const GpgAbstractKeyPtr &key) const
    -> QVariant {
  if (key->KeyType() != GpgAbstractKeyType::kGPG_KEY) return {};
  auto *gpg_key = dynamic_cast<GpgKey *>(key.get());
  if (gpg_key == nullptr) return {};

  switch (index.column()) {
    case kSELECT_COLUMN: {
      return index.row();
    }
    case kTYPE_COLUMN: {
      return Shell::KeyTypeMark(Shell::KeySecretStateOf(gpg_key));
    }
    case kNAME_COLUMN: {
      // The user's own name for it; the tooltip then has the key's.
      const auto nickname = Shell::KeyNickname(gpg_context_channel_, gpg_key);
      return nickname.isEmpty() ? key->Name() : nickname;
    }
    case kEMAIL_ADDRESS_COLUMN: {
      return key->Email();
    }
    case kUSAGE_COLUMN: {
      return Shell::CapabilityLetters(Shell::KeyCapabilitiesOf(gpg_key));
    }
    case kOWNER_TRUST_COLUMN: {
      return gpg_key->OwnerTrust();
    }
    case kKEY_ID_COLUMN: {
      return key->ID();
    }
    case kCREATE_DATE_COLUMN: {
      return QLocale().toString(key->CreationTime(), "yyyy-MM-dd");
    }
    case kEXPIRE_DATE_COLUMN: {
      return IsKeyNeverExpires(key.get())
                 ? tr("Never")
                 : QLocale().toString(key->ExpirationTime(), "yyyy-MM-dd");
    }
    case kALGO_COLUMN: {
      return key->Algo();
    }
    case kSUBKEYS_NUMBER_COLUMN: {
      return static_cast<int>(SubkeysOf(gpg_key).size());
    }
    case kCOMMENT_COLUMN: {
      return key->Comment();
    }
    case kSTATUS_COLUMN: {
      return DescribeKeyStatus(GetKeyStatus(key.get()));
    }
    default:
      return {};
  }
}

auto GpgKeyTableModel::table_data_by_gpg_key_group(
    const QModelIndex &index, const GpgAbstractKeyPtr &key) const -> QVariant {
  if (key->KeyType() != GpgAbstractKeyType::kGPG_KEYGROUP) return {};

  switch (index.column()) {
    case kSELECT_COLUMN: {
      return index.row();
    }
    case kTYPE_COLUMN: {
      return "group";
    }
    case kNAME_COLUMN: {
      return key->Name();
    }
    case kEMAIL_ADDRESS_COLUMN: {
      return key->Email();
    }
    case kUSAGE_COLUMN: {
      return Shell::CapabilityLetters(Shell::KeyCapabilitiesOf(key.get()));
    }
    case kOWNER_TRUST_COLUMN: {
      const auto gpg_keys = ConvertKey2GpgKeyList(gpg_context_channel_, {key});

      QString owner_trust;
      for (const auto &gpg_key : gpg_keys) {
        const auto key_trust = gpg_key->OwnerTrust();
        if (owner_trust.isEmpty()) owner_trust = key_trust;
        if (owner_trust != key_trust) owner_trust = "*";
        if (owner_trust == "*") break;
      }
      return owner_trust.isEmpty() ? "/" : owner_trust;
    }
    case kKEY_ID_COLUMN: {
      return key->ID();
    }
    case kCREATE_DATE_COLUMN: {
      return QLocale().toString(key->CreationTime(), "yyyy-MM-dd");
    }
    case kEXPIRE_DATE_COLUMN: {
      return IsKeyNeverExpires(key.get())
                 ? tr("Never")
                 : QLocale().toString(key->ExpirationTime(), "yyyy-MM-dd");
    }
    case kALGO_COLUMN: {
      return key->Algo();
    }
    case kSUBKEYS_NUMBER_COLUMN: {
      auto *key_group = dynamic_cast<GpgKeyGroup *>(key.get());
      if (key_group == nullptr) return {};

      return static_cast<int>(key_group->KeyIds().size());
    }
    case kCOMMENT_COLUMN: {
      return key->Comment();
    }
    case kSTATUS_COLUMN: {
      return DescribeKeyStatus(GetKeyStatus(key.get()));
    }
    default:
      return {};
  }
}

auto GpgKeyTableModel::sort_key_by_key(const QModelIndex &index,
                                       const GpgAbstractKeyPtr &key) const
    -> QVariant {
  auto *gpg_key = key->KeyType() == GpgAbstractKeyType::kGPG_KEY
                      ? dynamic_cast<GpgKey *>(key.get())
                      : nullptr;

  switch (index.column()) {
    case kOWNER_TRUST_COLUMN: {
      // The column shows a translated word, so sorting its text would order
      // keys differently in every language.
      if (gpg_key != nullptr) return gpg_key->OwnerTrustLevel();

      QList<int> levels;
      for (const auto &member :
           ConvertKey2GpgKeyList(gpg_context_channel_, {key})) {
        levels.push_back(member->OwnerTrustLevel());
      }
      return AggregateOwnerTrustRank(levels);
    }
    case kCREATE_DATE_COLUMN: {
      return key->CreationTime();
    }
    case kEXPIRE_DATE_COLUMN: {
      // "Never" is not a date, and as text it lands wherever the alphabet puts
      // it. A sentinel far past any real expiry keeps those keys together at
      // the end of an ascending sort, which is where a reader looks for them.
      return IsKeyNeverExpires(key.get())
                 ? QDateTime(QDate(9999, 1, 1), QTime(0, 0))
                 : key->ExpirationTime();
    }
    case kSUBKEYS_NUMBER_COLUMN: {
      // Already an int in the display role, but going through the text would
      // put "10" before "2".
      if (gpg_key != nullptr) {
        return static_cast<int>(SubkeysOf(gpg_key).size());
      }
      auto *key_group = dynamic_cast<GpgKeyGroup *>(key.get());
      return key_group != nullptr ? static_cast<int>(key_group->KeyIds().size())
                                  : 0;
    }
    case kSTATUS_COLUMN: {
      return KeyStatusSortRank(GetKeyStatus(key.get()));
    }
    default:
      return {};
  }
}

auto GpgKeyTableModel::tooltip_note_lines(const GpgAbstractKey *key) const
    -> QStringList {
  // Never the first line of a tooltip: that is the one Qt reads to tell rich
  // text from plain.
  QStringList lines;
  for (const auto &note : KeySearchNotes(gpg_context_channel_, key)) {
    lines << tr("Note") + ": " + Shell::KeyNoteExcerpt(note);
  }
  return lines;
}

auto GpgKeyTableModel::table_tooltip_by_gpg_key(const QModelIndex & /*index*/,
                                                const GpgKey *key) const
    -> QVariant {
  QStringList tooltip_lines;

  tooltip_lines << tr("ID") + ": " + key->ID();
  if (!key->Name().isEmpty() &&
      !Shell::KeyNickname(gpg_context_channel_, key).isEmpty()) {
    // The list shows the nickname in its place.
    tooltip_lines << tr("Name") + ": " + key->Name();
  }
  tooltip_lines << tr("Algo") + ": " + key->Algo();
  tooltip_lines << tr("Usage") + ": " +
                       Shell::CapabilityLetters(Shell::KeyCapabilitiesOf(key));
  tooltip_lines << tr("Trust") + ": " + key->OwnerTrust();
  tooltip_lines << tr("Comment") + ": " +
                       (key->Comment().isEmpty() ? "<" + tr("No Comment") + ">"
                                                 : key->Comment());

  tooltip_lines << tooltip_note_lines(key);

  const auto s_keys = SubkeysOf(key);
  if (!s_keys.empty()) {
    tooltip_lines << "";
    tooltip_lines << tr("SubKeys (up to 8):");

    int count = 0;
    for (const auto &s_key : s_keys) {
      if (count++ >= 8) break;
      const auto usages =
          Shell::CapabilityLetters(Shell::KeyCapabilitiesOf(&s_key));
      tooltip_lines << "  - " + tr("ID: %1 | Algo: %2 | Usage: %3")
                                    .arg(s_key.ID())
                                    .arg(s_key.Algo())
                                    .arg(usages.trimmed());
    }
  }

  return tooltip_lines.join("\n");
}

auto GpgKeyTableModel::data(const QModelIndex &index, int role) const
    -> QVariant {
  if (!index.isValid() || cached_items_.empty()) return {};

  auto *i = index.isValid()
                ? static_cast<GpgKeyTableItem *>(index.internalPointer())
                : nullptr;
  if (i == nullptr) return {};

  if (role == Qt::CheckStateRole) {
    if (index.column() == kSELECT_COLUMN) {
      return i->Checked() ? Qt::Checked : Qt::Unchecked;
    }
  }

  if (role == Qt::DisplayRole) {
    auto *key = i->Key();
    auto p_key = GpgAbstractKeyPtr(key, [](GpgAbstractKey *) {});
    switch (key->KeyType()) {
      case GpgAbstractKeyType::kGPG_KEY:
        return table_data_by_gpg_key(index, p_key);
      case GpgAbstractKeyType::kGPG_KEYGROUP:
        return table_data_by_gpg_key_group(index, p_key);
      case GpgAbstractKeyType::kNONE:
      case GpgAbstractKeyType::kGPG_SUBKEY:
        return {};
    }
  }

  if (role == kSortKeyRole) {
    auto *key = i->Key();
    auto p_key = GpgAbstractKeyPtr(key, [](GpgAbstractKey *) {});
    return sort_key_by_key(index, p_key);
  }

  if (role == Qt::TextAlignmentRole) {
    switch (index.column()) {
      case kSELECT_COLUMN:
      case kTYPE_COLUMN:
      case kUSAGE_COLUMN:
      case kOWNER_TRUST_COLUMN:
      case kKEY_ID_COLUMN:
      case kCREATE_DATE_COLUMN:
      case kEXPIRE_DATE_COLUMN:
      case kSUBKEYS_NUMBER_COLUMN:
      case kSTATUS_COLUMN:
        return Qt::AlignCenter;
      default:
        return {};
    }
  }

  if (role == Qt::ToolTipRole) {
    auto *const key = i->Key();
    switch (key->KeyType()) {
      case GpgAbstractKeyType::kGPG_KEY:
        return table_tooltip_by_gpg_key(index, dynamic_cast<GpgKey *>(key));
      case GpgAbstractKeyType::kGPG_KEYGROUP: {
        // Nothing to say about a group but the user's own words on it.
        const auto note = tooltip_note_lines(key);
        if (note.isEmpty()) return {};
        return (QStringList{tr("ID") + ": " + key->ID()} + note).join("\n");
      }
      case GpgAbstractKeyType::kNONE:
      case GpgAbstractKeyType::kGPG_SUBKEY:
        return {};
    }
  }

  if (role == Qt::BackgroundRole) {
    // Driven by the same classification as the Status column, so the tint and
    // the column can never disagree about a key.
    switch (GetKeyStatus(i->Key())) {
      case GpgKeyStatus::kDisabled:
        return QColorConstants::DarkRed;
      case GpgKeyStatus::kRevoked:
      case GpgKeyStatus::kExpired:
        return QColorConstants::DarkYellow;
      case GpgKeyStatus::kExpiringSoon:
        // A key that is merely about to lapse is still fully usable, so it
        // gets a quieter tint than the already-broken ones above.
        return QColor(0x8A, 0x6D, 0x1F);
      case GpgKeyStatus::kOk:
        return {};
    }
    return {};
  }

  return {};
}

void GpgKeyTableModel::RefreshNames() {
  for (int row = 0; row < rowCount({}); ++row) {
    auto nickname =
        Shell::KeyNickname(gpg_context_channel_, cached_items_[row].Key());
    if (nickname == nicknames_[row]) continue;
    nicknames_[row] = std::move(nickname);
    const auto at = index(row, kNAME_COLUMN, {});
    emit dataChanged(at, at, {Qt::DisplayRole, Qt::ToolTipRole});
  }
}

auto GpgKeyTableModel::headerData(int section, Qt::Orientation orientation,
                                  int role) const -> QVariant {
  if (role == Qt::DisplayRole) {
    if (orientation == Qt::Horizontal) {
      return column_headers_.value(section);
    }
  }
  return {};
}

auto GpgKeyTableModel::flags(const QModelIndex &index) const -> Qt::ItemFlags {
  if (!index.isValid()) return Qt::NoItemFlags;

  if (index.column() == kSELECT_COLUMN) {
    return Qt::ItemIsUserCheckable | Qt::ItemIsSelectable | Qt::ItemIsEnabled;
  }

  return Qt::ItemIsSelectable | Qt::ItemIsEnabled;
}

auto GpgKeyTableModel::setData(const QModelIndex &index, const QVariant &value,
                               int role) -> bool {
  if (!index.isValid() || index.column() != kSELECT_COLUMN ||
      role != Qt::CheckStateRole) {
    return false;
  }

  auto *i = static_cast<GpgKeyTableItem *>(index.internalPointer());
  if (i == nullptr) return false;

  const bool state = (value.toInt() == Qt::Checked);
  if (i->Checked() == state) return false;
  i->SetChecked(state);

  if (exclusive_check_ && state && uncheck_all_except(i)) {
    emit_all_check_state_changed();
    return true;
  }

  emit dataChanged(index, index, {Qt::CheckStateRole});
  return true;
}

auto GpgKeyTableModel::GetAllKeys() const -> GpgAbstractKeyPtrList {
  GpgAbstractKeyPtrList keys;
  for (const auto &i : cached_items_) {
    keys.push_back(i.SharedKey());
  }
  return keys;
}

auto GpgKeyTableModel::GetCheckedKeyIds() const -> QStringList {
  QStringList ids;
  for (const auto &i : cached_items_) {
    if (!i.Checked()) continue;

    auto *key = i.Key();
    if (key == nullptr) continue;

    ids.append(key->ID());
  }
  return ids;
}

void GpgKeyTableModel::SetCheckedKeyIds(const QStringList &ids) {
  const auto wanted = QSet<QString>(ids.begin(), ids.end());

  bool changed = false;
  bool matched = false;
  for (auto &i : cached_items_) {
    auto *key = i.Key();
    bool state = key != nullptr && wanted.contains(key->ID());
    if (exclusive_check_ && state && matched) state = false;
    matched = matched || state;
    if (i.Checked() == state) continue;

    i.SetChecked(state);
    changed = true;
  }

  if (changed) emit_all_check_state_changed();
}

void GpgKeyTableModel::SetExclusiveCheck(bool exclusive) {
  exclusive_check_ = exclusive;
  if (!exclusive_check_) return;

  const GpgKeyTableItem *first = nullptr;
  for (const auto &i : cached_items_) {
    if (!i.Checked()) continue;
    first = &i;
    break;
  }

  if (first != nullptr && uncheck_all_except(first)) {
    emit_all_check_state_changed();
  }
}

auto GpgKeyTableModel::IsExclusiveCheck() const -> bool {
  return exclusive_check_;
}

auto GpgKeyTableModel::uncheck_all_except(const GpgKeyTableItem *keep) -> bool {
  bool changed = false;
  for (auto &i : cached_items_) {
    if (&i == keep || !i.Checked()) continue;
    i.SetChecked(false);
    changed = true;
  }
  return changed;
}

void GpgKeyTableModel::emit_all_check_state_changed() {
  if (cached_items_.empty()) return;

  emit dataChanged(index(0, 0, {}),
                   index(static_cast<int>(cached_items_.size()) - 1, 0, {}),
                   {Qt::CheckStateRole});
}

auto GpgKeyTableModel::GetGpgContextChannel() const -> int {
  return gpg_context_channel_;
}

GpgKeyTableItem::GpgKeyTableItem(GpgAbstractKeyPtr key)
    : key_(std::move(key)) {}

GpgKeyTableItem::GpgKeyTableItem(const GpgKeyTableItem &) = default;

auto GpgKeyTableItem::Key() const -> GpgAbstractKey * { return key_.get(); }

auto GpgKeyTableItem::SharedKey() const -> GpgAbstractKeyPtr { return key_; }

void GpgKeyTableItem::SetChecked(bool checked) { checked_ = checked; }

auto GpgKeyTableItem::Checked() const -> bool { return checked_; }

auto MakeGpgKeyTableModel(int channel) -> QSharedPointer<GpgKeyTableModel> {
  return SecureCreateSharedObject<GpgKeyTableModel>(
      channel, AbstractKeyRepository::GetInstance(channel).Fetch(), nullptr);
}

}  // namespace GpgFrontend
