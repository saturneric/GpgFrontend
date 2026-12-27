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

#include "GpgOpenPGPCard.h"

#include "core/utils/CommonUtils.h"

namespace GpgFrontend {

namespace {

/// The bytes of a status line's value: scdaemon writes a space as `+`, and
/// what else would end or split the line as `%XX`.
auto Unescaped(const QString& value) -> QByteArray {
  return QByteArray::fromPercentEncoding(value.toUtf8().replace('+', ' '));
}

/// The same as text to show: a card holds whatever was written to it.
auto Text(const QString& value) -> QString {
  auto text = QString::fromUtf8(Unescaped(value));
  text.removeIf([](QChar c) { return c.category() == QChar::Other_Control; });
  return text;
}

}  // namespace

void GpgFrontend::GpgOpenPGPCard::parse_card_info(const QString& name,
                                                  const QString& value) {
  if (name == "APPVERSION") {
    app_version = ParseHexEncodedVersionTuple(value);
  } else if (name == "CARDTYPE") {
    card_type = value;
  } else if (name == "CARDVERSION") {
    card_version = ParseHexEncodedVersionTuple(value);
  } else if (name == "DISP-NAME") {
    auto list = Text(value).split(u"<<"_s, Qt::SkipEmptyParts);
    std::reverse(list.begin(), list.end());
    card_holder =
        list.join(QLatin1Char(' ')).replace(QLatin1Char('<'), QLatin1Char(' '));
  } else if (name == "KEYPAIRINFO" || name == "KEY-FPR" || name == "KEY-TIME") {
    parse_card_key_info(name, value);
  } else if (name == "MANUFACTURER") {
    manufacturer_id = value.section(QLatin1Char(' '), 0, 0).toInt();
    manufacturer = Text(value.section(QLatin1Char(' '), 1));
  } else if (name == "DISP-SEX") {
    holder_sex = value == "1"   ? GpgCardHolderSex::kMale
                 : value == "2" ? GpgCardHolderSex::kFemale
                                : GpgCardHolderSex::kUnknown;
  } else if (name == "CHV-STATUS") {
    parse_chv_status(value);
  } else if (name == "SIG-COUNTER") {
    sig_counter = value.trimmed().toInt();
  } else if (name == "EXTCAP") {
    parse_ext_capability(value);
  } else if (name == "KDF") {
    parse_kdf_status(value);
  } else if (name.startsWith("UIF-")) {
    parse_uif(name, value);
  } else {
    additional_card_infos.insert(name, Text(value));
  }

  reader = additional_card_infos.value("READER");
  serial_number = additional_card_infos.value("SERIALNO");
  app_type = additional_card_infos.value("APPTYPE");
  display_language = additional_card_infos.value("DISP-LANG");
}

GpgOpenPGPCard::GpgOpenPGPCard(const QStringList& status) : good(true) {
  for (const QString& line : status) {
    auto tokens = line.split(' ', Qt::SkipEmptyParts);
    auto name = tokens.value(0);
    auto value = tokens.mid(1).join(' ');

    parse_card_info(name, value);
  }
}

void GpgOpenPGPCard::parse_chv_status(const QString& value) {
  auto tokens = value.trimmed().split('+', Qt::SkipEmptyParts);

  int index = 0;

  if (index < tokens.size()) chv1_cached = tokens[index++].toInt();

  // chv_max_len[3]
  for (int i = 0; i < 3 && index < tokens.size(); ++i) {
    chv_max_len[i] = tokens[index++].toInt();
  }

  // chv_retry[3]
  for (int i = 0; i < 3 && index < tokens.size(); ++i) {
    chv_retry[i] = tokens[index++].toInt();
  }
}

void GpgOpenPGPCard::parse_ext_capability(const QString& value) {
  auto parts = value.trimmed().split("+");

  for (const QString& part : parts) {
    auto equal_pos = part.indexOf('=');
    if (equal_pos == -1) continue;

    auto key = part.left(equal_pos).trimmed();
    auto value = part.mid(equal_pos + 1).trimmed();

    bool ok = false;
    int ivalue = value.toInt(&ok);

    if (key == "ki") {
      ext_cap.ki = (ivalue == 1);
    } else if (key == "aac") {
      ext_cap.aac = (ivalue == 1);
    } else if (key == "bt") {
      ext_cap.bt = (ivalue == 1);
    } else if (key == "kdf") {
      ext_cap.kdf = (ivalue == 1);
    } else if (key == "si" && ok) {
      ext_cap.status_indicator = ivalue;
    }
  }
}

void GpgOpenPGPCard::parse_kdf_status(const QString& value) {
  const auto decoded = Unescaped(value);

  if (decoded.size() < 23) {
    kdf_do_enabled = 0;
    return;
  }

  if (static_cast<quint8>(decoded[2]) != 0x03) {
    kdf_do_enabled = 0;
  } else if (static_cast<quint8>(decoded[22]) != 0x85) {
    kdf_do_enabled = 1;
  } else {
    kdf_do_enabled = 2;
  }
}

void GpgOpenPGPCard::parse_uif(const QString& name, const QString& value) {
  // The first byte is the card's policy, 0 for off. scdaemon says 0xFF for a
  // card without one.
  const auto decoded = Unescaped(value);
  const auto policy = decoded.isEmpty() ? 0 : static_cast<quint8>(decoded[0]);
  uif.Set(name.back().digitValue(), policy != 0x00 && policy != 0xFF);
}

auto GpgOpenPGPCard::UIFStatus::Of(int slot) const -> bool {
  switch (slot) {
    case 1:
      return sign;
    case 2:
      return encrypt;
    case 3:
      return auth;
    default:
      return false;
  }
}

void GpgOpenPGPCard::UIFStatus::Set(int slot, bool enabled) {
  switch (slot) {
    case 1:
      sign = enabled;
      break;
    case 2:
      encrypt = enabled;
      break;
    case 3:
      auth = enabled;
      break;
    default:
      break;
  }
}

void GpgOpenPGPCard::parse_card_key_info(const QString& name,
                                         const QString& value) {
  if (name == "KEY-FPR") {
    auto tokens = value.split(' ');
    if (tokens.size() >= 2) {
      int no = tokens[0].toInt();
      card_keys_info[no].fingerprint = tokens[1].toUpper();
    }
  } else if (name == "KEY-TIME") {
    auto tokens = value.split(' ');
    if (tokens.size() >= 2) {
      int no = tokens.front().toInt();
      qint64 ts = tokens.back().toLongLong();

      auto dt = QDateTime::fromSecsSinceEpoch(ts, QTimeZone::UTC);
      card_keys_info[no].created = dt;
    }
  } else if (name == "KEYPAIRINFO") {
    auto tokens = value.split(' ');
    if (tokens.size() < 2) return;

    auto key_type_tokens = tokens[1].split('.');
    if (key_type_tokens.size() < 2) return;

    int no = key_type_tokens[1].toInt();
    card_keys_info[no].key_type = key_type_tokens[0];
    // `X` is one that is not known.
    if (tokens[0] != "X") card_keys_info[no].grip = tokens[0].toUpper();

    if (tokens.size() >= 3) {
      card_keys_info[no].usage = tokens[2].toUpper();
    }

    if (tokens.size() >= 5) {
      card_keys_info[no].algo = tokens[4].toUpper();
    }
  }
}
}  // namespace GpgFrontend
