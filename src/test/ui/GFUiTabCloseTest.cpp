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
// Closing editor tabs end to end: the one close path, driven on the GUI thread
// with the dialogs replaced, over plain-text tabs and a module's own document.
//
// Nothing may be closed or wiped before every question has been answered and
// every save has succeeded; that is a property of the whole path, which is why
// these tests build a real TextEdit rather than checking a helper.

#include <gtest/gtest.h>

#include <QFile>
#include <QTemporaryDir>

#include "GpgFrontendTest.h"
#include "core/function/CacheManager.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "host/SdkTestContext.h"
#include "sdk/GFSDKBuffer.h"
#include "sdk/GFSDKUI.h"
#include "ui/function/TabManagement.h"
#include "ui/lua/LuaMounts.h"
#include "ui/lua/NativeInstances.h"
#include "ui/widgets/EditorEmptyView.h"
#include "ui/widgets/OpenTabsPopup.h"
#include "ui/widgets/PlainTextEditorPage.h"
#include "ui/widgets/TextEdit.h"
#include "ui/widgets/TextEditTabWidget.h"

namespace GpgFrontend::Test {

namespace {

constexpr auto kOwner = "com.example.tabclose.owner";

/// The user's answers, given without a dialog, and what was asked.
struct Answers {
  UI::SaveChoice one = UI::SaveChoice::kDISCARD;
  std::optional<QSet<quint64>> many = QSet<quint64>{};
  QString save_path;
  std::function<void()> while_asking;

  /// "Close anyway" for a document whose module failed while closing it.
  bool close_failed = false;

  int asked_one = 0;
  int asked_many = 0;
  int save_failed = 0;
  QList<quint64> asked_failed;
  QList<quint64> listed;
};

class FakePrompter : public UI::TabClosePrompter {
 public:
  explicit FakePrompter(std::shared_ptr<Answers> a) : a_(std::move(a)) {}

  auto AskSaveOne(QWidget*, const UI::UnsavedTab& tab)
      -> UI::SaveChoice override {
    ++a_->asked_one;
    a_->listed = {tab.id};
    if (a_->while_asking) a_->while_asking();
    return a_->one;
  }

  auto AskSaveMany(QWidget*, const QList<UI::UnsavedTab>& tabs)
      -> std::optional<QSet<quint64>> override {
    ++a_->asked_many;
    a_->listed.clear();
    for (const auto& t : tabs) a_->listed.append(t.id);
    if (a_->while_asking) a_->while_asking();
    return a_->many;
  }

  auto ChooseSavePath(QWidget*, const QString&, const QString&)
      -> QString override {
    return a_->save_path;
  }

  void SaveFailed(QWidget*, const QString&, const QString&) override {
    ++a_->save_failed;
  }

  auto AskCloseFailed(QWidget*, const UI::UnsavedTab& tab) -> bool override {
    a_->asked_failed.append(tab.id);
    return a_->close_failed;
  }

 private:
  std::shared_ptr<Answers> a_;
};

/// What the module's document view was asked, and how it answers.
struct ViewLog {
  int decided_save = 0;
  int decided_discard = 0;
  int requested = 0;
  int wiped = 0;
  /// close_decided(save): 0 closes; 1 keeps (the save left changes unsaved);
  /// -1 takes no decision; -2 the view failed.
  int save_result = 0;
  /// close_decided(discard), the same way.
  int discard_result = 0;
  /// close_requested: 0 may close; 1 keeps; -1 the view failed.
  int requested_result = 0;
  /// prepare_recovery: 0 hands its recovery copy over; 1 cannot (the default,
  /// so a quit asks as it always did).
  int recovery_result = 1;
  int prepared = 0;
  bool dirty = false;
  QByteArray loaded;  ///< what the view was last handed by load()
  /// Run while close_decided(save) works, as a view waiting for its save
  /// runs the event loop.
  std::function<void()> while_saving;
};
ViewLog g_view;
GFSDKContext* g_view_ctx = nullptr;
constexpr auto kRecoveryCopy = "note recovery record";

auto ViewCreate(void*, uint64_t, GFBufferView) -> void* {
  return new QWidget();
}
void ViewLoad(void*, uint64_t, GFBufferView bytes) {
  const auto* data = static_cast<const char*>(GFBufferData(g_view_ctx, bytes));
  g_view.loaded =
      data == nullptr
          ? QByteArray()
          : QByteArray(data,
                       static_cast<qsizetype>(GFBufferSize(g_view_ctx, bytes)));
}
auto ViewCloseRequested(void*, uint64_t) -> int {
  ++g_view.requested;
  return g_view.requested_result;
}
auto ViewCloseDecided(void*, uint64_t, int save) -> int {
  if (save != 0) {
    ++g_view.decided_save;
    if (g_view.while_saving) g_view.while_saving();
    return g_view.save_result;
  }
  ++g_view.decided_discard;
  return g_view.discard_result;
}
void ViewWipe(void*, uint64_t) { ++g_view.wiped; }
auto ViewPrepareRecovery(void*, uint64_t) -> int {
  ++g_view.prepared;
  if (g_view.recovery_result == 0) g_view.dirty = true;
  return g_view.recovery_result;
}
auto ViewIsDirty(void*, uint64_t) -> int { return g_view.dirty ? 1 : 0; }
auto ViewSave(void*, uint64_t) -> GFBufferRef {
  if (!g_view.dirty) return nullptr;
  g_view.dirty = false;
  const QByteArray b(kRecoveryCopy);
  return GFBufferNewFromBytes(g_view_ctx, b.constData(),
                              static_cast<size_t>(b.size()));
}

auto ViewOps() -> GFDocumentWidgetOps {
  GFDocumentWidgetOps ops{};
  ops.struct_size = sizeof(ops);
  ops.load = &ViewLoad;
  ops.wipe_content = &ViewWipe;
  ops.close_requested = &ViewCloseRequested;
  ops.close_decided = &ViewCloseDecided;
  ops.save = &ViewSave;
  ops.is_dirty = &ViewIsDirty;
  ops.prepare_recovery = &ViewPrepareRecovery;
  return ops;
}

/// A view that takes no close decision: it asks the user itself.
auto AskingViewOps() -> GFDocumentWidgetOps {
  auto ops = ViewOps();
  ops.close_decided = nullptr;
  return ops;
}

/// What a module's page (a mailbox, say) was asked.
struct BoxLog {
  int opened = 0;
  int close_asked = 0;
  int wiped = 0;
  bool allow_close = true;
  bool has_subject = true;
  uint32_t ops = GF_CRYPTO_OP_DECRYPT | GF_CRYPTO_OP_VERIFY;
  /// The operation bits the page carries out itself.
  uint32_t takes = 0;
  QList<uint32_t> requested;
  QList<std::pair<quint64, QByteArray>> outputs;
};
BoxLog g_box;

void BoxOpened(void*, uint64_t, GFBufferView) { ++g_box.opened; }
auto BoxCloseRequested(void*, uint64_t) -> int {
  ++g_box.close_asked;
  return g_box.allow_close ? 1 : 0;
}
void BoxWipe(void*, uint64_t) { ++g_box.wiped; }
auto BoxCryptoOps(void*, uint64_t, uint32_t* out) -> int {
  if (!g_box.has_subject) return 1;
  *out = g_box.ops;
  return 0;
}
auto BoxSubject(void*, uint64_t, uint64_t* token) -> GFBufferRef {
  *token = 42;
  const QByteArray b("selected message");
  return GFBufferNewFromBytes(g_view_ctx, b.constData(),
                              static_cast<size_t>(b.size()));
}
void BoxApplyOutput(void*, uint64_t, uint64_t token, GFBufferView bytes) {
  const auto* data = static_cast<const char*>(GFBufferData(g_view_ctx, bytes));
  g_box.outputs.append(
      {token, QByteArray(data, static_cast<qsizetype>(
                                   GFBufferSize(g_view_ctx, bytes)))});
}

auto BoxCryptoRequested(void*, uint64_t, uint32_t op) -> int {
  g_box.requested.append(op);
  return (g_box.takes & op) != 0 ? 1 : 0;
}

auto BoxOps() -> GFPageWidgetOps {
  GFPageWidgetOps ops{};
  ops.struct_size = sizeof(ops);
  ops.opened = &BoxOpened;
  ops.close_requested = &BoxCloseRequested;
  ops.wipe_content = &BoxWipe;
  ops.crypto_ops = &BoxCryptoOps;
  ops.crypto_subject = &BoxSubject;
  ops.apply_output = &BoxApplyOutput;
  ops.crypto_requested = &BoxCryptoRequested;
  return ops;
}

/// A TextEdit on the GUI thread, its prompter replaced, and the fake module
/// document view registered.
class TabCloseTest : public ::testing::Test {
 protected:
  void SetUp() override {
    // The profile is the user's own on an unsharded run: what they had kept
    // for the next start, and their choice to keep it, go back afterwards.
    saved_cache_ =
        CacheManager::GetInstance().LoadDurableCache(u"editor_pages_cache"_s);
    saved_restore_ = SettingItems::kRestoreTextEditorPage.Read(GetSettings());

    g_view = {};
    answers_ = std::make_shared<Answers>();
    owner_ = std::make_unique<SdkTestContext>(
        kOwner, GF_HOST_CAP_UI | GF_HOST_CAP_UI_CUSTOM);
    g_view_ctx = (*owner_)();
    static const auto kOps = ViewOps();
    GFNativeWidgetSpec spec{};
    spec.struct_size = sizeof(spec);
    spec.name = "note";
    spec.kind = GF_NATIVE_DOCUMENT;
    spec.create = &ViewCreate;
    spec.document = &kOps;
    ASSERT_EQ(GFNativeWidgetRegister((*owner_)(), &spec), 0);

    static const auto kAskingOps = AskingViewOps();
    spec.name = "asking";
    spec.document = &kAskingOps;
    ASSERT_EQ(GFNativeWidgetRegister((*owner_)(), &spec), 0);

    g_box = {};
    static const auto kBoxOps = BoxOps();
    GFNativeWidgetSpec box{};
    box.struct_size = sizeof(box);
    box.name = "box";
    box.title = "Mailbox";
    box.kind = GF_NATIVE_PAGE;
    box.create = &ViewCreate;
    box.page = &kBoxOps;
    ASSERT_EQ(GFNativeWidgetRegister((*owner_)(), &box), 0);

    RunOnMainThread([this] {
      edit_ = new UI::TextEdit(nullptr);
      edit_->SetTabClosePrompter(std::make_unique<FakePrompter>(answers_));
      // Only what each test opens: the default workspace tab goes.
      Tabs()->clear();
    });
  }

  void TearDown() override {
    RunOnMainThread([this] {
      // Nothing a quit cached here may come back in the profile's next start.
      Tabs()->clear();
      Tabs()->SlotRefreshRecoveryCache();
      delete edit_;
    });
    // What the test wrote is replaced by what was there before it, entries a
    // test left unrestorable included.
    CacheManager::GetInstance().SaveDurableCache(u"editor_pages_cache"_s,
                                                 saved_cache_, true);
    SetRestore(saved_restore_);
    GFNativeWidgetUnregister((*owner_)(), "note");
    GFNativeWidgetUnregister((*owner_)(), "asking");
    GFNativeWidgetUnregister((*owner_)(), "box");
    owner_.reset();
  }

  auto Tabs() -> UI::TextEditTabWidget* { return edit_->TabWidget(); }

  /// Restore text editor pages; written when the settings object goes.
  static void SetRestore(bool on) {
    auto settings = GetSettings();
    SettingItems::kRestoreTextEditorPage.Write(settings, on);
  }

  /// A plain-text tab holding @p text, modified unless @p clean.
  auto Plain(const QString& title, const QString& text, bool clean = false,
             const QString& path = {}) -> quint64 {
    Tabs()->SlotNewTabWithContent(title, text);
    auto* page = Tabs()->CurTextPage();
    if (!path.isEmpty()) page->SetFilePath(path);
    page->GetTextPage()->document()->setModified(!clean);
    Tabs()->RefreshTabLabels();
    return UI::TextEditTabWidget::TabIdOf(page);
  }

  /// A document the module persists itself, modified unless @p clean. Its
  /// view is @p widget: "note" carries out the user's choice, "asking" asks
  /// the user itself.
  auto Note(const QString& title, bool clean = false,
            const QString& widget = u"note"_s) -> quint64 {
    auto* page = qobject_cast<UI::PlainTextEditorPage*>(
        edit_->SlotNewCustomTab(u"tabclose_note"_s, title, QIcon(), {}));
    EXPECT_TRUE(page->MountNativeView(QString(kOwner) + u"."_s + widget));
    page->SetModulePersisted(true);
    page->GetTextPage()->document()->setModified(!clean);
    return UI::TextEditTabWidget::TabIdOf(page);
  }

  auto Page(quint64 id) -> UI::PlainTextEditorPage* {
    return qobject_cast<UI::PlainTextEditorPage*>(Tabs()->PageForTab(id));
  }

  auto TextOf(quint64 id) -> QString {
    auto* p = Page(id);
    return p == nullptr ? QString() : p->GetTextPage()->toPlainText();
  }

  /// The module's page, opened (or raised) the way View Open does.
  auto Box() -> quint64 {
    UI::Lua::MountInfo m;
    m.id = u"mailbox"_s;
    m.kind = UI::Lua::AnchorKind::kPAGE;
    m.widget = QString(kOwner) + u".box"_s;
    EXPECT_EQ(Tabs()->OpenModulePage(kOwner, m, {}), GF_CMD_OK);
    return UI::TextEditTabWidget::TabIdOf(Tabs()->CurModulePage());
  }

  UI::TextEdit* edit_ = nullptr;
  QJsonDocument saved_cache_;
  bool saved_restore_ = false;
  std::shared_ptr<Answers> answers_;
  std::unique_ptr<SdkTestContext> owner_;
};

}  // namespace

TEST_F(TabCloseTest, CancelLeavesEveryTargetOpenAndUntouched) {
  RunOnMainThread([this] {
    const auto a = Plain(u"a.txt"_s, u"alpha"_s);
    const auto b = Plain(u"b.txt"_s, u"beta"_s);
    const auto n = Note(u"n.textpack"_s);
    const auto c = Plain(u"c.txt"_s, u"gamma"_s, true);
    answers_->many = std::nullopt;

    const auto outcome = edit_->CloseTabs({a, b, n, c});

    EXPECT_TRUE(outcome.cancelled);
    EXPECT_TRUE(outcome.closed.isEmpty());
    EXPECT_EQ(answers_->asked_many, 1);
    EXPECT_EQ(answers_->listed, (QList<quint64>{a, b, n}))
        << "the unsaved ones, in the order of the strip";
    EXPECT_EQ(TextOf(a), u"alpha"_s);
    EXPECT_EQ(TextOf(b), u"beta"_s);
    EXPECT_NE(Page(n), nullptr);
    EXPECT_EQ(TextOf(c), u"gamma"_s) << "an unmodified target stays too";
  });
  EXPECT_EQ(g_view.decided_save + g_view.decided_discard, 0)
      << "the module is not asked to do anything before the user decides";
  EXPECT_EQ(g_view.requested, 0);
  EXPECT_EQ(g_view.wiped, 0);
}

TEST_F(TabCloseTest, AMixedBulkCloseAsksOnceAndCarriesOutEachAnswer) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto path = dir.filePath(u"a.txt"_s);

  RunOnMainThread([&] {
    const auto a = Plain(u"a.txt"_s, u"saved text"_s, false, path);
    const auto b = Plain(u"b.txt"_s, u"thrown away"_s);
    const auto n = Note(u"n.textpack"_s);
    const auto c = Plain(u"c.txt"_s, u"clean"_s, true);
    answers_->many = QSet<quint64>{a, n};

    const auto outcome = edit_->CloseTabs({a, b, n, c});

    EXPECT_FALSE(outcome.cancelled);
    EXPECT_TRUE(outcome.kept.isEmpty());
    EXPECT_EQ(QSet<quint64>(outcome.closed.cbegin(), outcome.closed.cend()),
              (QSet<quint64>{a, b, n, c}));
    EXPECT_EQ(answers_->asked_many, 1);
    EXPECT_EQ(answers_->asked_one, 0);
    EXPECT_EQ(Tabs()->count(), 0);
  });

  QFile f(path);
  ASSERT_TRUE(f.open(QIODevice::ReadOnly));
  EXPECT_EQ(f.readAll(), QByteArray("saved text"));
  EXPECT_EQ(g_view.decided_save, 1);
  EXPECT_EQ(g_view.decided_discard, 0);
  EXPECT_EQ(g_view.requested, 0)
      << "a view that takes the Host's decision is not asked again";
}

TEST_F(TabCloseTest, AFailedSaveKeepsThatTabWithItsContent) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  // A folder that does not exist: the write fails.
  const auto path = dir.filePath(u"missing/a.txt"_s);

  RunOnMainThread([&] {
    const auto a = Plain(u"a.txt"_s, u"precious"_s, false, path);
    const auto c = Plain(u"c.txt"_s, u"clean"_s, true);
    answers_->one = UI::SaveChoice::kSAVE;

    const auto outcome = edit_->CloseTabs({a, c});

    EXPECT_FALSE(outcome.cancelled);
    EXPECT_EQ(outcome.kept, QList<quint64>{a});
    EXPECT_EQ(outcome.closed, QList<quint64>{c});
    EXPECT_EQ(answers_->save_failed, 1);
    EXPECT_EQ(TextOf(a), u"precious"_s);
    EXPECT_TRUE(UI::TextEditTabWidget::IsPageModified(Page(a)));
  });
}

TEST_F(TabCloseTest, ACancelledSaveAsKeepsAnUntitledTab) {
  RunOnMainThread([&] {
    const auto a = Plain(u"untitled9.txt"_s, u"draft"_s);
    answers_->one = UI::SaveChoice::kSAVE;
    answers_->save_path.clear();  // the user cancels the file dialog

    const auto outcome = edit_->CloseTabs({a});

    EXPECT_EQ(outcome.kept, QList<quint64>{a});
    EXPECT_EQ(TextOf(a), u"draft"_s);
  });
}

TEST_F(TabCloseTest, ANoteSavedFromAnOlderCiphertextStaysOpenAndModified) {
  // Its encrypted snapshot is older than its text: saving writes that
  // snapshot, and the newer edits are still unsaved.
  g_view.save_result = 1;

  RunOnMainThread([&] {
    const auto n = Note(u"n.textpack"_s);
    const auto c = Plain(u"c.txt"_s, u"clean"_s, true);

    // Close Unmodified never offers it.
    QList<bool> modified;
    for (const auto id : Tabs()->TabIds()) {
      modified.append(
          UI::TextEditTabWidget::IsPageModified(Tabs()->PageForTab(id)));
    }
    const auto unmodified =
        UI::TabsToClose(UI::TabCloseScope::kUNMODIFIED, 0, modified);
    ASSERT_EQ(unmodified.size(), 1);
    EXPECT_EQ(Tabs()->TabIds().at(unmodified.front()), c);

    answers_->one = UI::SaveChoice::kSAVE;
    const auto outcome = edit_->CloseTabs({n, c});

    EXPECT_EQ(outcome.kept, QList<quint64>{n});
    EXPECT_EQ(outcome.closed, QList<quint64>{c});
    ASSERT_NE(Page(n), nullptr);
    EXPECT_TRUE(UI::TextEditTabWidget::IsPageModified(Page(n)));
  });
  EXPECT_EQ(g_view.decided_save, 1);
  EXPECT_EQ(g_view.wiped, 0) << "kept, so never wiped";
}

TEST_F(TabCloseTest, ACloseOrQuitWhileANoteSavesLeavesItToThatClose) {
  SetRestore(false);  // a quit asks, rather than caching
  RunOnMainThread([&] {
    const auto n = Note(u"n.textpack"_s);
    const auto p = Plain(u"p.txt"_s, u"other"_s);
    answers_->one = UI::SaveChoice::kSAVE;
    UI::TabCloseOutcome again;
    bool quit = true;
    g_view.while_saving = [&] {
      // Closed again and quit while the note saves.
      again = edit_->CloseTabs({n});
      quit = edit_->MaybeSaveAnyTab();
    };

    const auto outcome = edit_->CloseTabs({n});

    EXPECT_EQ(again.kept, QList<quint64>{n}) << "left to the close under way";
    EXPECT_TRUE(again.closed.isEmpty());
    EXPECT_FALSE(quit) << "the quit waits for that close";
    EXPECT_EQ(outcome.closed, QList<quint64>{n});
    EXPECT_NE(Page(p), nullptr) << "the quit asked about and closed nothing";
    // Done: the tab is no longer under way, and a quit asks again.
    answers_->one = UI::SaveChoice::kCANCEL;
    EXPECT_FALSE(edit_->MaybeSaveAnyTab());
  });
  EXPECT_EQ(answers_->asked_one, 2)
      << "the close, then the last quit; once each";
  EXPECT_EQ(g_view.decided_save, 1);
  EXPECT_GE(g_view.wiped, 1) << "wiped once it is really closing";
}

TEST_F(TabCloseTest, ATabThatDisappearsDuringTheQuestionIsLeftAlone) {
  RunOnMainThread([&] {
    const auto a = Plain(u"a.txt"_s, u"one"_s);
    const auto b = Plain(u"b.txt"_s, u"two"_s);
    const auto c = Plain(u"c.txt"_s, u"three"_s, true);
    answers_->while_asking = [&] {
      auto* gone = Tabs()->PageForTab(b);
      Tabs()->removeTab(Tabs()->indexOf(gone));
      delete gone;
    };

    const auto outcome = edit_->CloseTabs({a, b, c});

    EXPECT_FALSE(outcome.cancelled);
    EXPECT_EQ(QSet<quint64>(outcome.closed.cbegin(), outcome.closed.cend()),
              (QSet<quint64>{a, c}));
    EXPECT_EQ(Tabs()->count(), 0);
  });
}

TEST_F(TabCloseTest, ClosingABackgroundTabKeepsTheActiveDocument) {
  RunOnMainThread([&] {
    const auto a = Plain(u"a.txt"_s, u"a"_s, true);
    const auto b = Plain(u"b.txt"_s, u"b"_s, true);
    const auto c = Plain(u"c.txt"_s, u"c"_s, true);
    Tabs()->setCurrentWidget(Tabs()->PageForTab(b));

    edit_->CloseTabs({a, c});

    EXPECT_EQ(UI::TextEditTabWidget::TabIdOf(Tabs()->currentWidget()), b);
  });
}

TEST_F(TabCloseTest, ClosingTheActiveTabShowsTheOneUsedBeforeIt) {
  RunOnMainThread([&] {
    const auto a = Plain(u"a.txt"_s, u"a"_s, true);
    const auto b = Plain(u"b.txt"_s, u"b"_s, true);
    const auto c = Plain(u"c.txt"_s, u"c"_s, true);
    Q_UNUSED(b);
    // Used: c, then a; b is c's visual neighbour, which Qt would show.
    Tabs()->setCurrentWidget(Tabs()->PageForTab(a));
    Tabs()->setCurrentWidget(Tabs()->PageForTab(c));

    edit_->CloseTabs({c});

    EXPECT_EQ(UI::TextEditTabWidget::TabIdOf(Tabs()->currentWidget()), a);
  });
}

// A view whose module throws while closing its document answers "failed". The
// tab is not dropped on that, and not silently kept either: the user is asked.
TEST_F(TabCloseTest, AViewThatFailedToSaveIsKeptUnlessTheUserClosesIt) {
  g_view.save_result = -2;

  RunOnMainThread([&] {
    const auto n = Note(u"n.textpack"_s);
    answers_->one = UI::SaveChoice::kSAVE;

    auto outcome = edit_->CloseTabs({n});
    EXPECT_EQ(outcome.kept, QList<quint64>{n});
    EXPECT_FALSE(outcome.cancelled);
    EXPECT_NE(Page(n), nullptr);
    EXPECT_EQ(answers_->asked_failed, QList<quint64>{n});
    EXPECT_EQ(g_view.requested, 0)
        << "a view that failed is not asked a second way";

    answers_->close_failed = true;
    outcome = edit_->CloseTabs({n});
    EXPECT_EQ(outcome.closed, QList<quint64>{n});
    EXPECT_EQ(Page(n), nullptr);
    EXPECT_EQ(answers_->asked_failed, (QList<quint64>{n, n}));
  });
}

TEST_F(TabCloseTest, AViewThatFailedToDiscardIsKeptUnlessTheUserClosesIt) {
  g_view.discard_result = -2;

  RunOnMainThread([&] {
    const auto n = Note(u"n.textpack"_s);
    const auto a = Plain(u"a.txt"_s, u"alpha"_s, true);
    answers_->one = UI::SaveChoice::kDISCARD;

    auto outcome = edit_->CloseTabs({n, a});
    EXPECT_EQ(outcome.kept, QList<quint64>{n});
    EXPECT_EQ(outcome.closed, QList<quint64>{a}) << "the others go on";
    EXPECT_EQ(answers_->asked_failed, QList<quint64>{n});

    answers_->close_failed = true;
    outcome = edit_->CloseTabs({n});
    EXPECT_EQ(outcome.closed, QList<quint64>{n});
  });
}

TEST_F(TabCloseTest, AnUnmodifiedDocumentWhoseViewFailedIsAskedAboutToo) {
  g_view.requested_result = -1;

  RunOnMainThread([&] {
    const auto n = Note(u"n.textpack"_s, true);

    auto outcome = edit_->CloseTabs({n});
    EXPECT_EQ(outcome.kept, QList<quint64>{n});
    EXPECT_EQ(answers_->asked_one, 0) << "nothing unsaved the Host knows of";
    EXPECT_EQ(answers_->asked_failed, QList<quint64>{n});

    answers_->close_failed = true;
    outcome = edit_->CloseTabs({n});
    EXPECT_EQ(outcome.closed, QList<quint64>{n});
  });
}

TEST_F(TabCloseTest, AViewThatTakesNoDecisionAndThenFailsIsAskedAboutOnce) {
  // close_decided: not supported; close_requested, asked instead, fails.
  g_view.save_result = -1;
  g_view.requested_result = -1;

  RunOnMainThread([&] {
    const auto n = Note(u"n.textpack"_s);
    answers_->one = UI::SaveChoice::kSAVE;

    const auto outcome = edit_->CloseTabs({n});
    EXPECT_EQ(outcome.kept, QList<quint64>{n});
    EXPECT_EQ(g_view.requested, 1);
    EXPECT_EQ(answers_->asked_failed, QList<quint64>{n});
  });
}

TEST_F(TabCloseTest, AViewThatRefusesIsKeptWithoutTheQuestion) {
  // Its own answer, after its own question to the user or a failed save: no
  // second question from the Host.
  g_view.save_result = 1;
  g_view.requested_result = 1;

  RunOnMainThread([&] {
    const auto n = Note(u"n.textpack"_s);
    const auto asking = Note(u"asking.textpack"_s, false, u"asking"_s);
    answers_->one = UI::SaveChoice::kSAVE;
    answers_->close_failed = true;

    auto outcome = edit_->CloseTabs({n});
    EXPECT_EQ(outcome.kept, QList<quint64>{n});

    outcome = edit_->CloseTabs({asking});
    EXPECT_TRUE(outcome.cancelled);
    EXPECT_NE(Page(asking), nullptr);

    EXPECT_TRUE(answers_->asked_failed.isEmpty());
  });
}

TEST_F(TabCloseTest, AViewThatAsksItselfAndFailsIsTheUsersToClose) {
  g_view.requested_result = -1;

  RunOnMainThread([&] {
    const auto n = Note(u"asking.textpack"_s, false, u"asking"_s);
    const auto a = Plain(u"a.txt"_s, u"alpha"_s, true);

    // Keep: as when the view itself says no, the whole close stops there.
    auto outcome = edit_->CloseTabs({n, a});
    EXPECT_TRUE(outcome.cancelled);
    EXPECT_NE(Page(n), nullptr);
    EXPECT_EQ(TextOf(a), u"alpha"_s);
    EXPECT_EQ(answers_->asked_one, 0) << "this view asks for itself";
    EXPECT_EQ(answers_->asked_failed, QList<quint64>{n});

    answers_->close_failed = true;
    outcome = edit_->CloseTabs({n, a});
    EXPECT_FALSE(outcome.cancelled);
    EXPECT_EQ(outcome.closed, (QList<quint64>{n, a}));
  });
}

TEST_F(TabCloseTest, QuittingWithAViewThatFailsAsksAndObeys) {
  SetRestore(false);
  g_view.discard_result = -2;

  RunOnMainThread([&] {
    const auto n = Note(u"n.textpack"_s);
    answers_->one = UI::SaveChoice::kDISCARD;

    EXPECT_FALSE(edit_->MaybeSaveAnyTab()) << "kept: the quit is cancelled";
    EXPECT_NE(Page(n), nullptr);
    EXPECT_EQ(answers_->asked_failed, QList<quint64>{n});

    // No longer stuck until the module is deactivated.
    answers_->close_failed = true;
    EXPECT_TRUE(edit_->MaybeSaveAnyTab());
    EXPECT_EQ(answers_->asked_failed, (QList<quint64>{n, n}));
  });
}

TEST_F(TabCloseTest, AModuleDocumentIsAskedAboutInTheHostsDialog) {
  RunOnMainThread([&] {
    const auto n = Note(u"n.textpack"_s);
    answers_->one = UI::SaveChoice::kDISCARD;

    const auto outcome = edit_->CloseTabs({n});

    EXPECT_EQ(outcome.closed, QList<quint64>{n});
    EXPECT_EQ(answers_->asked_one, 1);
  });
  EXPECT_EQ(g_view.decided_discard, 1);
  // Wiped by the close itself and again by the page's close event, as before.
  EXPECT_GE(g_view.wiped, 1) << "wiped once it is really closing";
}

TEST_F(TabCloseTest, QuittingWithAModifiedNoteAndCancelKeepsEverything) {
  RunOnMainThread([&] {
    const auto n = Note(u"n.textpack"_s);
    const auto a = Plain(u"a.txt"_s, u"alpha"_s, true);
    answers_->one = UI::SaveChoice::kCANCEL;

    EXPECT_FALSE(edit_->MaybeSaveAnyTab());
    EXPECT_NE(Page(n), nullptr);
    EXPECT_EQ(TextOf(a), u"alpha"_s);
  });
  EXPECT_EQ(g_view.decided_save + g_view.decided_discard, 0);
}

TEST_F(TabCloseTest, QuittingKeepsANoteInTheRecoveryCacheWithoutAsking) {
  SetRestore(true);
  g_view.recovery_result = 0;
  RunOnMainThread([&] {
    const auto n = Note(u"n.textpack"_s);

    EXPECT_TRUE(edit_->MaybeSaveAnyTab());
    EXPECT_EQ(answers_->asked_one + answers_->asked_many, 0);
    // What the view handed over is what the cache holds for the tab.
    EXPECT_EQ(TextOf(n), QString::fromLatin1(kRecoveryCopy));

    const auto cache =
        CacheManager::GetInstance().LoadDurableCache(u"editor_pages_cache"_s);
    const auto pages = cache.object().value(u"pages"_s).toArray();
    ASSERT_EQ(pages.size(), 1);
    EXPECT_EQ(pages.at(0).toObject().value(u"title"_s).toString(),
              u"n.textpack"_s);
  });
  EXPECT_EQ(g_view.prepared, 1);
  EXPECT_EQ(g_view.decided_save + g_view.decided_discard, 0)
      << "neither saved nor discarded: kept";
  EXPECT_EQ(g_view.requested, 0);
}

// A module that goes away while its document is open: the page holds the last
// record the view handed over, never shows it as editable text, never saves
// it as a file, keeps it for recovery, and hands it back when the view is
// mounted again.
TEST_F(TabCloseTest, AWithdrawnNoteIsHeldUntilItsModuleReturns) {
  SetRestore(true);
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto target = dir.filePath(u"n.json"_s);

  RunOnMainThread([&] {
    const auto n = Note(u"n.textpack"_s);
    auto* page = Page(n);
    ASSERT_NE(page, nullptr);
    // The record the view last handed over, as a snapshot pulls it.
    g_view.dirty = true;
    page->FlushPrimaryView();
    ASSERT_EQ(TextOf(n), QString::fromLatin1(kRecoveryCopy));

    UI::NativeInstances::Instance().WithdrawAll(QString::fromLatin1(kOwner));

    EXPECT_TRUE(page->AwaitsModule());
    EXPECT_FALSE(page->IsModulePersisted()) << "no longer the view's to save";
    EXPECT_EQ(page->PrimaryView(), nullptr);
    EXPECT_TRUE(page->GetTextPage()->isHidden()) << "not shown as source";
    EXPECT_TRUE(page->GetTextPage()->isReadOnly());
    EXPECT_TRUE(page->GetTextPage()->document()->isModified());
    EXPECT_EQ(TextOf(n), QString::fromLatin1(kRecoveryCopy));
    bool has_opinion = false;
    EXPECT_TRUE(page->PrimaryViewCryptoOperations(has_opinion).isEmpty());
    EXPECT_TRUE(has_opinion) << "no operation applies to the record";

    // The Host does not write the module's record out as a file.
    answers_->save_path = target;
    EXPECT_FALSE(edit_->SlotSaveAs());
    EXPECT_EQ(answers_->save_failed, 1);
    EXPECT_FALSE(QFileInfo::exists(target));

    // Kept for the next start, marked as the module's.
    Tabs()->SlotRefreshRecoveryCache();
    const auto cache =
        CacheManager::GetInstance().LoadDurableCache(u"editor_pages_cache"_s);
    const auto pages = cache.object().value(u"pages"_s).toArray();
    ASSERT_EQ(pages.size(), 1);
    EXPECT_TRUE(pages.at(0).toObject().value(u"module_persisted"_s).toBool());

    // Closing it asks; Save cannot be done, so the tab stays with its record.
    answers_->one = UI::SaveChoice::kSAVE;
    edit_->CloseTabs({n});
    EXPECT_EQ(answers_->asked_one, 1);
    ASSERT_NE(Page(n), nullptr);
    EXPECT_EQ(TextOf(n), QString::fromLatin1(kRecoveryCopy));

    // The module is back: its view is mounted again and given the record.
    g_view.loaded.clear();
    ASSERT_TRUE(page->MountNativeView(QString(kOwner) + u".note"_s));
    page->SetModulePersisted(true);
    EXPECT_FALSE(page->AwaitsModule());
    EXPECT_TRUE(page->IsModulePersisted());
    EXPECT_EQ(g_view.loaded, QByteArray(kRecoveryCopy));
  });
  EXPECT_EQ(g_view.decided_save + g_view.decided_discard, 0);
}

// Quitting with a held record and restore on keeps it without asking; with
// restore off it is asked about, and Discard lets it go.
TEST_F(TabCloseTest, AHeldNoteIsKeptOnQuitOrAskedAbout) {
  SetRestore(true);
  RunOnMainThread([&] {
    const auto n = Note(u"n.textpack"_s);
    g_view.dirty = true;
    Page(n)->FlushPrimaryView();
    UI::NativeInstances::Instance().WithdrawAll(QString::fromLatin1(kOwner));
    ASSERT_TRUE(Page(n)->AwaitsModule());

    EXPECT_TRUE(edit_->MaybeSaveAnyTab());
    EXPECT_EQ(answers_->asked_one + answers_->asked_many, 0);
  });

  SetRestore(false);
  RunOnMainThread([&] {
    const auto n = UI::TextEditTabWidget::TabIdOf(Tabs()->CurTextPage());
    answers_->one = UI::SaveChoice::kDISCARD;
    edit_->CloseTabs({n});
    EXPECT_EQ(answers_->asked_one, 1);
    EXPECT_EQ(Page(n), nullptr);
  });
}

// An entry that could not be restored (its key is not available) survives
// every later snapshot instead of being dropped by the first autosave.
TEST_F(TabCloseTest, AnEntryThatCouldNotBeRestoredIsKept) {
  SetRestore(true);
  QJsonObject lost;
  lost[u"title"_s] = u"lost.txt"_s;
  lost[u"type"_s] = u"text"_s;
  lost[u"recovery_type"_s] = u"text_editor"_s;
  lost[u"content"_s] = QString::fromLatin1(QByteArray("ciphertext").toBase64());
  lost[u"key_id"_s] = u"00112233"_s;  // no such key
  QJsonObject root;
  root[u"version"_s] = 2;
  root[u"pages"_s] = QJsonArray{lost};
  CacheManager::GetInstance().SaveDurableCache(u"editor_pages_cache"_s,
                                               QJsonDocument(root), true);

  RunOnMainThread([&] {
    Tabs()->SlotRestoreTextEditorsCacheNow();
    EXPECT_EQ(Tabs()->count(), 0) << "nothing to restore it with";

    // Typing in a new tab takes a snapshot; the lost entry goes with it.
    Plain(u"a.txt"_s, u"alpha"_s);
    Tabs()->SlotRefreshRecoveryCache();
    const auto pages = CacheManager::GetInstance()
                           .LoadDurableCache(u"editor_pages_cache"_s)
                           .object()
                           .value(u"pages"_s)
                           .toArray();
    QStringList titles;
    for (const auto& p : pages) {
      titles << p.toObject().value(u"title"_s).toString();
    }
    EXPECT_TRUE(titles.contains(u"lost.txt"_s))
        << titles.join(u", "_s).toStdString();
    EXPECT_TRUE(titles.contains(u"a.txt"_s))
        << titles.join(u", "_s).toStdString();

    // And with the tab closed, it is still there.
    answers_->one = UI::SaveChoice::kDISCARD;
    edit_->CloseTabs(Tabs()->TabIds());
    const auto after = CacheManager::GetInstance()
                           .LoadDurableCache(u"editor_pages_cache"_s)
                           .object()
                           .value(u"pages"_s)
                           .toArray();
    ASSERT_EQ(after.size(), 1);
    EXPECT_EQ(after.at(0).toObject().value(u"title"_s).toString(),
              u"lost.txt"_s);
  });
}

// An unchanged tab is not encrypted again for every snapshot: its entry, and
// so the cache, stays exactly as it was.
TEST_F(TabCloseTest, AnUnchangedTabKeepsItsRecoveryEntry) {
  SetRestore(true);
  RunOnMainThread([&] {
    const auto a = Plain(u"a.txt"_s, u"alpha"_s);
    Tabs()->SlotRefreshRecoveryCache();
    const auto load = [] {
      return CacheManager::GetInstance()
          .LoadDurableCache(u"editor_pages_cache"_s)
          .object();
    };
    const auto first = load();
    ASSERT_EQ(first.value(u"pages"_s).toArray().size(), 1);

    Tabs()->SlotRefreshRecoveryCache();
    EXPECT_EQ(load(), first) << "same ciphertext, same timestamp";

    Page(a)->GetTextPage()->appendPlainText(u"beta"_s);
    Tabs()->SlotRefreshRecoveryCache();
    EXPECT_NE(load().value(u"pages"_s), first.value(u"pages"_s));
  });
}

// The recovery snapshot waits for a pause in typing, but someone who never
// pauses is still saved within the ceiling.
TEST(TabRecoveryCacheTest, ASnapshotWaitsForAPauseButNotPastTheCeiling) {
  using W = UI::TextEditTabWidget;
  // By value: EXPECT_EQ binds a reference, and MinGW cannot import a
  // constexpr member from the DLL.
  EXPECT_EQ(W::RecoveryCacheDelay(0), int{W::kRecoveryCacheIdleMs});
  EXPECT_EQ(W::RecoveryCacheDelay(5000), int{W::kRecoveryCacheIdleMs});
  EXPECT_EQ(W::RecoveryCacheDelay(W::kRecoveryCacheMaxWaitMs - 400), 400);
  EXPECT_EQ(W::RecoveryCacheDelay(W::kRecoveryCacheMaxWaitMs), 0);
  EXPECT_EQ(W::RecoveryCacheDelay(W::kRecoveryCacheMaxWaitMs + 9000), 0);
}

// Every edit a mounted view reports keeps the snapshot pending, not only the
// one that made the tab modified; a snapshot clears it.
TEST_F(TabCloseTest, EveryViewEditKeepsTheRecoverySnapshotPending) {
  SetRestore(true);
  RunOnMainThread([&] {
    auto* page = Page(Note(u"n.textpack"_s));
    Tabs()->SlotRefreshRecoveryCache();
    EXPECT_FALSE(Tabs()->RecoveryCachePending());

    for (int i = 0; i < 3; ++i) {
      EXPECT_EQ(GFNativeDocumentModified((*owner_)(), page->NativeInstanceId()),
                0);
      EXPECT_TRUE(Tabs()->RecoveryCachePending());
    }

    Tabs()->SlotRefreshRecoveryCache();
    EXPECT_FALSE(Tabs()->RecoveryCachePending());
  });
}

// Copying a modified view's bytes into the document leaves it modified, and
// is not reported as the document becoming modified again: no
// DOCUMENT_CHANGED, and no new snapshot scheduled by the snapshot itself.
TEST_F(TabCloseTest, AViewFlushIsNotANewModification) {
  SetRestore(true);
  RunOnMainThread([&] {
    auto* page = Page(Note(u"n.textpack"_s));
    Tabs()->SlotRefreshRecoveryCache();

    int changes = 0;
    QObject::connect(page->GetTextPage()->document(),
                     &QTextDocument::modificationChanged, page,
                     [&changes, page](bool) {
                       if (!page->IsSyncingPrimaryView()) ++changes;
                     });

    g_view.dirty = true;
    page->FlushPrimaryView();
    EXPECT_EQ(page->GetTextPage()->toPlainText(),
              QString::fromLatin1(kRecoveryCopy));
    EXPECT_TRUE(page->GetTextPage()->document()->isModified());
    EXPECT_EQ(changes, 0);
    EXPECT_FALSE(Tabs()->RecoveryCachePending());

    // From a clean document the same flush IS the change, and says so once.
    page->GetTextPage()->document()->setModified(false);
    changes = 0;
    g_view.dirty = true;
    page->FlushPrimaryView();
    EXPECT_TRUE(page->GetTextPage()->document()->isModified());
    EXPECT_EQ(changes, 1);
  });
}

TEST_F(TabCloseTest, QuittingAsksAboutANoteThatCannotHandItsCopyOver) {
  SetRestore(true);
  RunOnMainThread([&] {
    Note(u"n.textpack"_s);
    answers_->one = UI::SaveChoice::kDISCARD;

    EXPECT_TRUE(edit_->MaybeSaveAnyTab());
    EXPECT_EQ(answers_->asked_one, 1);
  });
  EXPECT_EQ(g_view.prepared, 1);
  EXPECT_EQ(g_view.decided_discard, 1);
}

TEST_F(TabCloseTest, QuittingWithRestoreOffAsksAboutANote) {
  SetRestore(false);
  g_view.recovery_result = 0;
  RunOnMainThread([&] {
    Note(u"n.textpack"_s);
    answers_->one = UI::SaveChoice::kDISCARD;

    EXPECT_TRUE(edit_->MaybeSaveAnyTab());
    EXPECT_EQ(answers_->asked_one, 1);
  });
  EXPECT_EQ(g_view.prepared, 0);
  EXPECT_EQ(g_view.decided_discard, 1);
}

TEST_F(TabCloseTest, ACtrlTabSessionStepsOverATabClosedDuringIt) {
  RunOnMainThread([&] {
    const auto a = Plain(u"a.txt"_s, u"a"_s, true);
    const auto b = Plain(u"b.txt"_s, u"b"_s, true);
    const auto c = Plain(u"c.txt"_s, u"c"_s, true);
    // Most recent first: c, b, a.

    Tabs()->StepSwitchSession(1);
    EXPECT_EQ(UI::TextEditTabWidget::TabIdOf(Tabs()->currentWidget()), b);
    EXPECT_TRUE(Tabs()->SwitchSessionActive());

    edit_->CloseTabs({a});
    Tabs()->StepSwitchSession(1);
    EXPECT_EQ(UI::TextEditTabWidget::TabIdOf(Tabs()->currentWidget()), c)
        << "a is gone; the walk wraps to c";

    Tabs()->EndSwitchSession();
    EXPECT_EQ(Tabs()->MruTabIds().front(), c);

    // A quick tap: to the previous document, which becomes the most recent.
    Tabs()->StepSwitchSession(1);
    Tabs()->EndSwitchSession();
    EXPECT_EQ(UI::TextEditTabWidget::TabIdOf(Tabs()->currentWidget()), b);
    EXPECT_EQ(Tabs()->MruTabIds().front(), b);
  });
}

TEST_F(TabCloseTest, TabIdsFollowTheTabsWhenDragged) {
  RunOnMainThread([&] {
    const auto a = Plain(u"a.txt"_s, u"a"_s, true);
    const auto b = Plain(u"b.txt"_s, u"b"_s, true);
    const auto c = Plain(u"c.txt"_s, u"c"_s, true);
    Tabs()->tabBar()->moveTab(0, 2);
    EXPECT_EQ(Tabs()->TabIds(), (QList<quint64>{b, c, a}));

    // "Close to the Right" of b, in the order the strip now shows.
    const auto right =
        UI::TabsToClose(UI::TabCloseScope::kRIGHT, 0, {false, false, false});
    QList<quint64> ids;
    for (const auto i : right) ids.append(Tabs()->TabIds().at(i));
    EXPECT_EQ(ids, (QList<quint64>{c, a}));
  });
}

TEST_F(TabCloseTest, TitlesKeepTheirOwnMarksAndSameNamesAreToldApart) {
  RunOnMainThread([&] {
    const auto star = Plain(u"*draft"_s, u"x"_s);
    const auto dot = Plain(u"● notes"_s, u"y"_s);
    auto* star_page = Tabs()->PageForTab(star);
    EXPECT_EQ(UI::TextEditTabWidget::TabTitleOf(star_page), u"*draft"_s);
    EXPECT_EQ(Tabs()->TabLabel(Tabs()->indexOf(star_page)), u"*draft"_s)
        << "modified, and still its own title";
    EXPECT_EQ(UI::TextEditTabWidget::TabTitleOf(Tabs()->PageForTab(dot)),
              u"● notes"_s);

    Tabs()->SetTabTitle(star_page, u"a&b"_s);
    EXPECT_EQ(Tabs()->TabLabel(Tabs()->indexOf(star_page)), u"a&b"_s);

    const auto one = Plain(u"a.txt"_s, u"1"_s, true, u"/x/one/a.txt"_s);
    const auto two = Plain(u"a.txt"_s, u"2"_s, true, u"/x/two/a.txt"_s);
    EXPECT_EQ(Tabs()->TabLabel(Tabs()->indexOf(Tabs()->PageForTab(one))),
              u"a.txt · one"_s);
    EXPECT_EQ(Tabs()->TabLabel(Tabs()->indexOf(Tabs()->PageForTab(two))),
              u"a.txt · two"_s);
  });
}

TEST_F(TabCloseTest, OpeningAnOpenFileByAnotherPathActivatesItsTab) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto file = dir.filePath(u"f.txt"_s);
  {
    QFile f(file);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    f.write("text");
  }
  const auto link = dir.filePath(u"link.txt"_s);
  ASSERT_TRUE(QFile::link(file, link));

  RunOnMainThread([&] {
    Tabs()->SlotOpenFile(file);
    ASSERT_EQ(Tabs()->count(), 1);
    const auto first = UI::TextEditTabWidget::TabIdOf(Tabs()->currentWidget());
    Plain(u"other.txt"_s, u"o"_s, true);

    Tabs()->SlotOpenFile(link);
    EXPECT_EQ(Tabs()->count(), 2);
    EXPECT_EQ(UI::TextEditTabWidget::TabIdOf(Tabs()->currentWidget()), first);

    Tabs()->setCurrentIndex(1);
    Tabs()->SlotOpenFile(dir.path() + u"/./f.txt"_s);
    EXPECT_EQ(Tabs()->count(), 2);
    EXPECT_EQ(UI::TextEditTabWidget::TabIdOf(Tabs()->currentWidget()), first);
  });
}

// The bar draws its own close buttons, so QTabWidget does not relay its close
// requests by itself; a middle click and a close button both depend on that.
TEST_F(TabCloseTest, AMiddleClickOrTheCloseButtonClosesThatTab) {
  RunOnMainThread([&] {
    const auto a = Plain(u"a.txt"_s, u"a"_s, true);
    const auto b = Plain(u"b.txt"_s, u"b"_s, true);
    auto* bar = Tabs()->tabBar();
    const auto at =
        QPointF(bar->tabRect(Tabs()->indexOf(Tabs()->PageForTab(a))).center());
    const auto global = QPointF(bar->mapToGlobal(at.toPoint()));

    QMouseEvent press(QEvent::MouseButtonPress, at, global, Qt::MiddleButton,
                      Qt::MiddleButton, Qt::NoModifier);
    QApplication::sendEvent(bar, &press);
    QMouseEvent release(QEvent::MouseButtonRelease, at, global,
                        Qt::MiddleButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(bar, &release);

    EXPECT_EQ(Tabs()->PageForTab(a), nullptr);
    ASSERT_NE(Tabs()->PageForTab(b), nullptr);

    // The tab's own close button.
    const int index = Tabs()->indexOf(Tabs()->PageForTab(b));
    auto* button = bar->tabButton(index, QTabBar::RightSide);
    if (button == nullptr) button = bar->tabButton(index, QTabBar::LeftSide);
    ASSERT_NE(button, nullptr);
    qobject_cast<QAbstractButton*>(button)->click();
    EXPECT_EQ(Tabs()->PageForTab(b), nullptr);
  });
}

TEST_F(TabCloseTest, TheEmptyViewReplacesTheTabsWhenTheLastOneCloses) {
  RunOnMainThread([&] {
    auto* empty = edit_->findChild<UI::EditorEmptyView*>();
    ASSERT_NE(empty, nullptr);
    const auto a = Plain(u"a.txt"_s, u"a"_s, true);
    EXPECT_TRUE(empty->isHidden());

    edit_->CloseTabs({a});
    EXPECT_EQ(Tabs()->count(), 0);
    EXPECT_FALSE(empty->isHidden());
    EXPECT_TRUE(Tabs()->isHidden());

    Plain(u"b.txt"_s, u"b"_s, true);
    EXPECT_TRUE(empty->isHidden());
    EXPECT_FALSE(Tabs()->isHidden());
  });
}

TEST_F(TabCloseTest, TheOpenTabsListSearchesAndClosesWithoutLeaving) {
  RunOnMainThread([&] {
    const auto alpha = Plain(u"alpha.txt"_s, u"a"_s, true);
    const auto beta = Plain(u"beta.txt"_s, u"b"_s, true);
    const auto alphabet = Plain(u"alphabet.txt"_s, u"c"_s, true);

    UI::OpenTabsPopup popup(edit_);
    popup.Open();
    EXPECT_EQ(popup.ListedIds(), (QList<quint64>{alphabet, beta, alpha}))
        << "most recently used first";
    EXPECT_EQ(popup.SelectedId(), alphabet) << "the current tab";

    popup.SetQuery(u"zzz"_s);
    EXPECT_TRUE(popup.ListedIds().isEmpty());

    popup.SetQuery(u"ALPHA"_s);
    EXPECT_EQ(popup.ListedIds(), (QList<quint64>{alphabet, alpha}));

    popup.CloseSelected();  // alphabet
    EXPECT_EQ(Tabs()->PageForTab(alphabet), nullptr);
    EXPECT_EQ(popup.ListedIds(), QList<quint64>{alpha}) << "the query stays";
    EXPECT_EQ(popup.SelectedId(), alpha) << "the neighbour is selected";
  });
}

// A page is one tab per mount: opening it again raises it.
TEST_F(TabCloseTest, AModulePageIsOneTabThatAnotherOpenRaises) {
  RunOnMainThread([this] {
    const auto box = Box();
    ASSERT_NE(box, 0U);
    EXPECT_EQ(Tabs()->tabText(Tabs()->currentIndex()), u"Mailbox"_s);
    const auto a = Plain(u"a.txt"_s, u"alpha"_s, true);
    EXPECT_EQ(Tabs()->CurModulePage(), nullptr);

    EXPECT_EQ(Box(), box);
    EXPECT_EQ(Tabs()->count(), 2);
    EXPECT_EQ(UI::TextEditTabWidget::TabIdOf(Tabs()->currentWidget()), box);
    EXPECT_NE(a, box);

    quint64 token = 0;
    EXPECT_EQ(edit_->CurPageSubjectForOperation(&token),
              std::optional<QByteArray>("selected message"));
    EXPECT_EQ(token, 42U);
  });
  EXPECT_EQ(g_box.opened, 2);
}

// The Operations menu runs only what reads a page's subject: it is never
// written back, so there is nowhere for an encrypted or signed copy to go.
TEST_F(TabCloseTest, AModulePageOffersOnlyOperationsThatReadItsSubject) {
  RunOnMainThread([this] {
    Box();
    bool has_opinion = false;
    EXPECT_EQ(Tabs()->CurPageCryptoOperations(has_opinion),
              (QStringList{u"decrypt"_s, u"verify"_s}));
    EXPECT_TRUE(has_opinion);

    g_box.ops =
        GF_CRYPTO_OP_ENCRYPT | GF_CRYPTO_OP_SIGN | GF_CRYPTO_OP_DECRYPT_VERIFY;
    EXPECT_EQ(Tabs()->CurPageCryptoOperations(has_opinion),
              QStringList{u"decrypt_verify"_s});

    g_box.has_subject = false;
    EXPECT_TRUE(Tabs()->CurPageCryptoOperations(has_opinion).isEmpty());
    EXPECT_TRUE(has_opinion) << "nothing selected: nothing applies";
  });
}

// A page may run an operation itself -- on several selected messages, say --
// and is asked by the operation's own bit; an operation that is not one a
// page may offer never reaches it.
TEST_F(TabCloseTest, AModulePageMayCarryOutAnOperationItself) {
  RunOnMainThread([this] {
    Box();
    g_box.takes = GF_CRYPTO_OP_VERIFY;
    EXPECT_TRUE(Tabs()->CurPageCryptoRequested(u"verify"));
    EXPECT_FALSE(Tabs()->CurPageCryptoRequested(u"decrypt"));
    EXPECT_FALSE(Tabs()->CurPageCryptoRequested(u"encrypt"));
    Plain(u"a.txt"_s, u"alpha"_s, true);
    EXPECT_FALSE(Tabs()->CurPageCryptoRequested(u"verify")) << "no page";
  });
  EXPECT_EQ(g_box.requested,
            (QList<uint32_t>{GF_CRYPTO_OP_VERIFY, GF_CRYPTO_OP_DECRYPT}));
}

// Nothing in a page is the user's unsaved work: it closes without the Host's
// question, asking only the module, and forgets what it showed.
TEST_F(TabCloseTest, AModulePageClosesWithoutAQuestionAndIsWiped) {
  RunOnMainThread([this] {
    const auto box = Box();
    const auto a = Plain(u"a.txt"_s, u"alpha"_s, true);

    g_box.allow_close = false;
    auto outcome = edit_->CloseTabs({box});
    EXPECT_TRUE(outcome.closed.isEmpty()) << "the module may still object";
    EXPECT_NE(Tabs()->PageForTab(box), nullptr);

    g_box.allow_close = true;
    outcome = edit_->CloseTabs({box, a});
    EXPECT_FALSE(outcome.cancelled);
    EXPECT_EQ(outcome.closed.size(), 2);
    EXPECT_EQ(Tabs()->count(), 0);
  });
  EXPECT_EQ(answers_->asked_one + answers_->asked_many, 0);
  EXPECT_EQ(g_box.close_asked, 2);
  EXPECT_GE(g_box.wiped, 1);
}

TEST_F(TabCloseTest, AModulePageIsWipedWithEveryTab) {
  RunOnMainThread([this] {
    Box();
    edit_->WipeAllTabs();
  });
  EXPECT_EQ(g_box.wiped, 1);
}

// An operation's output goes to the page it was asked on, with the token of
// the subject it was made from; to a page that has closed, nowhere.
TEST_F(TabCloseTest, AnOperationResultReachesThePageWithItsToken) {
  RunOnMainThread([this] {
    const auto box = Box();
    const QPointer<QWidget> page = Tabs()->PageForTab(box);
    Plain(u"a.txt"_s, u"alpha"_s, true);  // not the current tab any more

    EXPECT_TRUE(
        edit_->SetGFBuffer2Page(page, GFBuffer(QByteArray("plain")), 42));
    edit_->CloseTabs({box});
    EXPECT_FALSE(
        edit_->SetGFBuffer2Page(page, GFBuffer(QByteArray("late")), 42));
  });
  ASSERT_EQ(g_box.outputs.size(), 1);
  EXPECT_EQ(g_box.outputs[0], std::make_pair(quint64{42}, QByteArray("plain")));
}

// A module that goes takes its page with it.
TEST_F(TabCloseTest, AWithdrawnModulesPageCloses) {
  RunOnMainThread([this] {
    Box();
    UI::NativeInstances::Instance().WithdrawAll(kOwner);
  });
  // The close is queued behind the withdrawal; this call runs after it.
  RunOnMainThread([this] { EXPECT_EQ(Tabs()->CurModulePage(), nullptr); });
  RunOnMainThread([this] { EXPECT_EQ(Tabs()->count(), 0); });
}

// A file is read in chunks, and until the last one is in, its tab holds only
// a part of it. Saving then wrote that part over the file: Save and Save As
// refuse until the whole file has been read, and work as before after it.
TEST_F(TabCloseTest, AFileStillBeingReadIsNotSavedOverItself) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto path = dir.filePath(u"loading.txt"_s);
  const QByteArray content(64 * 1024, 'x');
  {
    QFile file(path);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write(content);
  }
  const auto on_disk = [&path] {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
  };

  // One turn of the GUI thread: no chunk can arrive before it ends.
  RunOnMainThread([&] {
    edit_->SlotOpenFile(path);
    auto* page = Tabs()->CurTextPage();
    ASSERT_NE(page, nullptr);
    ASSERT_EQ(page->GetFilePath(), path);
    EXPECT_FALSE(page->ReadDone());

    answers_->save_path = path;
    edit_->SlotSave();
    EXPECT_FALSE(edit_->SlotSaveAs());
    EXPECT_EQ(answers_->save_failed, 2);
  });
  EXPECT_EQ(on_disk(), content);

  ASSERT_TRUE(WaitFor(
      [&] {
        bool done = false;
        RunOnMainThread([&] {
          auto* page = Tabs()->CurTextPage();
          done = page != nullptr && page->ReadDone();
        });
        return done;
      },
      10000));

  RunOnMainThread([&] {
    auto* page = Tabs()->CurTextPage();
    page->GetTextPage()->moveCursor(QTextCursor::End);
    page->GetTextPage()->insertPlainText(u"y"_s);
    edit_->SlotSave();
    EXPECT_EQ(answers_->save_failed, 2);
  });
  EXPECT_EQ(on_disk(), content + "y");
}

}  // namespace GpgFrontend::Test
