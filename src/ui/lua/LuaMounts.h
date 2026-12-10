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

#pragma once

#include <QCborMap>
#include <QDialog>
#include <QWidget>

#include "ui/dialog/GeneralDialog.h"
#include "ui/lua/LuaModuleRuntime.h"
#include "ui/lua/NativeInstances.h"

namespace GpgFrontend::UI::Lua {

/**
 * @file LuaMounts.h
 * @brief The Host containers module widgets are mounted in.
 *
 * The container is always the Host's: its window, its dialog frame, its
 * settings page. The module's widget sits inside and gets nothing from the
 * Host but an instance number.
 */

/// The settings name a module dialog's geometry is remembered under: one per
/// widget, and the widget id already carries the module's.
auto GF_UI_EXPORT NativeDialogStateName(const QString& widget_id) -> QString;

/// A dialog frame of the Host's around a module's dialog widget.
///
/// A GeneralDialog, so it opens where the user last left it and at the size
/// they gave it, remembered per widget: the module's own widget is a child of
/// this frame and is not a window, so it cannot remember that itself.
class GF_UI_EXPORT NativeDialog : public GeneralDialog, public NativeContainer {
  Q_OBJECT

 public:
  NativeDialog(const QString& mount_id, const QString& widget_id,
               const QCborMap& args, QWidget* parent);
  ~NativeDialog() override;

  [[nodiscard]] auto Ok() const -> bool { return instance_ != 0; }
  [[nodiscard]] auto MountId() const -> const QString& { return mount_id_; }

  void OnClose() override;
  void OnWithdrawn() override;

 protected:
  void closeEvent(QCloseEvent* event) override;
  void reject() override;

 private:
  auto CloseAllowed() -> bool;

  QString mount_id_;
  quint64 instance_ = 0;
  QPointer<QWidget> widget_;
  bool closing_ = false;
};

/// A Settings dialog page of the Host's around a module's settings widget.
class GF_UI_EXPORT NativeSettingsPage : public QWidget, public NativeContainer {
  Q_OBJECT

 public:
  NativeSettingsPage(const QString& widget_id, QWidget* parent = nullptr);
  ~NativeSettingsPage() override;

  [[nodiscard]] auto Ok() const -> bool { return instance_ != 0; }
  void Load();
  auto Apply() -> bool;

  void OnRestartNeeded(int level) override;
  void OnWithdrawn() override;

 signals:
  void SignalRestartNeeded(int level);

 private:
  quint64 instance_ = 0;
  QPointer<QWidget> widget_;
};

/**
 * @brief A tab of the Host's around a module's page widget.
 *
 * Not a document: there is nothing to save, recover or ask about. What it
 * may have is a crypto subject (see GFPageWidgetOps), which the Host's
 * Operations menu acts on as the type in CryptoType() -- read-only, the
 * result going back to the page with the token it was asked under.
 */
class GF_UI_EXPORT NativePageTab : public QWidget, public NativeContainer {
  Q_OBJECT

 public:
  NativePageTab(const QString& module, const MountInfo& mount,
                const QCborMap& args, QWidget* parent = nullptr);
  ~NativePageTab() override;

  [[nodiscard]] auto Ok() const -> bool { return instance_ != 0; }
  /// The module's widget instance; 0 once the module is gone.
  [[nodiscard]] auto InstanceId() const -> quint64 { return instance_; }
  /// "<module>/<mount id>": one tab per key.
  [[nodiscard]] auto MountKey() const -> const QString& { return key_; }
  [[nodiscard]] static auto MountKeyFor(const QString& module,
                                        const QString& mount_id) -> QString;
  [[nodiscard]] auto Title() const -> QString;
  [[nodiscard]] auto IconName() const -> QString;
  /// The document type whose operations run on the subject; empty: none.
  [[nodiscard]] auto CryptoType() const -> const QString& {
    return crypto_type_;
  }
  [[nodiscard]] auto PrefersCompactStatusDock() const -> bool {
    return compact_status_;
  }

  /// Raised again by another open.
  void Opened(const QCborMap& args);
  /// Asked before the tab closes; a module that is gone cannot object.
  auto CloseAllowed() -> bool;
  /// Forget everything decrypted or parsed.
  void WipeContent();

  /// GF_CRYPTO_OP_* bits for the subject; nullopt: there is none.
  [[nodiscard]] auto CryptoOperations() const -> std::optional<uint32_t>;
  /// The subject's bytes and token; nullopt: there is none.
  [[nodiscard]] auto CryptoSubject() const
      -> std::optional<std::pair<QByteArray, quint64>>;
  void ApplyOutput(quint64 token, const QByteArray& bytes);
  void ApplyVerification(quint64 token, const QByteArray& json);
  [[nodiscard]] auto CryptoOperationTip(uint32_t op) const
      -> std::optional<QString>;
  /// The user picked the single GF_CRYPTO_OP_* bit @p op; true: the page
  /// carried it out itself.
  auto CryptoRequested(uint32_t op) -> bool;

  void OnOpsChanged() override;
  void OnSubjectChanged() override;
  void OnTitleNote(const QString& note) override;
  void OnClose() override;
  void OnWithdrawn() override;

 signals:
  /// The subject's operations changed, or there is another subject.
  void SignalCryptoOperationsChanged();
  /// Another subject is shown now: a result about the last one is stale.
  void SignalSubjectChanged();
  /// The module asked for the tab to close, or is gone.
  void SignalCloseRequested();
  /// The note after the tab's title changed; empty: none.
  void SignalTitleNoteChanged(const QString& note);

 private:
  [[nodiscard]] auto entry() const -> std::optional<NativeWidgetEntry>;

  QString key_;
  QString crypto_type_;
  bool compact_status_ = false;
  quint64 instance_ = 0;
  QPointer<QWidget> widget_;
};

/// @p module's mount @p view_id, or nullopt when it has none by that id.
auto GF_UI_EXPORT FindViewMount(const QString& module, const QString& view_id)
    -> std::optional<MountInfo>;

/**
 * @brief Open one of @p module's dialog mounts.
 *
 * Only the module's own: a module cannot open a view another module mounted.
 * An already open one is raised rather than duplicated.
 *
 * @return a GF_CMD_* status
 */
auto GF_UI_EXPORT OpenDialogMount(const QString& module, const QString& view_id,
                                  const QCborMap& args, QWidget* parent) -> int;

/// A settings page per settings mount, with its section and search words.
struct GF_UI_EXPORT NativeSettingsPageInfo {
  NativeSettingsPage* page = nullptr;
  QString title;
  QString section;
  QStringList keywords;
};

auto GF_UI_EXPORT BuildNativeSettingsPages() -> QList<NativeSettingsPageInfo>;

}  // namespace GpgFrontend::UI::Lua
