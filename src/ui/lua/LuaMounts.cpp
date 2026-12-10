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

#include "LuaMounts.h"

#include <QCloseEvent>
#include <QVBoxLayout>

#include "sdk/GFSDKCommand.h"
#include "ui/lua/LuaHost.h"

namespace GpgFrontend::UI::Lua {

namespace {

/// Open dialogs, by module and mount id: one each. The mount id alone is only
/// unique within its module.
auto OpenDialogs() -> QHash<QString, QPointer<NativeDialog>>& {
  static QHash<QString, QPointer<NativeDialog>> dialogs;
  return dialogs;
}

/// Build @p widget_id's widget for @p host and seat it there as an ordinary,
/// margin-less child. Nullopt when none was built or it is not of @p kind:
/// a widget built but not mounted is the Host's to delete, and is.
template <typename Container>
auto MountNativeInstance(Container* host, const QString& widget_id,
                         NativeWidgetKind kind, const QCborMap& args)
    -> std::optional<NativeInstance> {
  auto instance = NativeInstances::Instance().Create(widget_id, args, host);
  if (!instance.has_value() || instance->kind != kind) {
    if (instance.has_value()) {
      NativeInstances::Instance().Destroy(instance->id);
      delete instance->widget.data();
    }
    return std::nullopt;
  }
  // A module may build its widget as a QDialog; inside the Host's frame it
  // is an ordinary child, not a second window.
  instance->widget->setWindowFlags(Qt::Widget);
  auto* layout = new QVBoxLayout(host);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(instance->widget);
  return instance;
}

}  // namespace

auto NativeDialogStateName(const QString& widget_id) -> QString {
  return u"native_dialog."_s + widget_id;
}

NativeDialog::NativeDialog(const QString& mount_id, const QString& widget_id,
                           const QCborMap& args, QWidget* parent)
    : GeneralDialog(NativeDialogStateName(widget_id), parent),
      mount_id_(mount_id) {
  const auto instance =
      MountNativeInstance(this, widget_id, NativeWidgetKind::kDIALOG, args);
  if (!instance.has_value()) return;
  instance_ = instance->id;
  widget_ = instance->widget;

  const auto entry = NativeInstances::Instance().Entry(instance_);
  if (entry.has_value()) {
    setWindowTitle(entry->Translate(entry->title));
  }

  // Such a QDialog still answers Escape, and its own Close button, with
  // done(), which for a widget that is no longer a window only hides it: the
  // frame would stay open around nothing. Its end is the frame's end, on the
  // same terms as the frame's own close button.
  if (auto* inner = qobject_cast<QDialog*>(instance->widget.data())) {
    const QPointer<QWidget> widget = instance->widget;
    connect(inner, &QDialog::finished, this, [this, widget](int) {
      if (closing_) return;
      if (CloseAllowed()) {
        closing_ = true;
        close();
      } else if (!widget.isNull()) {
        widget->show();  // refused: bring the content back
      }
    });
  }

  // The declared size is where a first open starts, never smaller than the
  // widget's own hint. With none declared the frame fits its content when it
  // is first shown. A remembered geometry overrides either.
  if (entry.has_value() && entry->width > 0 && entry->height > 0) {
    layout()->activate();
    resize(QSize(entry->width, entry->height).expandedTo(sizeHint()));
  }

  if (entry.has_value() && entry->dialog.opened) {
    entry->dialog.opened(instance_, args);
  }
}

NativeDialog::~NativeDialog() {
  if (instance_ != 0) NativeInstances::Instance().Destroy(instance_);
}

auto NativeDialog::CloseAllowed() -> bool {
  if (closing_ || instance_ == 0) return true;
  const auto entry = NativeInstances::Instance().Entry(instance_);
  return !entry.has_value() || !entry->dialog.close_requested ||
         entry->dialog.close_requested(instance_);
}

void NativeDialog::closeEvent(QCloseEvent* event) {
  if (!CloseAllowed()) {
    event->ignore();
    return;
  }
  GeneralDialog::closeEvent(event);
}

void NativeDialog::reject() {
  if (CloseAllowed()) GeneralDialog::reject();
}

void NativeDialog::OnClose() {
  // The module asked: no second question.
  closing_ = true;
  close();
}

void NativeDialog::OnWithdrawn() {
  // The module is gone: nobody is left to ask whether it may close. Its
  // widget goes now, as on a page: the frame closing only deletes it later,
  // after the module's teardown has moved on to state that widget still uses.
  instance_ = 0;
  closing_ = true;
  delete widget_.data();
  close();
}

NativeSettingsPage::NativeSettingsPage(const QString& widget_id,
                                       QWidget* parent)
    : QWidget(parent) {
  const auto instance =
      MountNativeInstance(this, widget_id, NativeWidgetKind::kSETTINGS, {});
  if (!instance.has_value()) return;
  instance_ = instance->id;
  widget_ = instance->widget;
}

NativeSettingsPage::~NativeSettingsPage() {
  if (instance_ != 0) NativeInstances::Instance().Destroy(instance_);
}

void NativeSettingsPage::Load() {
  const auto entry = NativeInstances::Instance().Entry(instance_);
  if (entry.has_value() && entry->settings.load) {
    entry->settings.load(instance_);
  }
}

auto NativeSettingsPage::Apply() -> bool {
  const auto entry = NativeInstances::Instance().Entry(instance_);
  if (!entry.has_value() || !entry->settings.apply) return true;
  return entry->settings.apply(instance_);
}

void NativeSettingsPage::OnRestartNeeded(int level) {
  emit SignalRestartNeeded(level);
}

void NativeSettingsPage::OnWithdrawn() {
  instance_ = 0;
  delete widget_.data();
  if (layout() != nullptr) {
    layout()->addWidget(new QLabel(
        QCoreApplication::translate(
            "GpgFrontend::UI::Lua::NativeSettingsPage",
            "The module that provided this page is no longer active."),
        this));
  }
}

NativePageTab::NativePageTab(const QString& module, const MountInfo& mount,
                             const QCborMap& args, QWidget* parent)
    : QWidget(parent),
      key_(MountKeyFor(module, mount.id)),
      crypto_type_(mount.crypto_type),
      compact_status_(mount.compact_status) {
  const auto instance =
      MountNativeInstance(this, mount.widget, NativeWidgetKind::kPAGE, args);
  if (!instance.has_value()) return;
  instance_ = instance->id;
  widget_ = instance->widget;

  const auto e = entry();
  if (e.has_value() && e->page.opened) e->page.opened(instance_, args);
}

NativePageTab::~NativePageTab() {
  if (instance_ != 0) NativeInstances::Instance().Destroy(instance_);
}

auto NativePageTab::MountKeyFor(const QString& module, const QString& mount_id)
    -> QString {
  return module + QLatin1Char('/') + mount_id;
}

auto NativePageTab::entry() const -> std::optional<NativeWidgetEntry> {
  if (instance_ == 0) return std::nullopt;
  return NativeInstances::Instance().Entry(instance_);
}

auto NativePageTab::Title() const -> QString {
  const auto e = entry();
  return e.has_value() ? e->Translate(e->title) : QString();
}

auto NativePageTab::IconName() const -> QString {
  const auto e = entry();
  return e.has_value() ? e->icon : QString();
}

void NativePageTab::Opened(const QCborMap& args) {
  const auto e = entry();
  if (e.has_value() && e->page.opened) e->page.opened(instance_, args);
}

auto NativePageTab::CloseAllowed() -> bool {
  const auto e = entry();
  return !e.has_value() || !e->page.close_requested ||
         e->page.close_requested(instance_);
}

void NativePageTab::WipeContent() {
  const auto e = entry();
  if (e.has_value() && e->page.wipe_content) e->page.wipe_content(instance_);
}

auto NativePageTab::CryptoOperations() const -> std::optional<uint32_t> {
  const auto e = entry();
  if (!e.has_value() || !e->page.crypto_ops) return std::nullopt;
  return e->page.crypto_ops(instance_);
}

auto NativePageTab::CryptoSubject() const
    -> std::optional<std::pair<QByteArray, quint64>> {
  const auto e = entry();
  if (!e.has_value() || !e->page.crypto_subject) return std::nullopt;
  return e->page.crypto_subject(instance_);
}

void NativePageTab::ApplyOutput(quint64 token, const QByteArray& bytes) {
  const auto e = entry();
  if (e.has_value() && e->page.apply_output) {
    e->page.apply_output(instance_, token, bytes);
  }
}

void NativePageTab::ApplyVerification(quint64 token, const QByteArray& json) {
  const auto e = entry();
  if (e.has_value() && e->page.apply_verification) {
    e->page.apply_verification(instance_, token, json);
  }
}

auto NativePageTab::CryptoOperationTip(uint32_t op) const
    -> std::optional<QString> {
  const auto e = entry();
  if (!e.has_value() || !e->page.crypto_op_tip) return std::nullopt;
  return e->page.crypto_op_tip(instance_, op);
}

auto NativePageTab::CryptoRequested(uint32_t op) -> bool {
  const auto e = entry();
  if (!e.has_value() || !e->page.crypto_requested) return false;
  return e->page.crypto_requested(instance_, op);
}

void NativePageTab::OnOpsChanged() { emit SignalCryptoOperationsChanged(); }

void NativePageTab::OnSubjectChanged() {
  emit SignalSubjectChanged();
  emit SignalCryptoOperationsChanged();
}

void NativePageTab::OnTitleNote(const QString& note) {
  emit SignalTitleNoteChanged(note);
}

void NativePageTab::OnClose() { emit SignalCloseRequested(); }

void NativePageTab::OnWithdrawn() {
  // The module is gone, and with it everything the page showed: there is
  // nothing left to keep the tab open for.
  instance_ = 0;
  delete widget_.data();
  emit SignalCloseRequested();
}

auto FindViewMount(const QString& module, const QString& view_id)
    -> std::optional<MountInfo> {
  if (module.isEmpty()) return std::nullopt;
  auto* rt = LuaHost::Instance().Runtime(module);
  if (rt == nullptr) return std::nullopt;
  for (const auto& m : rt->Mounts()) {
    if (m.id == view_id) return m;
  }
  return std::nullopt;
}

auto OpenDialogMount(const QString& module, const QString& view_id,
                     const QCborMap& args, QWidget* parent) -> int {
  if (module.isEmpty()) return GF_CMD_E_DENIED;
  auto* rt = LuaHost::Instance().Runtime(module);
  if (rt == nullptr) return GF_CMD_E_UNAVAILABLE;

  for (const auto& m : rt->Mounts()) {
    if (m.id != view_id) continue;
    if (m.kind != AnchorKind::kDIALOG) return GF_CMD_E_BAD_ARGS;

    auto& open = OpenDialogs();
    const auto key = module + QLatin1Char('/') + view_id;
    if (auto existing = open.value(key); !existing.isNull()) {
      existing->raise();
      existing->activateWindow();
      return GF_CMD_OK;
    }
    auto* dialog = new NativeDialog(m.id, m.widget, args, parent);
    if (!dialog->Ok()) {
      delete dialog;
      return GF_CMD_E_FAILED;
    }
    open.insert(key, dialog);
    dialog->show();
    return GF_CMD_OK;
  }
  // Not this module's mount -- whether or not somebody else has one by that
  // name, which a module cannot find out this way.
  return GF_CMD_E_DENIED;
}

auto BuildNativeSettingsPages() -> QList<NativeSettingsPageInfo> {
  QList<NativeSettingsPageInfo> pages;
  for (const auto& m : LuaHost::Instance().MountsOf(AnchorKind::kSETTINGS)) {
    const auto entry = NativeWidgetRegistry::Instance().Find(m.info.widget);
    if (!entry.has_value()) continue;
    auto* page = new NativeSettingsPage(m.info.widget);
    if (!page->Ok()) {
      delete page;
      continue;
    }
    page->Load();
    // Marked as one comma-separated string, so translated as one: a piece
    // on its own is not in any .ts. A translation may use a full-width comma.
    QStringList keywords;
    for (const auto& k : entry->Translate(entry->keywords)
                             .split(QRegularExpression(u"[,\\x{FF0C}]"_s),
                                    Qt::SkipEmptyParts)) {
      keywords << k.trimmed();
    }
    pages.append(
        {page, entry->Translate(entry->title), m.info.section, keywords});
  }
  return pages;
}

}  // namespace GpgFrontend::UI::Lua
