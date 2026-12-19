/**
 * Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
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

#include "shot/battle/prim/Battle.h"

#include <QAction>
#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QGuiApplication>
#include <QListWidget>
#include <QMenu>
#include <QPlainTextEdit>
#include <QTextCursor>
#include <QToolButton>

#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyGroupRepository.h"
#include "core/model/GpgKey.h"
#include "shot/battle/prim/App.h"
#include "shot/battle/prim/Keys.h"
#include "shot/battle/prim/Ui.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/main_window/MainWindow.h"
#include "ui/widgets/InfoBoardWidget.h"
#include "ui/widgets/TextEdit.h"
#include "ui/widgets/TextEditTabWidget.h"

namespace GpgFrontend::Screenshot::Prim {

namespace {

using UI::MainWindow;

/// How long a backed-out operation is watched for a status it should not
/// post.
constexpr int kCancelSettleMs = 800;

constexpr auto kMessageHead = "-----BEGIN PGP MESSAGE-----";
constexpr auto kSignatureHead = "-----BEGIN PGP SIGNATURE-----";
constexpr auto kArmorHead = "-----BEGIN PGP";

/// The key of @p email in the database @p window shows.
auto KeyOf(MainWindow* window, const QString& email) -> GpgAbstractKeyPtr {
  if (window == nullptr) return nullptr;
  auto& keys =
      AbstractKeyRepository::GetInstance(window->GetCurrentGpgContextChannel());
  for (const auto& key : keys.Fetch()) {
    if (key == nullptr) continue;
    if (key->Email() == email || key->UID().contains(email)) return key;
    // A user ID that is no longer the primary one still names the key.
    const auto pair = qSharedPointerDynamicCast<GpgKey>(key);
    for (const auto& uid : pair != nullptr ? pair->UIDs() : QList<GpgUID>{}) {
      if (uid.GetEmail() == email) return key;
    }
  }
  return nullptr;
}

auto StatusText(const std::optional<BattleStatus>& status) -> QString {
  return status ? QString::number(*status) : u"none"_s;
}

/// The first line of the text a cleartext signature in @p text signs.
auto SignedLine(const QString& text) -> QString {
  const auto lines = text.split(u'\n');
  bool in_headers = false;
  for (const auto& line : lines) {
    const auto trimmed = line.trimmed();
    if (trimmed == "-----BEGIN PGP SIGNED MESSAGE-----"_L1) {
      in_headers = true;
    } else if (in_headers && trimmed.isEmpty()) {
      in_headers = false;
    } else if (!in_headers && !trimmed.isEmpty()) {
      return trimmed;
    }
  }
  return {};
}

/// The first line of @p text with any words on it, which a message that
/// carries it as cleartext still shows.
auto FirstLine(const QString& text) -> QString {
  for (const auto& line : text.split(u'\n')) {
    if (!line.trimmed().isEmpty()) return line.trimmed();
  }
  return {};
}

auto SealsText(Op op) -> bool {
  return op == Op::kENCRYPT || op == Op::kENCRYPT_SIGN;
}

auto OpensText(Op op) -> bool {
  return op == Op::kDECRYPT || op == Op::kDECRYPT_VERIFY;
}

auto Slot(Op op) -> void (MainWindow::*)() {
  switch (op) {
    case Op::kENCRYPT:
      return &MainWindow::SlotEncrypt;
    case Op::kDECRYPT:
      return &MainWindow::SlotDecrypt;
    case Op::kSIGN:
      return &MainWindow::SlotSign;
    case Op::kVERIFY:
      return &MainWindow::SlotVerify;
    case Op::kENCRYPT_SIGN:
      return &MainWindow::SlotEncryptSign;
    case Op::kDECRYPT_VERIFY:
      return &MainWindow::SlotDecryptVerify;
  }
  return &MainWindow::SlotVerify;
}

}  // namespace

auto OpName(Op op) -> QString {
  switch (op) {
    case Op::kENCRYPT:
      return u"encrypt"_s;
    case Op::kDECRYPT:
      return u"decrypt"_s;
    case Op::kSIGN:
      return u"sign"_s;
    case Op::kVERIFY:
      return u"verify"_s;
    case Op::kENCRYPT_SIGN:
      return u"encrypt-sign"_s;
    case Op::kDECRYPT_VERIFY:
      return u"decrypt-verify"_s;
  }
  return u"operation"_s;
}

auto Peggy() -> FixtureKey {
  return {u"peggy@example.org"_s, u"battle/protected-secret.asc"_s,
          u"battle-secret"_s};
}

auto Grace() -> FixtureKey {
  return {u"grace@example.org"_s,
          u"../keyserver/3818A814A0DE75F628AF39C9F32819327EBEC29F.asc"_s,
          {}};
}

Battle::Battle(BattleContext& ctx, const QString& text)
    : ctx_(ctx), traits_(TraitsFor(ctx.Engine())) {
  if (Live(ctx_)) window_ = OpenBattleWindow(ctx_, text);
}

auto Battle::Ok() const -> bool { return Live(ctx_); }

auto Battle::Own() const -> QString { return ctx_.Keys().own_email; }

auto Battle::Peer() const -> QString { return ctx_.Keys().peer_email; }

auto Battle::Expect(bool ok, const QString& label, const QString& detail)
    -> bool {
  return Prim::Expect(ctx_, ok, label, detail);
}

auto Battle::MenuEntry(const QStringList& path) -> QAction* {
  return Prim::MenuEntry(ctx_, window_, path);
}

auto Battle::Menu(const QStringList& path) -> bool {
  return Prim::Menu(ctx_, window_, path);
}

// --- The editor
// ---------------------------------------------------------------

auto Battle::Text() const -> QString {
  return window_ != nullptr ? EditorText(window_) : QString();
}

auto Battle::SetText(const QString& text) -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  SetEditorText(window_, text);
  return Expect(Text() == text, u"editor-text-set"_s, Text().left(80));
}

auto Battle::TextHas(const QString& needle, const QString& label) -> bool {
  return Expect(Text().contains(needle), label, Text().left(120));
}

auto Battle::TextLacks(const QString& needle, const QString& label) -> bool {
  return Expect(!Text().contains(needle), label, Text().left(120));
}

auto Battle::SelectedText() const -> QString {
  auto* editor = window_ != nullptr ? CurrentEditor(window_) : nullptr;
  return editor != nullptr ? editor->textCursor().selectedText() : QString();
}

auto Battle::TypeText(const QString& text) -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  auto* editor = CurrentEditor(window_);
  if (editor == nullptr) return Expect(false, u"editor-shown"_s);
  auto cursor = editor->textCursor();
  cursor.movePosition(QTextCursor::End);
  cursor.insertText(text);
  editor->setTextCursor(cursor);
  ctx_.Step(u"typed"_s);
  return Expect(editor->document()->isModified() && Text().contains(text),
                u"editor-text-typed"_s, Text().left(80));
}

auto Battle::DocumentText() const -> QString {
  auto* edit =
      window_ != nullptr ? window_->findChild<UI::TextEdit*>() : nullptr;
  auto* tabs = edit != nullptr ? edit->TabWidget() : nullptr;
  auto* page = tabs != nullptr ? tabs->currentWidget() : nullptr;
  // Hidden behind a module's view, but there: the editor the document is in.
  auto* editor = page != nullptr
                     ? page->findChild<QPlainTextEdit*>(u"PlainTextEditor"_s)
                     : nullptr;
  return editor != nullptr ? editor->toPlainText() : QString();
}

auto Battle::TabCount() const -> int {
  auto* edit =
      window_ != nullptr ? window_->findChild<UI::TextEdit*>() : nullptr;
  return edit != nullptr ? edit->TabCount() : 0;
}

auto Battle::NewTab() -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  const auto before = TabCount();
  return Trigger(ctx_, Action(u"new_tab"_s), u"new-tab"_s) &&
         WaitFor(
             ctx_,
             [&]() {
               return TabCount() == before + 1 &&
                      CurrentEditor(window_) != nullptr && Text().isEmpty();
             },
             u"new-tab-opened"_s,
             [&]() { return u"tabs=%1"_s.arg(TabCount()); });
}

auto Battle::CloseTab() -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  return Trigger(ctx_, Action(u"close_tab"_s), u"close-tab"_s);
}

auto Battle::TabsCached() -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  auto* tabs = window_->findChild<UI::TextEditTabWidget*>();
  if (tabs == nullptr) return Expect(false, u"editor-tabs"_s);
  // Typing starts the timer; the cache is written when it runs out.
  const auto pending = Within(
      ctx_, kSettleMs, [tabs]() { return tabs->RecoveryCachePending(); });
  return Expect(pending, u"recovery-cache-scheduled"_s) &&
         WaitFor(
             ctx_, [tabs]() { return !tabs->RecoveryCachePending(); },
             u"recovery-cache-written"_s);
}

auto Battle::TabHolds(const QString& needle, const QString& label) -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  return WaitFor(
      ctx_,
      [this, &needle]() {
        for (auto* editor :
             window_->findChildren<QPlainTextEdit*>(u"PlainTextEditor"_s)) {
          if (editor->toPlainText().contains(needle)) return true;
        }
        return false;
      },
      label, [this]() { return u"tabs=%1"_s.arg(TabCount()); });
}

// --- The Key ToolBox
// ----------------------------------------------------------

auto Battle::KeyList() const -> QTableView* {
  return window_ != nullptr ? KeyTable(window_) : nullptr;
}

auto Battle::Tick(const QStringList& emails) -> bool {
  if (!TickNone()) return false;
  for (const auto& email : emails) {
    if (!CheckKeyRow(ctx_, KeyList(), email.toLatin1().constData())) {
      return false;
    }
  }
  ctx_.Step(u"ticked:"_s + emails.join(u','));
  return Live(ctx_);
}

auto Battle::TickNone() -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  auto* model = KeyList()->model();
  for (int row = 0; row < model->rowCount(); ++row) {
    model->setData(model->index(row, 0), Qt::Unchecked, Qt::CheckStateRole);
  }
  return Live(ctx_);
}

auto Battle::Select(const QString& email) -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  return SelectKeyRow(ctx_, KeyList(), email.toLatin1().constData());
}

auto Battle::Listed(const QString& email, const QString& label) -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  return WaitKeyListed(ctx_, KeyList(), email, true, label) &&
         Expect(InDatabase(email), label + u"-in-database"_s, email);
}

auto Battle::Gone(const QString& email, const QString& label) -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  return WaitKeyListed(ctx_, KeyList(), email, false, label) &&
         Expect(!InDatabase(email), label + u"-from-database"_s, email);
}

auto Battle::TypeOf(const QString& email) const -> QString {
  return CellUnder(KeyList(), RowHolding(KeyList(), email), u"Type"_s);
}

auto Battle::InDatabase(const QString& email) const -> bool {
  return KeyOf(window_, email) != nullptr;
}

auto Battle::DatabaseEntries() const -> QList<QAction*> {
  auto* button =
      window_ != nullptr
          ? window_->findChild<QToolButton*>(u"switchContextButton"_s)
          : nullptr;
  QList<QAction*> entries;
  for (auto* action : button != nullptr && button->menu() != nullptr
                          ? button->menu()->actions()
                          : QList<QAction*>{}) {
    if (!action->isSeparator()) entries.append(action);
  }
  return entries;
}

auto Battle::DatabaseOffered(const QString& name) const -> bool {
  const auto entries = DatabaseEntries();
  return std::any_of(entries.begin(), entries.end(), [&](QAction* action) {
    return action->text().contains(name);
  });
}

auto Battle::SwitchDatabase(const QString& name, const QString& only_there)
    -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  if (only_there.isEmpty()) {
    // A new database holds no key to tell it apart: its list is empty.
    auto* button = window_->findChild<QToolButton*>(u"switchContextButton"_s);
    QAction* entry = nullptr;
    for (auto* action : DatabaseEntries()) {
      if (action->text().contains(name)) entry = action;
    }
    if (!Expect(entry != nullptr, u"database-offered:"_s + name,
                ActionLabels(DatabaseEntries()).join(u" | "_s))) {
      return false;
    }
    if (!ctx_.WaitUntil([&]() { entry->trigger(); },
                        [&]() {
                          return button->text().contains(name) &&
                                 KeyList()->model()->rowCount() == 0;
                        },
                        {}, u"key-database-switched"_s,
                        [&]() { return button->text(); })) {
      return false;
    }
  } else if (!SwitchDatabaseIn(ctx_, window_, KeyList(), name, only_there)) {
    return false;
  }
  ctx_.Step(u"database:"_s + name);
  return Live(ctx_);
}

// --- Keys coming in
// -----------------------------------------------------------

auto Battle::Import(const QByteArray& data, const QString& email) -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  if (!Expect(!data.isEmpty(), u"key-data"_s, email)) return false;
  return ImportKeyData(ctx_, data) && Listed(email, u"imported:"_s + email);
}

auto Battle::Import(const FixtureKey& key) -> bool {
  return Import(Fixture(key.file), key.email);
}

auto Battle::Action(const QString& object_name) -> QAction* {
  if (!Live(ctx_) || window_ == nullptr) return nullptr;
  auto* action = window_->findChild<QAction*>(object_name);
  Expect(action != nullptr, u"action:"_s + object_name);
  return action;
}

namespace {

/// The action of @p window a module placed as @p lua_id, or null.
auto FindModuleAction(QWidget* window, const QString& lua_id) -> QAction* {
  QAction* found = nullptr;
  for (auto* action : window != nullptr ? window->findChildren<QAction*>()
                                        : QList<QAction*>{}) {
    const auto id = action->property("gf_lua_action").toString();
    if (id == lua_id || id.endsWith(u'.' + lua_id)) found = action;
  }
  return found;
}

}  // namespace

auto Battle::ModuleAction(const QString& lua_id) -> QAction* {
  if (!Live(ctx_) || window_ == nullptr) return nullptr;
  QAction* found = nullptr;
  WaitFor(
      ctx_,
      [&]() {
        found = FindModuleAction(window_, lua_id);
        return found != nullptr;
      },
      u"module-action:"_s + lua_id);
  // A module entry is brought up to date as its menu opens.
  for (auto* object :
       found != nullptr ? found->associatedObjects() : QList<QObject*>{}) {
    if (auto* menu = qobject_cast<QMenu*>(object)) emit menu->aboutToShow();
  }
  return found;
}

auto Battle::HasModuleAction(const QString& lua_id) const -> bool {
  return FindModuleAction(window_, lua_id) != nullptr;
}

auto Battle::ImportAndTick(const FixtureKey& key) -> bool {
  return Import(key) && Tick({key.email});
}

auto Battle::ShowCategory(const QString& id) -> QTableView* {
  if (!Live(ctx_) || window_ == nullptr) return nullptr;
  auto* rail = Await<QListWidget>(ctx_, window_, By::Name(u"KeyCategoryList"_s),
                                  u"category-rail"_s);
  for (int row = 0; rail != nullptr && row < rail->count(); ++row) {
    if (rail->item(row)->data(Qt::UserRole).toString() == id) {
      rail->setCurrentRow(row);
      return Await<QTableView>(ctx_, window_, By::Name(id),
                               u"category-shown:"_s + id);
    }
  }
  Expect(false, u"category:"_s + id);
  return nullptr;
}

auto Battle::GroupMembersOf(const QString& name) const -> QStringList {
  if (window_ == nullptr) return {};
  const auto channel = window_->GetCurrentGpgContextChannel();
  QStringList emails;
  for (const auto& group : KeyGroupRepository::GetInstance(channel).Fetch()) {
    if (group == nullptr || group->Name() != name) continue;
    const auto ids = group->KeyIds();
    for (const auto& key :
         AbstractKeyRepository::GetInstance(channel).Fetch()) {
      if (key != nullptr && ids.contains(key->ID()))
        emails.append(key->Email());
    }
  }
  emails.sort();
  return emails;
}

auto Battle::NewGroup(const QString& name, const QStringList& members) -> bool {
  if (!Tick(members)) return false;
  OnForm(ctx_, u"new-group-form"_s,
         u"GpgFrontend::UI::KeyGroupCreationDialog"_s,
         [this, name](QWidget* form) {
           Type(ctx_,
                Find<QLineEdit>(form, By::Placeholder(u"Engineering Team"_s)),
                name, u"group-name"_s);
         });
  if (!Click(ctx_, window_, By::Name(u"keyGroupButton"_s),
             u"new-key-group"_s)) {
    return false;
  }
  auto want = members;
  want.sort();
  if (!WaitFor(
          ctx_, [&]() { return GroupMembersOf(name) == want; },
          u"group-in-database"_s,
          [&]() { return GroupMembersOf(name).join(u','); })) {
    return false;
  }
  auto* groups = ShowCategory(u"key_group"_s);
  const auto listed =
      groups != nullptr &&
      WaitKeyListed(ctx_, groups, name, true, u"group-listed"_s);
  ShowCategory(u"default"_s);
  return listed;
}

auto Battle::TickGroup(const QString& name) -> bool {
  if (!TickNone()) return false;
  auto* groups = ShowCategory(u"key_group"_s);
  if (groups == nullptr) return false;
  auto* model = groups->model();
  for (int row = 0; row < model->rowCount(); ++row) {
    model->setData(model->index(row, 0), Qt::Unchecked, Qt::CheckStateRole);
  }
  if (!CheckKeyRow(ctx_, groups, name.toLatin1().constData())) return false;
  ctx_.Step(u"ticked-group:"_s + name);
  return Live(ctx_);
}

auto Battle::OpenGroup(const QString& name) -> KeyGroup {
  QWidget* dialog = nullptr;
  auto* groups = ShowCategory(u"key_group"_s);
  if (groups != nullptr &&
      SelectKeyRow(ctx_, groups, name.toLatin1().constData())) {
    dialog = Opens(
        ctx_,
        [this]() {
          Trigger(ctx_, Action(u"show_key_details"_s), u"show-group"_s);
        },
        "GpgFrontend::UI::KeyGroupManageDialog", u"group-manage-shown"_s);
  }
  return {*this, dialog, name};
}

auto Battle::bring(From from, const QByteArray& data) -> QAction* {
  const QStringList menu{u"Keys"_s, u"Import Key"_s};
  switch (from) {
    case From::kEDITOR:
      SetText(QString::fromUtf8(data));
      return MenuEntry(menu + QStringList{u"Editor"_s});
    case From::kCLIPBOARD:
      QGuiApplication::clipboard()->setText(QString::fromUtf8(data));
      return MenuEntry(menu + QStringList{u"Clipboard"_s});
    case From::kFILE: {
      const auto path = WriteFile(u"import-key.asc"_s, data);
      OnFileDialog(ctx_, u"open-key-file"_s, u"Open Key"_s, path);
      return MenuEntry(menu + QStringList{u"File"_s});
    }
  }
  return nullptr;
}

auto Battle::ImportFrom(From from, const QByteArray& data, const QString& email)
    -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  if (!Expect(!data.isEmpty(), u"key-data"_s, email)) return false;
  auto report = QSharedPointer<QString>::create();
  OnWindow(ctx_, u"import-report"_s,
           u"GpgFrontend::UI::KeyImportDetailDialog"_s, [report](QWidget* w) {
             *report = LabelsText(w);
             w->close();
           });
  Trigger(ctx_, bring(from, data), u"import-key"_s);
  WaitFor(
      ctx_, [report]() { return !report->isEmpty(); }, u"import-reported"_s);
  Expect(report->contains(u"Successful"_s) || report->contains(u"up to date"_s),
         u"import-report-says-imported"_s, report->left(160));
  return Listed(email, u"imported:"_s + email);
}

auto Battle::ImportNothing(From from, const QByteArray& data) -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  const auto rows = KeyList()->model()->rowCount();
  const auto said =
      OnDone(ctx_, u"nothing-to-import"_s, u"No keys found to import"_s);
  Trigger(ctx_, bring(from, data), u"import-key"_s);
  Came(ctx_, said, u"nothing-found-said"_s);
  return Expect(KeyList()->model()->rowCount() == rows, u"key-list-unchanged"_s,
                u"%1 -> %2"_s.arg(rows).arg(KeyList()->model()->rowCount()));
}

auto Battle::FingerprintOf(const QString& email) const -> QString {
  const auto key = KeyOf(window_, email);
  return key != nullptr ? key->Fingerprint() : QString();
}

auto Battle::OwnerTrustOf(const QString& email) const -> QString {
  const auto key = qSharedPointerDynamicCast<GpgKey>(KeyOf(window_, email));
  return key != nullptr ? key->OwnerTrust() : QString();
}

auto Battle::SubkeysOf(const QString& email) const -> QList<SubkeyFacts> {
  const auto key = qSharedPointerDynamicCast<GpgKey>(KeyOf(window_, email));
  QList<SubkeyFacts> facts;
  for (const auto& s : key != nullptr ? key->SubKeys() : QList<GpgSubKey>{}) {
    facts.append({s.ID(), s.IsRevoked(), s.ExpirationTime()});
  }
  return facts;
}

auto Battle::UidEmailsOf(const QString& email) const -> QStringList {
  const auto key = qSharedPointerDynamicCast<GpgKey>(KeyOf(window_, email));
  QStringList emails;
  for (const auto& uid : key != nullptr ? key->UIDs() : QList<GpgUID>{}) {
    emails.append(uid.GetEmail());
  }
  return emails;
}

auto Battle::PrimaryEmailOf(const QString& email) const -> QString {
  const auto key = KeyOf(window_, email);
  return key != nullptr ? key->Email() : QString();
}

auto Battle::CanSignAndEncrypt(const QString& email) const -> bool {
  const auto key = KeyOf(window_, email);
  return key != nullptr && key->IsHasSignCap() && key->IsHasEncrCap();
}

auto Battle::KeyVersionOf(const QString& email) const -> int {
  const auto key = KeyOf(window_, email);
  if (key == nullptr) return 0;
  return GpgKeyRepository::GetInstance(window_->GetCurrentGpgContextChannel())
      .GetKeyVersion(key->Fingerprint());
}

auto Battle::IsRevoked(const QString& email) const -> bool {
  const auto key = KeyOf(window_, email);
  return key != nullptr && key->IsRevoked();
}

auto Battle::ExpiryOf(const QString& email) const -> QDateTime {
  const auto key = KeyOf(window_, email);
  return key != nullptr ? key->ExpirationTime() : QDateTime();
}

// --- Operations
// ---------------------------------------------------------------

auto Battle::run(const std::function<void()>& act, const QString& label)
    -> std::optional<BattleStatus> {
  status_.reset();
  if (!Live(ctx_) || window_ == nullptr) return std::nullopt;
  status_ = RunOperation(ctx_, window_, act, label);
  return status_;
}

auto Battle::cancelled(const std::function<void()>& act, const QString& label)
    -> bool {
  status_.reset();
  if (!Live(ctx_) || window_ == nullptr) return false;
  auto* board = window_->findChild<UI::InfoBoardWidget*>();
  if (board == nullptr) return Expect(false, u"no-info-board"_s);
  std::optional<BattleStatus> posted;
  const auto hook = QObject::connect(
      board, &UI::InfoBoardWidget::SignalResultPosted, board,
      [&posted](InfoBoardStatus s) { posted = static_cast<BattleStatus>(s); });
  // The question is answered inside the slot, so it is back once that is.
  act();
  // An operation that went ahead anyway posts its status a little later.
  Within(ctx_, kCancelSettleMs, [&]() { return posted.has_value(); });
  QObject::disconnect(hook);
  ctx_.Step(label);
  return Expect(!posted.has_value(), label + u"-ran-nothing"_s,
                u"status=%1"_s.arg(StatusText(posted)));
}

auto Battle::status_is(Want want, const QString& label) -> bool {
  if (want == Want::kSIGNER_MISSING) want = Want::kNOT_OK;
  const auto ok = want == Want::kOK
                      ? status_ && *status_ == kINFO_ERROR_OK
                      : status_.has_value() && *status_ != kINFO_ERROR_OK;
  return Expect(ok, label, u"status=%1"_s.arg(StatusText(status_)));
}

auto Battle::Do(Op op, Want want, const QString& signer) -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  const auto name = OpName(op);
  const auto before = Text();
  if (op == Op::kENCRYPT_SIGN) {
    ExpectSigningKeyPicker(ctx_, signer.isEmpty() ? Own() : signer);
  }
  if (want == Want::kCANCELLED) {
    const auto act = [this, op]() { (window_->*Slot(op))(); };
    if (!cancelled(act, name + u"-cancelled"_s)) return false;
    return Expect(Text() == before, name + u"-left-text-unchanged"_s,
                  Text().left(80));
  }
  run([this, op]() { (window_->*Slot(op))(); }, name);
  const auto suffix = want == Want::kOK ? u"-ok"_s : u"-refused"_s;
  if (!status_is(want, name + suffix)) return false;

  const auto after = Text();
  if (want == Want::kSIGNER_MISSING) {
    const auto line = SignedLine(before);
    return Expect(!line.isEmpty() && after.contains(line) &&
                      !after.contains(QLatin1StringView(kSignatureHead)),
                  name + u"-shows-the-signed-text"_s, after.left(80));
  }
  if (want == Want::kNOT_OK) {
    return Expect(after == before, name + u"-left-text-unchanged"_s,
                  after.left(80));
  }
  if (SealsText(op)) {
    const auto line = FirstLine(before);
    if (!Expect(after.contains(QLatin1StringView(kMessageHead)) &&
                    (line.isEmpty() || !after.contains(line)),
                name + u"-made-a-message"_s, after.left(80))) {
      return false;
    }
    sealed_plain_ = before;
    return true;
  }
  if (OpensText(op)) {
    if (!Expect(!after.contains(QLatin1StringView(kMessageHead)),
                name + u"-opened-the-message"_s, after.left(80))) {
      return false;
    }
    return sealed_plain_.isEmpty() ||
           Expect(after.contains(sealed_plain_.trimmed()),
                  name + u"-gave-the-text-back"_s, after.left(80));
  }
  if (op == Op::kSIGN) {
    signed_plain_ = before;
    return Expect(after.contains(QLatin1StringView(kArmorHead)) &&
                      after.contains(FirstLine(before)),
                  name + u"-signed-the-text"_s, after.left(80));
  }
  // A good signature shows what was signed in the document.
  const auto line = FirstLine(signed_plain_);
  return line.isEmpty() ||
         Expect(after.contains(line), name + u"-shows-the-signed-text"_s,
                after.left(80));
}

auto Battle::SymmetricEncrypt(const QString& passphrase) -> bool {
  if (!TickNone()) return false;
  Answer(u"symmetric-new"_s, {passphrase});
  return Do(Op::kENCRYPT);
}

auto Battle::SymmetricDecrypt(const QString& passphrase) -> bool {
  // GnuPG's agent may still hold the passphrase and not ask again; its
  // answers are not required to be used.
  Answer(u"symmetric-open"_s, {passphrase});
  return Do(Op::kDECRYPT);
}

auto Battle::DoFiles(Op op, const QStringList& in, const QStringList& out,
                     bool ascii, Want want, const QString& signer) -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  if (op == Op::kENCRYPT_SIGN) {
    ExpectSigningKeyPicker(ctx_, signer.isEmpty() ? Own() : signer);
  }
  const auto act = [this, op, in, out, ascii]() {
    switch (op) {
      case Op::kENCRYPT:
        window_->SlotFileEncrypt(in, ascii, out);
        break;
      case Op::kDECRYPT:
        window_->SlotFileDecrypt(in, out);
        break;
      case Op::kSIGN:
        window_->SlotFileSign(in, ascii, out);
        break;
      case Op::kVERIFY:
        window_->SlotFileVerify(in, out);
        break;
      case Op::kENCRYPT_SIGN:
        window_->SlotFileEncryptSign(in, ascii, out);
        break;
      case Op::kDECRYPT_VERIFY:
        window_->SlotFileDecryptVerify(in, out);
        break;
    }
  };
  const auto name = u"file-"_s + OpName(op);
  if (want == Want::kCANCELLED) return cancelled(act, name + u"-cancelled"_s);
  run(act, name);
  if (!status_is(want, name + (want == Want::kOK ? u"-ok"_s : u"-refused"_s)) ||
      want == Want::kNOT_OK) {
    return Live(ctx_);
  }
  // What an output starts with: an armored message or signature, or none.
  for (const auto& path : (op == Op::kVERIFY ? QStringList{} : out)) {
    const auto data = ReadBattleFile(path);
    if (!Expect(!data.isEmpty(), name + u"-wrote-output"_s, path)) {
      return false;
    }
    if (OpensText(op)) continue;
    const auto armored = data.startsWith(kArmorHead);
    const QByteArray head = op == Op::kSIGN ? kSignatureHead : kMessageHead;
    if (!Expect(ascii ? data.startsWith(head) : !armored,
                name + (ascii ? u"-output-armored"_s : u"-output-binary"_s),
                u"%1: %2"_s.arg(path, QString::fromLatin1(data.left(40))))) {
      return false;
    }
  }
  return Live(ctx_);
}

auto Battle::DoAction(const QString& object_name, Want want) -> bool {
  auto* action = Action(object_name);
  return action != nullptr && DoAction(action, object_name, want);
}

auto Battle::DoAction(QAction* action, const QString& label, Want want)
    -> bool {
  if (!Live(ctx_) || window_ == nullptr) return false;
  // The Operations actions follow the current tab, which a module's view
  // tells the window about once it has looked at its document.
  if (action != nullptr && !WaitFor(
                               ctx_, [action]() { return action->isEnabled(); },
                               label + u"-enabled"_s)) {
    return false;
  }
  const auto act = [this, action, label]() { Trigger(ctx_, action, label); };
  if (want == Want::kCANCELLED) return cancelled(act, label + u"-cancelled"_s);
  run(act, label);
  return status_is(want,
                   label + (want == Want::kOK ? u"-ok"_s : u"-refused"_s));
}

void Battle::Answer(const QString& label, const QStringList& answers) {
  OnPassphrases(ctx_, label, answers);
}

// --- Files
// --------------------------------------------------------------------

auto Battle::Fixture(const QString& name) const -> QByteArray {
  if (!Live(ctx_)) return {};
  return ReadFixture(ctx_, name);
}

auto Battle::WriteFile(const QString& name, const QByteArray& data) -> QString {
  if (!Live(ctx_)) return {};
  return WriteBattleFile(ctx_, name, data);
}

auto Battle::NewPath(const QString& name) const -> QString {
  const auto dir = BattleFilesDir(ctx_);
  return dir.isEmpty() ? QString() : QDir(dir).filePath(name);
}

auto Battle::WriteFolder(const QString& name,
                         const QMap<QString, QByteArray>& files) -> QString {
  const auto root = NewPath(name);
  if (!Live(ctx_) || root.isEmpty()) return {};
  for (auto it = files.cbegin(); it != files.cend(); ++it) {
    const auto relative = QDir(name).filePath(it.key());
    if (!QDir().mkpath(QFileInfo(NewPath(relative)).path()) ||
        WriteFile(relative, it.value()).isEmpty()) {
      Expect(false, u"folder-written"_s, relative);
      return {};
    }
  }
  return root;
}

auto Battle::FolderIs(const QString& path,
                      const QMap<QString, QByteArray>& files,
                      const QString& label) -> bool {
  if (!Live(ctx_)) return false;
  const QDir root(path);
  QStringList found;
  QDirIterator it(path, QDir::Files | QDir::Hidden,
                  QDirIterator::Subdirectories);
  while (it.hasNext()) found.append(root.relativeFilePath(it.next()));
  found.sort();
  if (!Expect(found == files.keys(), label + u"-files"_s,
              u"%1 holds: %2"_s.arg(path, found.join(u", "_s)))) {
    return false;
  }
  for (auto file = files.cbegin(); file != files.cend(); ++file) {
    if (!Expect(ReadFile(root.filePath(file.key())) == file.value(),
                label + u"-bytes"_s, file.key())) {
      return false;
    }
  }
  return true;
}

auto Battle::ReadFile(const QString& path) const -> QByteArray {
  return ReadBattleFile(path);
}

auto Battle::FileIs(const QString& path, const QByteArray& want,
                    const QString& label) -> bool {
  const auto data = ReadBattleFile(path);
  return Expect(
      data == want, label,
      u"%1: %2 bytes, want %3"_s.arg(path).arg(data.size()).arg(want.size()));
}

auto Battle::FileHas(const QString& path, const QByteArray& needle,
                     const QString& label) -> bool {
  return WaitFor(
      ctx_, [&]() { return ReadBattleFile(path).contains(needle); }, label,
      [&]() {
        return u"%1: %2"_s.arg(
            path, QString::fromLatin1(ReadBattleFile(path).left(60)));
      });
}

auto Battle::FileStarts(const QString& path, const QByteArray& head,
                        const QString& label) -> bool {
  const auto data = ReadBattleFile(path);
  return Expect(data.startsWith(head), label,
                u"%1: %2"_s.arg(path, QString::fromLatin1(data.left(40))));
}

// --- Windows opened from here
// -------------------------------------------------

auto Battle::OpenKeyMgmt(const QString& listed_email) -> KeyMgmt {
  QTableView* table = nullptr;
  if (Live(ctx_) && window_ != nullptr) {
    table = OpenKeyMgmtTable(ctx_, window_, listed_email);
  }
  return {*this, table != nullptr ? table->window() : nullptr, table};
}

auto Battle::OpenDetails(const QString& email) -> KeyDetails {
  QWidget* dialog = nullptr;
  if (Live(ctx_) && window_ != nullptr) {
    auto* action = window_->findChild<QAction*>(u"show_key_details"_s);
    if (Expect(action != nullptr, u"show-details-available"_s) &&
        Select(email)) {
      dialog = Opens(
          ctx_, [action]() { action->trigger(); }, kKeyDetailsClass,
          u"key-details-shown"_s);
    }
  }
  return {*this, dialog, email};
}

auto Battle::OpenSettings(const char* page_class) -> SettingsDialog {
  std::pair<QWidget*, QWidget*> opened{nullptr, nullptr};
  if (Live(ctx_) && window_ != nullptr && page_class != nullptr) {
    opened = OpenSettingsPage(ctx_, window_, page_class);
  } else if (Live(ctx_) && window_ != nullptr) {
    auto* action = window_->findChild<QAction*>(u"settings"_s);
    auto* dialog = Opens(
        ctx_, [&]() { Trigger(ctx_, action, u"settings"_s); },
        kSettingsDialogClass, u"settings-dialog-shown"_s);
    opened = {dialog, dialog};
  }
  return {*this, opened.first, opened.second};
}

}  // namespace GpgFrontend::Screenshot::Prim
