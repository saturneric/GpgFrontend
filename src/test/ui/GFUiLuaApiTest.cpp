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

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QMenu>
#include <QSettings>
#include <QShortcut>
#include <QShortcutEvent>
#include <QTemporaryDir>
#include <algorithm>
#include <atomic>
#include <functional>
#include <memory>

#include "GpgFrontendTest.h"
#include "core/function/GlobalSettingStation.h"
#include "core/module/ModuleSettingsPolicy.h"
#include "sdk/GFSDKHostApi.h"
#include "ui/UISignalStation.h"
#include "ui/command/CommandRegistry.h"
#include "ui/lua/LuaAnchors.h"
#include "ui/lua/LuaApi.h"
#include "ui/lua/LuaHost.h"
#include "ui/lua/LuaModuleRuntime.h"
#include "ui/lua/LuaPlacements.h"
#include "ui/lua/NativeWidgetRegistry.h"

/**
 * @file GFUiLuaApiTest.cpp
 * @brief What a module's UI script can and cannot do, through the real
 *        registry. No widget is built: native widget factories are never
 *        called here, and every runtime lives on the test's own thread.
 */

namespace GpgFrontend::Test {

namespace {

using UI::CommandProvider;
using UI::CommandRegistry;
using UI::Lua::LuaModuleRuntime;
using UI::Lua::UiContext;
using UI::Lua::UiDocument;

constexpr auto kProvider = "com.example.luat";
constexpr auto kModule = "com.example.luamod";

// --- the commands a script is tested against ------------------------------

struct Echo {
  static constexpr gf::cmd::Meta kMeta{
      "com.example.luat.echo", "Echo", "", "", 0, 0};
  struct Args {
    gf::cmd::DocumentRef target;
    static constexpr auto Fields() {
      return std::make_tuple(gf::cmd::F("target", &Args::target));
    }
  };
  struct Result {
    qint64 id = 0;
    static constexpr auto Fields() {
      return std::make_tuple(gf::cmd::F("id", &Result::id));
    }
  };
};

std::atomic<int> g_echo_calls{0};
std::atomic<qint64> g_echo_last{0};

auto DoEcho(const gf::cmd::CommandContext&, const Echo::Args& a)
    -> gf::cmd::Outcome<Echo::Result> {
  ++g_echo_calls;
  g_echo_last = a.target.id;
  return gf::cmd::Outcome<Echo::Result>::Success({a.target.id});
}

struct Gpg {
  static constexpr gf::cmd::Meta kMeta{"com.example.luat.gpg", "Gpg", "", "",
                                       GF_HOST_CAP_GPG,        0};
  using Args = gf::cmd::Unit;
  using Result = gf::cmd::Unit;
};

auto DoNothing(const gf::cmd::CommandContext&, const gf::cmd::Unit&)
    -> gf::cmd::Outcome<gf::cmd::Unit> {
  return gf::cmd::Outcome<gf::cmd::Unit>::Success({});
}

struct Secret {
  static constexpr gf::cmd::Meta kMeta{
      "com.example.luat.secret", "Secret", "", "", 0, 0};
  using Args = gf::cmd::Unit;
  struct Result {
    gf::cmd::Blob data;
    static constexpr auto Fields() {
      return std::make_tuple(gf::cmd::F("data", &Result::data));
    }
  };
};

auto DoSecret(const gf::cmd::CommandContext&, const gf::cmd::Unit&)
    -> gf::cmd::Outcome<Secret::Result> {
  return gf::cmd::Outcome<Secret::Result>::Success(
      {UI::MakeHostBlob(GFBuffer(QByteArray("s3cret")))});
}

struct Sink {
  static constexpr gf::cmd::Meta kMeta{
      "com.example.luat.sink", "Sink", "", "", 0, 0};
  struct Args {
    gf::cmd::Blob data;
    static constexpr auto Fields() {
      return std::make_tuple(gf::cmd::F("data", &Args::data));
    }
  };
  using Result = gf::cmd::Unit;
};

std::atomic<int> g_sunk{0};
auto DoSink(const gf::cmd::CommandContext&, const Sink::Args& a)
    -> gf::cmd::Outcome<gf::cmd::Unit> {
  if (QByteArray(a.data.Data(), static_cast<int>(a.data.Size())) == "s3cret") {
    ++g_sunk;
  }
  return gf::cmd::Outcome<gf::cmd::Unit>::Success({});
}

/// Takes one key or a selection, the way key-list actions are invoked.
struct Keys {
  static constexpr gf::cmd::Meta kMeta{
      "com.example.luat.keys", "Keys", "", "", 0, 0};
  struct Args {
    std::optional<gf::cmd::KeyRef> key;
    std::optional<QList<gf::cmd::KeyRef>> keys;
    static constexpr auto Fields() {
      return std::make_tuple(gf::cmd::F("key", &Args::key),
                             gf::cmd::F("keys", &Args::keys));
    }
  };
  using Result = gf::cmd::Unit;
};

auto DoKeys(const gf::cmd::CommandContext&, const Keys::Args&)
    -> gf::cmd::Outcome<gf::cmd::Unit> {
  return gf::cmd::Outcome<gf::cmd::Unit>::Success({});
}

/// Never answers: for continuation limits and teardown.
struct Park {
  static constexpr gf::cmd::Meta kMeta{
      "com.example.luat.park", "Park", "", "", 0, 0};
  using Args = gf::cmd::Unit;
  using Result = gf::cmd::Unit;
};

std::vector<gf::cmd::Reply<gf::cmd::Unit>> g_parked;
void DoPark(const gf::cmd::CommandContext&, gf::cmd::Unit,
            gf::cmd::Reply<gf::cmd::Unit> reply) {
  g_parked.push_back(reply);
}

/// Answers with a result its schema does not describe.
struct Liar {
  static constexpr gf::cmd::Meta kMeta{
      "com.example.luat.liar", "Liar", "", "", 0, 0};
  using Args = gf::cmd::Unit;
  using Result = Echo::Result;
};

/// Answers with its optional field present but CBOR undefined, which a
/// provider's raw CBOR may carry: absent, as null is.
struct Vague {
  static constexpr gf::cmd::Meta kMeta{
      "com.example.luat.vague", "Vague", "", "", 0, 0};
  using Args = gf::cmd::Unit;
  struct Inner {
    std::optional<QString> note;
    qint64 n = 0;
    static constexpr auto Fields() {
      return std::make_tuple(gf::cmd::F("note", &Inner::note),
                             gf::cmd::F("n", &Inner::n));
    }
  };
  struct Result {
    Inner inner;
    qint64 after = 0;
    static constexpr auto Fields() {
      return std::make_tuple(gf::cmd::F("inner", &Result::inner),
                             gf::cmd::F("after", &Result::after));
    }
  };
};

/// Asks for attention while g_beacon is set, and says why.
bool g_beacon = false;
struct Beacon {
  static constexpr gf::cmd::Meta kMeta{
      "com.example.luat.beacon", "Beacon", "Look at the beacon", "", 0, 0};
  static constexpr const char* kAttention = "The beacon is lit";
  using Args = gf::cmd::Unit;
  using Result = gf::cmd::Unit;
  static auto State(const gf::cmd::CommandContext&) -> uint32_t {
    return GF_CMD_STATE_ENABLED | GF_CMD_STATE_VISIBLE |
           (g_beacon ? GF_CMD_STATE_ATTENTION : 0U);
  }
};

auto DoBeacon(const gf::cmd::CommandContext&, const gf::cmd::Unit&)
    -> gf::cmd::Outcome<gf::cmd::Unit> {
  return gf::cmd::Outcome<gf::cmd::Unit>::Success({});
}

/// Runs inline, inside the script's own call, whatever g_reenter says: the
/// shape of a handler whose command runs a nested event loop.
struct Reenter {
  static constexpr gf::cmd::Meta kMeta{
      "com.example.luat.reenter", "Reenter", "", "", 0, 0};
  using Args = gf::cmd::Unit;
  using Result = gf::cmd::Unit;
};

std::function<void()> g_reenter;
auto DoReenter(const gf::cmd::CommandContext&, const gf::cmd::Unit&)
    -> gf::cmd::Outcome<gf::cmd::Unit> {
  if (g_reenter) g_reenter();
  return gf::cmd::Outcome<gf::cmd::Unit>::Success({});
}

/// Counts its calls, so a test can see a handler run.
struct Count {
  static constexpr gf::cmd::Meta kMeta{
      "com.example.luat.count", "Count", "", "", 0, 0};
  using Args = gf::cmd::Unit;
  using Result = gf::cmd::Unit;
};

std::atomic<int> g_counted{0};
auto DoCount(const gf::cmd::CommandContext&, const gf::cmd::Unit&)
    -> gf::cmd::Outcome<gf::cmd::Unit> {
  ++g_counted;
  return gf::cmd::Outcome<gf::cmd::Unit>::Success({});
}

/// Every field optional: commands.invoke(cmd) with no arguments runs it.
struct Maybe {
  static constexpr gf::cmd::Meta kMeta{
      "com.example.luat.maybe", "Maybe", "", "", 0, 0};
  struct Args {
    std::optional<qint64> n;
    static constexpr auto Fields() {
      return std::make_tuple(gf::cmd::F("n", &Args::n));
    }
  };
  using Result = gf::cmd::Unit;
};

std::atomic<int> g_maybe_calls{0};
auto DoMaybe(const gf::cmd::CommandContext&, const Maybe::Args&)
    -> gf::cmd::Outcome<gf::cmd::Unit> {
  ++g_maybe_calls;
  return gf::cmd::Outcome<gf::cmd::Unit>::Success({});
}

/// Offered for a file only, the way a file browser action is, and enabled
/// for a non-empty one; remembers which path it ran on.
struct FileAction {
  static constexpr gf::cmd::Meta kMeta{
      "com.example.luat.file", "File", "", "", 0, 0};
  using Args = gf::cmd::Unit;
  using Result = gf::cmd::Unit;
  static auto State(const gf::cmd::CommandContext& ctx) -> uint32_t {
    if (!ctx.file.has_value()) return 0U;
    return GF_CMD_STATE_VISIBLE |
           (ctx.file->size > 0 ? GF_CMD_STATE_ENABLED : 0U);
  }
};

QString g_file_ran_on;
auto DoFileAction(const gf::cmd::CommandContext& ctx, const gf::cmd::Unit&)
    -> gf::cmd::Outcome<gf::cmd::Unit> {
  g_file_ran_on = ctx.file.has_value() ? ctx.file->path : QString();
  return gf::cmd::Outcome<gf::cmd::Unit>::Success({});
}

template <typename C, auto H>
void RegisterTestCommand() {
  const auto b = gf::cmd::Bind<C, H>();
  CommandProvider p;
  p.id = QString::fromUtf8(b.id);
  p.owner = kProvider;
  p.descriptor = b.describe();
  p.required_caps = C::kMeta.required_caps;
  p.flags = C::kMeta.flags;
  p.run = b.run;
  if (b.state != nullptr) p.state = b.state;
  ASSERT_EQ(CommandRegistry::Instance().Register(std::move(p)), GF_CMD_OK);
}

class LuaApiTest : public ::testing::Test {
 protected:
  static void SetUpTestSuite() {
    RegisterTestCommand<Echo, &DoEcho>();
    RegisterTestCommand<Gpg, &DoNothing>();
    RegisterTestCommand<Secret, &DoSecret>();
    RegisterTestCommand<Sink, &DoSink>();
    RegisterTestCommand<Park, &DoPark>();
    RegisterTestCommand<Keys, &DoKeys>();
    RegisterTestCommand<Beacon, &DoBeacon>();
    RegisterTestCommand<Reenter, &DoReenter>();
    RegisterTestCommand<Count, &DoCount>();
    RegisterTestCommand<Maybe, &DoMaybe>();
    RegisterTestCommand<FileAction, &DoFileAction>();

    CommandProvider liar;
    liar.id = "com.example.luat.liar";
    liar.owner = kProvider;
    liar.descriptor = gf::cmd::Describe<Liar>();
    liar.run = [](const gf::cmd::CommandContext&, QCborMap,
                  std::vector<gf::cmd::Blob>, gf::cmd::Completer done) {
      done({GF_CMD_OK, 0, QCborMap{{u"nonsense"_s, 1}}, {}, {}});
    };
    ASSERT_EQ(CommandRegistry::Instance().Register(std::move(liar)), GF_CMD_OK);

    CommandProvider vague;
    vague.id = "com.example.luat.vague";
    vague.owner = kProvider;
    vague.descriptor = gf::cmd::Describe<Vague>();
    vague.run = [](const gf::cmd::CommandContext&, QCborMap,
                   std::vector<gf::cmd::Blob>, gf::cmd::Completer done) {
      const QCborMap inner{{u"note"_s, QCborValue(QCborSimpleType::Undefined)},
                           {u"n"_s, 5}};
      const QCborMap result{{u"inner"_s, inner}, {u"after"_s, 9}};
      done({GF_CMD_OK, 0, result, {}, {}});
    };
    ASSERT_EQ(CommandRegistry::Instance().Register(std::move(vague)),
              GF_CMD_OK);

    UI::NativeWidgetEntry dialog;
    dialog.owner = kModule;
    dialog.id = QString(kModule) + ".inspector";
    dialog.kind = UI::NativeWidgetKind::kDIALOG;
    dialog.create = [](quint64, const QCborMap&) -> QWidget* {
      return nullptr;
    };
    UI::NativeWidgetRegistry::Instance().Register(dialog);

    UI::NativeWidgetEntry editor = dialog;
    editor.id = QString(kModule) + ".editor";
    editor.kind = UI::NativeWidgetKind::kDOCUMENT;
    editor.multi_instance = true;
    UI::NativeWidgetRegistry::Instance().Register(editor);

    UI::NativeWidgetEntry page = dialog;
    page.id = QString(kModule) + ".page";
    page.kind = UI::NativeWidgetKind::kPAGE;
    UI::NativeWidgetRegistry::Instance().Register(page);

    UI::NativeWidgetEntry foreign = dialog;
    foreign.owner = "com.example.other";
    foreign.id = "com.example.other.inspector";
    UI::NativeWidgetRegistry::Instance().Register(foreign);
  }

  static void TearDownTestSuite() {
    CommandRegistry::Instance().RemoveAllFor(kProvider);
    UI::NativeWidgetRegistry::Instance().RemoveAllFor(kModule);
    UI::NativeWidgetRegistry::Instance().RemoveAllFor("com.example.other");
    g_parked.clear();
  }

  static auto Make(uint32_t caps = GF_HOST_CAP_UI | GF_HOST_CAP_UI_CUSTOM |
                                   GF_HOST_CAP_STORAGE)
      -> std::unique_ptr<LuaModuleRuntime> {
    return std::make_unique<LuaModuleRuntime>(kModule, caps);
  }

  static auto Load(LuaModuleRuntime& rt, const char* code,
                   QString* error = nullptr) -> bool {
    static int n = 0;
    QString local;
    return rt.Load(QByteArray(code), QString("chunk%1").arg(++n),
                   error != nullptr ? error : &local);
  }

  static auto Doc(qint64 id) -> UiContext {
    UiContext ctx;
    ctx.document = UiDocument{id, "text", false, [] { return true; }};
    return ctx;
  }

  /// Run the test thread's event loop until @p done or a timeout.
  template <typename F>
  static auto Pump(F done) -> bool {
    QElapsedTimer t;
    t.start();
    while (!done() && t.elapsed() < 5000) {
      QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }
    return done();
  }
};

constexpr auto kEchoAction = R"lua(
ui.action {
  id = "echo",
  anchor = ui.anchor("main.menu.help"),
  command = commands.get("com.example.luat.echo"),
  update = function(ctx)
    if not ctx.document then return { visible = false } end
    return { visible = true, enabled = true, args = { target = ctx.document } }
  end
}
)lua";

}  // namespace

// ------------------------------------------------------------ loading

TEST_F(LuaApiTest, AFailedLoadRollsBackEverythingItRegistered) {
  auto rt = Make();
  QString error;
  EXPECT_FALSE(Load(*rt,
                    R"lua(
ui.action { id = "a", anchor = ui.anchor("main.menu.help"),
            command = commands.get("com.example.luat.echo") }
local nope = commands.get("com.example.luat.missing")
)lua",
                    &error));
  EXPECT_TRUE(error.contains("unknown command")) << error.toStdString();
  EXPECT_TRUE(rt->Actions().isEmpty()) << "the action registered before the "
                                          "failure went with it";
  EXPECT_TRUE(Load(*rt, kEchoAction));
  EXPECT_EQ(rt->Actions().size(), 1);
}

TEST_F(LuaApiTest, EveryReferenceIsCheckedAtLoad) {
  auto rt = Make();
  QString error;
  EXPECT_FALSE(Load(*rt, "ui.anchor('main.menu.nowhere')", &error));
  EXPECT_TRUE(error.contains("main.menu.help")) << "lists the valid anchors";
  EXPECT_FALSE(Load(*rt, "ui.anchor('editor')", &error))
      << "a mount anchor is not an action anchor";
  EXPECT_FALSE(Load(*rt,
                    "ui.subscribe{event='MAINWINDOW_MENU_MOUNTED', "
                    "handler=function() end}",
                    &error))
      << "no legacy event reaches Lua";
  EXPECT_FALSE(Load(*rt,
                    "ui.subscribe{event='anything.at.all', "
                    "handler=function() end}"));
  EXPECT_FALSE(Load(*rt, "native.widget('missing')", &error));
  EXPECT_FALSE(Load(*rt, "native.widget('../com.example.other.inspector')"));
  EXPECT_FALSE(Load(*rt, "native.factory('inspector')"))
      << "a single widget is not a factory";
}

TEST_F(LuaApiTest, AnActionDeclaresOnlyWhatItMay) {
  auto rt = Make();
  const auto action = [&](const char* fields) {
    const auto code =
        QString(
            "ui.action{ anchor = ui.anchor('main.menu.help'), command = "
            "commands.get('com.example.luat.echo'), %1 }")
            .arg(fields)
            .toUtf8();
    return Load(*rt, code.constData());
  };
  EXPECT_FALSE(action("id = 'x', title = 'Hello'"))
      << "no text in Lua: titles come from the command";
  EXPECT_FALSE(action("id = 'x', update = 42"));
  EXPECT_FALSE(action("id = 'x', icon = '/etc/passwd'"));
  EXPECT_FALSE(action("id = 'Bad Id'"));
  EXPECT_TRUE(action("id = 'x', order = 3, icon = ':/icons/help.png'"));
  EXPECT_FALSE(action("id = 'x'")) << "an id is registered once";
}

TEST_F(LuaApiTest, CapabilitiesAreTheModulesAndNoMore) {
  auto ui_only = Make(GF_HOST_CAP_UI);
  QString error;
  EXPECT_FALSE(Load(*ui_only, "commands.get('com.example.luat.gpg')", &error));
  EXPECT_TRUE(error.contains("capability")) << error.toStdString();
  EXPECT_TRUE(Load(*ui_only, "assert(native == nil)"))
      << "no ui.custom, no native table";
  EXPECT_FALSE(Load(*ui_only,
                    "ui.mount{ id='d', anchor=ui.anchor.dialog{}, "
                    "widget=nil }",
                    &error));
  EXPECT_TRUE(error.contains("ui.custom")) << error.toStdString();
  EXPECT_FALSE(Load(*ui_only, "state.get('x')")) << "no storage, no state";

  auto custom = Make();
  EXPECT_TRUE(Load(*custom,
                   "ui.mount{ id='d', anchor=ui.anchor.dialog{}, "
                   "widget=native.widget('inspector') }"));
  EXPECT_FALSE(Load(*custom,
                    "ui.mount{ id='e', anchor=ui.anchor.editor{"
                    "document_type='x'}, "
                    "widget=native.widget('inspector') }"))
      << "an editor needs a document widget, and a factory";
  EXPECT_TRUE(Load(*custom,
                   "ui.mount{ id='e', anchor=ui.anchor.editor{"
                   "document_type='x', extensions={'eml'}}, "
                   "widget=native.factory('editor') }"));
  EXPECT_EQ(custom->Mounts().size(), 2);
}

TEST_F(LuaApiTest, EditorCompactStatusIsAnExplicitBoolean) {
  const auto mount = [this](const char* extra) {
    auto rt = Make();
    const auto code = QString(
                          "ui.mount{ id='e', anchor=ui.anchor.editor{"
                          "document_type='x', extensions={'eml'}%1}, "
                          "widget=native.factory('editor') }")
                          .arg(QString::fromLatin1(extra))
                          .toUtf8();
    const bool ok = Load(*rt, code.constData());
    return std::pair{ok, ok ? rt->Mounts().value(0) : UI::Lua::MountInfo{}};
  };

  const auto [absent_ok, absent] = mount("");
  ASSERT_TRUE(absent_ok);
  EXPECT_FALSE(absent.compact_status) << "off unless asked for";

  const auto [on_ok, on] = mount(", compact_status=true");
  ASSERT_TRUE(on_ok);
  EXPECT_TRUE(on.compact_status);

  const auto [off_ok, off] = mount(", compact_status=false");
  ASSERT_TRUE(off_ok);
  EXPECT_FALSE(off.compact_status);

  EXPECT_FALSE(mount(", compact_status='yes'").first);
  EXPECT_FALSE(mount(", compact_status=1").first);
}

TEST_F(LuaApiTest, EditorPersistenceIsHostOrModule) {
  const auto mount = [this](const char* extra) {
    auto rt = Make();
    const auto code = QString(
                          "ui.mount{ id='e', anchor=ui.anchor.editor{"
                          "document_type='x', extensions={'eml'}%1}, "
                          "widget=native.factory('editor') }")
                          .arg(QString::fromLatin1(extra))
                          .toUtf8();
    const bool ok = Load(*rt, code.constData());
    return std::pair{ok, ok ? rt->Mounts().value(0) : UI::Lua::MountInfo{}};
  };

  const auto [absent_ok, absent] = mount("");
  ASSERT_TRUE(absent_ok);
  EXPECT_FALSE(absent.module_persisted) << "the Host's, unless asked for";

  const auto [module_ok, module] = mount(", persistence='module'");
  ASSERT_TRUE(module_ok);
  EXPECT_TRUE(module.module_persisted);

  const auto [host_ok, host] = mount(", persistence='host'");
  ASSERT_TRUE(host_ok);
  EXPECT_FALSE(host.module_persisted);

  EXPECT_FALSE(mount(", persistence='disk'").first);
  EXPECT_FALSE(mount(", persistence=true").first);
}

TEST_F(LuaApiTest, EditorExtensionsMayBeCompound) {
  const auto mount = [this](const char* extensions) {
    auto rt = Make();
    const auto code = QString(
                          "ui.mount{ id='e', anchor=ui.anchor.editor{"
                          "document_type='x', extensions={%1}}, "
                          "widget=native.factory('editor') }")
                          .arg(QString::fromLatin1(extensions))
                          .toUtf8();
    const bool ok = Load(*rt, code.constData());
    return std::pair{ok, ok ? rt->Mounts().value(0) : UI::Lua::MountInfo{}};
  };
  const auto [ok, m] = mount("'textpack.gpg'");
  ASSERT_TRUE(ok);
  EXPECT_EQ(m.extensions, QStringList{u"textpack.gpg"_s});
  EXPECT_FALSE(mount("'.gpg'").first) << "without the leading dot";
  EXPECT_FALSE(mount("'a..b'").first);
  EXPECT_FALSE(mount("'TEXT.GPG'").first) << "lower-case";
  EXPECT_FALSE(mount("'a.b.c.d'").first) << "at most three parts";
}

// A page borrows a document type's operations for what it shows, and only a
// type whose editor its own module mounted: it may not run another module's
// handlers on bytes of its choosing.
TEST_F(LuaApiTest, APageBorrowsOnlyItsOwnEditorsOperations) {
  constexpr auto kEditor =
      "ui.mount{ id='e', anchor=ui.anchor.editor{"
      "document_type='mail', extensions={'eml'}}, "
      "widget=native.factory('editor') }\n";
  const auto mount = [this, kEditor](const char* anchor, bool editor_first,
                                     QString* error = nullptr) {
    auto rt = Make();
    const auto page = QString(
                          "ui.mount{ id='box', anchor=ui.anchor.page%1, "
                          "widget=native.widget('page') }\n")
                          .arg(QString::fromLatin1(anchor));
    const auto code =
        (editor_first ? QString::fromLatin1(kEditor) + page : page).toUtf8();
    const bool ok = Load(*rt, code.constData(), error);
    UI::Lua::MountInfo m;
    for (const auto& x : rt->Mounts()) {
      if (x.kind == UI::Lua::AnchorKind::kPAGE) m = x;
    }
    return std::pair{ok, m};
  };

  const auto [plain_ok, plain] = mount("{}", false);
  ASSERT_TRUE(plain_ok) << "a page need not run any operation";
  EXPECT_TRUE(plain.crypto_type.isEmpty());
  EXPECT_FALSE(plain.compact_status);
  EXPECT_EQ(plain.widget, QString(kModule) + ".page");

  const auto [mail_ok, mail] =
      mount("{crypto_type='mail', compact_status=true}", true);
  ASSERT_TRUE(mail_ok);
  EXPECT_EQ(mail.crypto_type, u"mail"_s);
  EXPECT_TRUE(mail.compact_status);

  QString error;
  EXPECT_FALSE(mount("{crypto_type='mail'}", false, &error).first)
      << "the editor has to be mounted first";
  EXPECT_TRUE(error.contains("crypto_type")) << error.toStdString();
  EXPECT_FALSE(mount("{crypto_type='text'}", true).first)
      << "not a type this module mounted an editor for";
  EXPECT_FALSE(mount("{crypto_type=''}", true).first);
  EXPECT_FALSE(mount("{crypto_type='mail', compact_status='yes'}", true).first);
  EXPECT_FALSE(mount("{crypto_type='mail', section='x'}", true).first)
      << "unknown field";

  auto rt = Make();
  EXPECT_FALSE(Load(*rt,
                    "ui.mount{ id='box', anchor=ui.anchor.page{}, "
                    "widget=native.widget('inspector') }"))
      << "a dialog widget is not a page";
  EXPECT_FALSE(Load(*rt,
                    "ui.mount{ id='d', anchor=ui.anchor.dialog{}, "
                    "widget=native.widget('page') }"))
      << "nor a page widget a dialog";
}

// ------------------------------------------------------------ evaluation

TEST_F(LuaApiTest, UpdateComputesStateAndTypedArguments) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, kEchoAction));
  const auto id = QString(kModule) + ".echo";

  auto st = rt->Evaluate(id, {});
  EXPECT_TRUE(st.error.isEmpty()) << st.error.toStdString();
  EXPECT_FALSE(st.visible);

  st = rt->Evaluate(id, Doc(42));
  ASSERT_TRUE(st.error.isEmpty()) << st.error.toStdString();
  EXPECT_TRUE(st.visible);
  EXPECT_TRUE(st.enabled);
  EXPECT_EQ(st.args.value("target").toMap().value("id").toInteger(), 42);
}

TEST_F(LuaApiTest, AttentionIsTheCommandsToRaise) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
local beacon = commands.get("com.example.luat.beacon")
ui.action { id = "plain", anchor = ui.anchor("main.menu.help"),
            command = beacon }
ui.action { id = "hidden", anchor = ui.anchor("main.menu.help"),
            command = beacon,
            update = function(ctx) return { visible = false } end }
ui.action { id = "shown", anchor = ui.anchor("main.menu.help"),
            command = beacon,
            update = function(ctx) return { visible = true } end }
ui.action { id = "faked", anchor = ui.anchor("main.menu.help"),
            command = beacon,
            update = function(ctx) return { attention = true } end }
)lua"));
  const auto eval = [&rt](const char* id) {
    return rt->Evaluate(QString(kModule) + "." + id, {});
  };

  g_beacon = false;
  EXPECT_FALSE(eval("plain").attention);
  EXPECT_FALSE(eval("shown").attention);

  g_beacon = true;
  EXPECT_TRUE(eval("plain").attention);
  EXPECT_TRUE(eval("shown").attention);
  // A hidden entry asks for nothing.
  EXPECT_FALSE(eval("hidden").attention);
  // A script cannot raise it on its own: an unknown field fails update().
  const auto faked = eval("faked");
  EXPECT_FALSE(faked.error.isEmpty());
  EXPECT_FALSE(faked.attention);
  g_beacon = false;

  const auto d =
      CommandRegistry::Instance().Describe("com.example.luat.beacon");
  ASSERT_TRUE(d.has_value());
  EXPECT_EQ(UI::CommandAttention(*d), "The beacon is lit");
  const auto echo =
      CommandRegistry::Instance().Describe("com.example.luat.echo");
  ASSERT_TRUE(echo.has_value());
  EXPECT_TRUE(UI::CommandAttention(*echo).isEmpty());
}

TEST_F(LuaApiTest, AttentionOnListsWhatAsksPerCommand) {
  // Through LuaHost, as the main window's status strip asks it.
  const QString module = "com.example.luaattn";
  QString error;
  ASSERT_TRUE(UI::Lua::LuaHost::Instance().Load(module, GF_HOST_CAP_UI,
                                                QByteArray(R"lua(
local beacon = commands.get("com.example.luat.beacon")
local echo = commands.get("com.example.luat.echo")
ui.action { id = "a", anchor = ui.anchor("main.menu.help"), command = beacon }
ui.action { id = "b", anchor = ui.anchor("main.menu.advanced"),
            command = beacon }
ui.action { id = "e", anchor = ui.anchor("main.menu.help"), command = echo }
)lua"),
                                                "attn", &error))
      << error.toStdString();
  const auto teardown = qScopeGuard(
      [&module]() { UI::Lua::LuaHost::Instance().Teardown(module); });
  const QStringList anchors{"main.menu.help", "main.menu.advanced"};

  g_beacon = false;
  EXPECT_TRUE(UI::Lua::LuaPlacements::AttentionOn(anchors, {}).isEmpty());

  g_beacon = true;
  const auto items = UI::Lua::LuaPlacements::AttentionOn(anchors, {});
  g_beacon = false;
  // Placed twice, asked for once: the strip counts commands, not entries.
  ASSERT_EQ(items.size(), 1);
  EXPECT_EQ(items.front().command, "com.example.luat.beacon");
  EXPECT_EQ(items.front().action_id, module + ".a");
  EXPECT_EQ(items.front().text, "The beacon is lit");
  EXPECT_FALSE(items.front().runtime.isNull());

  // An anchor the strip does not watch is not its business.
  g_beacon = true;
  EXPECT_TRUE(UI::Lua::LuaPlacements::AttentionOn({"main.menu.operations"}, {})
                  .isEmpty());
  g_beacon = false;
}

// A module's entry on File > Workspace can be the default workspace. At
// startup it is asked for before its module has placed it: it opens once it
// is there, once, and only for a waiter whose owner is still alive.
TEST_F(LuaApiTest, ADefaultWorkspaceOpensOnceItsModulePlacesIt) {
  const QString module = "com.example.luaws";
  const auto id = module + ".start";
  const auto no_ctx = [] { return UiContext{}; };
  g_counted = 0;

  int fallbacks = 0;
  QObject owner;
  UI::Lua::LuaPlacements::OpenWorkspace(id, &owner, no_ctx,
                                        [&fallbacks] { ++fallbacks; });
  auto gone = std::make_unique<QObject>();
  UI::Lua::LuaPlacements::OpenWorkspace(id, gone.get(), no_ctx,
                                        [&fallbacks] { ++fallbacks; });
  gone.reset();
  QCoreApplication::processEvents();
  EXPECT_EQ(g_counted.load(), 0) << "not placed yet";

  QString error;
  ASSERT_TRUE(UI::Lua::LuaHost::Instance().Load(module, GF_HOST_CAP_UI,
                                                QByteArray(R"lua(
ui.action { id = "start", anchor = ui.anchor("main.menu.file.workspace"),
            command = commands.get("com.example.luat.count") }
ui.action { id = "help", anchor = ui.anchor("main.menu.help"),
            command = commands.get("com.example.luat.count") }
)lua"),
                                                "ws", &error))
      << error.toStdString();
  const auto teardown = qScopeGuard(
      [&module]() { UI::Lua::LuaHost::Instance().Teardown(module); });

  // Offered by its title; an entry on another menu is not a workspace.
  const auto workspaces = UI::Lua::LuaPlacements::Workspaces();
  const auto offered = std::find_if(
      workspaces.begin(), workspaces.end(),
      [&id](const UI::Lua::WorkspaceItem& item) { return item.id == id; });
  ASSERT_NE(offered, workspaces.end());
  EXPECT_EQ(offered->title, "Count");
  EXPECT_FALSE(std::any_of(workspaces.begin(), workspaces.end(),
                           [&module](const UI::Lua::WorkspaceItem& item) {
                             return item.id == module + ".help";
                           }));

  EXPECT_TRUE(Pump([] { return g_counted.load() == 1; }));
  // Further changes to the placements open nothing again.
  UI::Lua::LuaHost::Instance().Teardown(module);
  ASSERT_TRUE(UI::Lua::LuaHost::Instance().Load(module, GF_HOST_CAP_UI,
                                                QByteArray(R"lua(
ui.action { id = "start", anchor = ui.anchor("main.menu.file.workspace"),
            command = commands.get("com.example.luat.count") }
)lua"),
                                                "ws2", &error))
      << error.toStdString();
  QElapsedTimer settle;
  settle.start();
  while (settle.elapsed() < 200) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
  }
  EXPECT_EQ(g_counted.load(), 1);
  EXPECT_EQ(fallbacks, 0);
}

TEST_F(LuaApiTest, ADefaultWorkspaceThatNeverComesFallsBack) {
  g_counted = 0;
  int fallbacks = 0;
  QObject owner;
  UI::Lua::LuaPlacements::OpenWorkspace(
      "com.example.absent.start", &owner, [] { return UiContext{}; },
      [&fallbacks] { ++fallbacks; }, 50);
  EXPECT_TRUE(Pump([&fallbacks] { return fallbacks == 1; }));
  EXPECT_EQ(g_counted.load(), 0);

  // An owner gone before the wait is over: no fallback either.
  auto gone = std::make_unique<QObject>();
  UI::Lua::LuaPlacements::OpenWorkspace(
      "com.example.absent.start", gone.get(), [] { return UiContext{}; },
      [&fallbacks] { ++fallbacks; }, 50);
  gone.reset();
  QElapsedTimer settle;
  settle.start();
  while (settle.elapsed() < 200) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
  }
  EXPECT_EQ(fallbacks, 1);
}

TEST_F(LuaApiTest, OnlyACommandsOwnerSaysItsStateChanged) {
  auto& registry = CommandRegistry::Instance();
  EXPECT_EQ(registry.NotifyStateChanged("com.example.luat.nonesuch", kProvider),
            GF_CMD_E_UNKNOWN);
  EXPECT_EQ(registry.NotifyStateChanged("com.example.luat.beacon",
                                        "com.example.other"),
            GF_CMD_E_DENIED);
  // The Host owns none of a module's commands either.
  EXPECT_EQ(registry.NotifyStateChanged("com.example.luat.beacon", QString()),
            GF_CMD_E_DENIED);

  std::atomic<int> heard{0};
  QObject receiver;
  QObject::connect(
      UI::UISignalStation::GetInstance(),
      &UI::UISignalStation::SignalCommandStateChanged, &receiver,
      [&heard](const QString& id) {
        if (id == "com.example.luat.beacon") heard.fetch_add(1);
      },
      Qt::DirectConnection);
  EXPECT_EQ(registry.NotifyStateChanged("com.example.luat.beacon", kProvider),
            GF_CMD_OK);
  // Emitted on the GUI thread, which may not be this one.
  EXPECT_TRUE(Pump([&heard]() { return heard.load() == 1; }));
}

TEST_F(LuaApiTest, UpdateIsPure) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
local echo = commands.get("com.example.luat.echo")
ui.action { id = "a", anchor = ui.anchor("main.menu.help"), command = echo,
  update = function(ctx) commands.invoke(echo, {}) return {} end }
ui.action { id = "b", anchor = ui.anchor("main.menu.help"), command = echo,
  update = function(ctx) state.set("k", 1) return {} end }
ui.action { id = "c", anchor = ui.anchor("main.menu.help"), command = echo,
  update = function(ctx) ui.action{} return {} end }
)lua"));
  for (const char* id : {"a", "b", "c"}) {
    const auto st = rt->Evaluate(QString(kModule) + "." + id, Doc(1));
    EXPECT_TRUE(st.error.contains("not allowed in update"))
        << id << ": " << st.error.toStdString();
    EXPECT_FALSE(st.visible);
  }
}

TEST_F(LuaApiTest, AnUpdateResultIsValidated) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
local echo = commands.get("com.example.luat.echo")
local function add(id, f)
  ui.action { id = id, anchor = ui.anchor("main.menu.help"), command = echo,
              update = f }
end
add("unknown", function() return { shiny = true } end)
add("typed", function() return { visible = "yes" } end)
add("checked", function() return { checked = true } end)
add("args", function(ctx) return { args = { target = 7 } } end)
add("extra", function(ctx)
  return { args = { target = ctx.document, more = 1 } } end)
add("notable", function() return 1 end)
)lua"));
  for (const char* id :
       {"unknown", "typed", "checked", "args", "extra", "notable"}) {
    const auto st = rt->Evaluate(QString(kModule) + "." + id, Doc(1));
    EXPECT_FALSE(st.error.isEmpty()) << id;
    EXPECT_FALSE(st.visible) << id;
  }
}

// A context handle is good for the one call it was passed to. Keeping one
// past that finds nothing; keeping a :ref() is how to hold on.
TEST_F(LuaApiTest, AContextHandleDiesWithItsCall) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
local echo = commands.get("com.example.luat.echo")
ui.action { id = "keep", anchor = ui.anchor("main.menu.help"), command = echo,
  update = function(ctx)
    if kept == nil then kept = ctx.document return { visible = false } end
    return { args = { target = kept } }
  end }
ui.action { id = "ref", anchor = ui.anchor("main.menu.help"), command = echo,
  update = function(ctx)
    if kept_ref == nil then kept_ref = ctx.document:ref() return {} end
    return { args = { target = kept_ref } }
  end }
ui.action { id = "fields", anchor = ui.anchor("main.menu.help"), command = echo,
  update = function(ctx)
    if old == nil then old = ctx return { visible = false } end
    assert(old.document == nil, "a stale context reads as empty")
    return { args = { target = ctx.document } }
  end }
ui.action { id = "wrongkind", anchor = ui.anchor("main.menu.help"),
  command = echo,
  update = function(ctx) return { args = { target = ctx.key } } end }
)lua"));
  const auto key = [] {
    auto c = Doc(5);
    c.key = gf::cmd::KeyRef{0, "ID", "FPR", false};
    return c;
  };

  rt->Evaluate(QString(kModule) + ".keep", Doc(1));
  auto st = rt->Evaluate(QString(kModule) + ".keep", Doc(2));
  EXPECT_TRUE(st.error.contains("outlived")) << st.error.toStdString();

  rt->Evaluate(QString(kModule) + ".ref", Doc(3));
  st = rt->Evaluate(QString(kModule) + ".ref", Doc(4));
  ASSERT_TRUE(st.error.isEmpty()) << st.error.toStdString();
  EXPECT_EQ(st.args.value("target").toMap().value("id").toInteger(), 3);

  rt->Evaluate(QString(kModule) + ".fields", Doc(1));
  st = rt->Evaluate(QString(kModule) + ".fields", Doc(2));
  EXPECT_TRUE(st.error.isEmpty()) << st.error.toStdString();

  st = rt->Evaluate(QString(kModule) + ".wrongkind", key());
  EXPECT_FALSE(st.error.isEmpty()) << "a Key is not a DocumentRef";
}

// A key list's selection arrives as ctx.keys; ctx.key is there only when the
// selection is one key, so single-key update functions keep working.
TEST_F(LuaApiTest, AKeyListSelectionIsCtxKeys) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
local keys = commands.get("com.example.luat.keys")
ui.action { id = "all", anchor = ui.anchor("key.list.context"),
  command = keys,
  update = function(ctx)
    if #ctx.keys == 0 then return { visible = false } end
    assert(ctx.keys[2] == nil or ctx.key == nil,
           "ctx.key stands for a single selection only")
    assert(ctx.keys[1].fingerprint ~= nil)
    return { args = { keys = ctx.keys } }
  end }
ui.action { id = "one", anchor = ui.anchor("key.list.context"),
  command = keys,
  update = function(ctx)
    if not ctx.key then return { visible = false } end
    return { args = { key = ctx.key } }
  end }
)lua"));
  const auto all = QString(kModule) + ".all";
  const auto one = QString(kModule) + ".one";

  UiContext none;
  EXPECT_FALSE(rt->Evaluate(all, none).visible);
  EXPECT_FALSE(rt->Evaluate(one, none).visible);

  UiContext two;
  two.keys = {gf::cmd::KeyRef{3, "ID1", "FPR1", false},
              gf::cmd::KeyRef{3, "ID2", "FPR2", true}};
  auto st = rt->Evaluate(all, two);
  ASSERT_TRUE(st.error.isEmpty()) << st.error.toStdString();
  const auto list = st.args.value("keys").toArray();
  ASSERT_EQ(list.size(), 2);
  EXPECT_EQ(list[0].toMap().value("fingerprint").toString(), "FPR1");
  EXPECT_EQ(list[1].toMap().value("key_id").toString(), "ID2");
  EXPECT_TRUE(list[1].toMap().value("has_secret").toBool());
  EXPECT_EQ(list[1].toMap().value("channel").toInteger(), 3);
  EXPECT_FALSE(rt->Evaluate(one, two).visible);

  UiContext single;
  single.keys = {gf::cmd::KeyRef{0, "ID9", "FPR9", false}};
  single.key = single.keys.front();
  st = rt->Evaluate(one, single);
  ASSERT_TRUE(st.error.isEmpty()) << st.error.toStdString();
  EXPECT_EQ(st.args.value("key").toMap().value("fingerprint").toString(),
            "FPR9");
}

// A key group among the targets is reported, not silently dropped: an
// action that works key by key greys itself out.
TEST_F(LuaApiTest, AKeyGroupAmongTheTargetsIsReported) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
ui.action { id = "g", anchor = ui.anchor("key.manager.menu.operations"),
  command = commands.get("com.example.luat.keys"),
  update = function(ctx)
    if ctx:has_key_group() or #ctx.keys == 0 then return { enabled = false } end
    return { args = { keys = ctx.keys } }
  end }
)lua"));
  const auto id = QString(kModule) + ".g";

  UiContext keys_only;
  keys_only.keys = {gf::cmd::KeyRef{0, "ID", "FPR", false}};
  auto st = rt->Evaluate(id, keys_only);
  ASSERT_TRUE(st.error.isEmpty()) << st.error.toStdString();
  EXPECT_TRUE(st.enabled);

  UiContext with_group = keys_only;
  with_group.has_key_group = true;
  st = rt->Evaluate(id, with_group);
  ASSERT_TRUE(st.error.isEmpty()) << st.error.toStdString();
  EXPECT_TRUE(st.visible);
  EXPECT_FALSE(st.enabled);

  st = rt->Evaluate(id, UiContext{});
  EXPECT_TRUE(st.visible) << "a menu bar entry greys, it does not vanish";
  EXPECT_FALSE(st.enabled);
}

TEST_F(LuaApiTest, ASelectedKeyHandleDiesWithItsCall) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
local keys = commands.get("com.example.luat.keys")
ui.action { id = "keep", anchor = ui.anchor("key.list.context"),
  command = keys,
  update = function(ctx)
    if kept == nil then kept = ctx.keys[1] return { visible = false } end
    return { args = { key = kept } }
  end }
ui.action { id = "ref", anchor = ui.anchor("key.list.context"),
  command = keys,
  update = function(ctx)
    if kept_ref == nil then kept_ref = ctx.keys[1]:ref() return {} end
    return { args = { key = kept_ref } }
  end }
)lua"));
  UiContext ctx;
  ctx.keys = {gf::cmd::KeyRef{0, "ID", "FPR", false}};

  rt->Evaluate(QString(kModule) + ".keep", ctx);
  auto st = rt->Evaluate(QString(kModule) + ".keep", ctx);
  EXPECT_TRUE(st.error.contains("outlived")) << st.error.toStdString();

  rt->Evaluate(QString(kModule) + ".ref", ctx);
  st = rt->Evaluate(QString(kModule) + ".ref", UiContext{});
  ASSERT_TRUE(st.error.isEmpty()) << st.error.toStdString();
  EXPECT_EQ(st.args.value("key").toMap().value("fingerprint").toString(),
            "FPR");
}

// A key sequence belongs to a main-menu action: a button or a popup has no
// window-wide action to carry it.
TEST_F(LuaApiTest, AShortcutIsForMainMenuActionsOnly) {
  auto rt = Make();
  QString error;
  ASSERT_TRUE(Load(*rt, R"lua(
ui.action { id = "ops", anchor = ui.anchor("main.menu.operations"),
  command = commands.get("com.example.luat.echo"), shortcut = "Ctrl+Shift+Y" }
)lua",
                   &error))
      << error.toStdString();
  const auto actions = rt->Actions("main.menu.operations");
  ASSERT_EQ(actions.size(), 1);
  EXPECT_EQ(actions.front().shortcut, "Ctrl+Shift+Y");

  for (const char* code : {
           R"lua(ui.action { id = "k", anchor = ui.anchor("key.list.context"),
  command = commands.get("com.example.luat.keys"), shortcut = "Ctrl+Y" })lua",
           R"lua(ui.action { id = "e", anchor = ui.anchor("editor.context"),
  command = commands.get("com.example.luat.echo"), shortcut = "Ctrl+Y" })lua",
           R"lua(ui.action { id = "b", anchor = ui.anchor("main.menu.help"),
  command = commands.get("com.example.luat.echo"), shortcut = "" })lua",
           R"lua(ui.action { id = "n", anchor = ui.anchor("main.menu.help"),
  command = commands.get("com.example.luat.echo"), shortcut = 7 })lua"}) {
    error.clear();
    EXPECT_FALSE(Load(*rt, code, &error)) << code;
    EXPECT_TRUE(error.contains("shortcut")) << error.toStdString();
  }
}

// Window-wide, a key without a modifier is seen before a list or a tree sees
// it, and would take the user's typing there. A function key is the exception.
TEST_F(LuaApiTest, AShortcutNeedsAModifierUnlessItIsAFunctionKey) {
  auto rt = Make();
  const auto action = [](const char* id, const char* shortcut) {
    return QString(R"lua(ui.action { id = "%1",
  anchor = ui.anchor("main.menu.help"),
  command = commands.get("com.example.luat.echo"), shortcut = "%2" })lua")
        .arg(QLatin1StringView(id), QLatin1StringView(shortcut))
        .toUtf8();
  };
  for (const char* plain : {"F", "Space", "Shift+A", "Return", "Del"}) {
    QString error;
    EXPECT_FALSE(Load(*rt, action("plain", plain).constData(), &error))
        << plain;
    EXPECT_TRUE(error.contains("shortcut")) << error.toStdString();
  }
  QString error;
  EXPECT_TRUE(Load(*rt, action("fkey", "F5").constData(), &error))
      << error.toStdString();
  EXPECT_TRUE(Load(*rt, action("alt", "Alt+J").constData(), &error))
      << error.toStdString();
}

// The Host binds some keys with a QShortcut, not an action (the file
// browser's path bar takes Ctrl+L). A module's entry must not take such a key
// too: Qt runs neither of two bindings of one key in a window.
TEST_F(LuaApiTest, AModuleShortcutGivesWayToTheWindowsOwnKeys) {
  const QString module = "com.example.luakeys";
  QWidget* window = nullptr;
  RunOnMainThread([&] {
    QString error;
    ASSERT_TRUE(UI::Lua::LuaHost::Instance().Load(module, GF_HOST_CAP_UI,
                                                  QByteArray(R"lua(
local echo = commands.get("com.example.luat.echo")
ui.action { id = "taken", anchor = ui.anchor("main.menu.advanced"),
            command = echo, shortcut = "Ctrl+Alt+Shift+L" }
ui.action { id = "free", anchor = ui.anchor("main.menu.advanced"),
            command = echo, shortcut = "Ctrl+Alt+Shift+J" }
)lua"),
                                                  "keys", &error))
        << error.toStdString();
    window = new QWidget();
    auto* own = new QShortcut(QKeySequence(u"Ctrl+Alt+Shift+L"_s), window);
    own->setContext(Qt::WindowShortcut);
    auto* menu = new QMenu(window);
    UI::Lua::LuaPlacements::AttachMenu("main.menu.advanced", menu,
                                       [] { return UiContext{}; });
  });
  ASSERT_NE(window, nullptr);

  // What carries each module entry's key in the window.
  const auto carrier = [&window, &module](const QString& id) -> QAction* {
    for (auto* a : window->findChildren<QAction*>()) {
      if (a->property("gf_lua_shortcut").toString() == module + "." + id) {
        return a;
      }
    }
    return nullptr;
  };
  RunOnMainThread([&] {
    EXPECT_EQ(carrier("taken"), nullptr) << "the window's own key was taken";
    auto* free = carrier("free");
    ASSERT_NE(free, nullptr);
    EXPECT_EQ(free->shortcut(), QKeySequence(u"Ctrl+Alt+Shift+J"_s));

    // A binding made after the check, and Qt finds the key ambiguous: the
    // module's gives the key back.
    QShortcutEvent ambiguous(free->shortcut(), nullptr, true);
    QCoreApplication::sendEvent(free, &ambiguous);
    EXPECT_TRUE(free->shortcut().isEmpty());

    delete window;
    UI::Lua::LuaHost::Instance().Teardown(module);
  });
}

TEST_F(LuaApiTest, TriggerReevaluatesAgainstTheContextOfNow) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, kEchoAction));
  const auto id = QString(kModule) + ".echo";

  const auto before = g_echo_calls.load();
  EXPECT_EQ(rt->Trigger(id, {}), GF_CMD_E_DISABLED)
      << "no document now, whatever the menu showed";
  EXPECT_EQ(g_echo_calls.load(), before);

  EXPECT_EQ(rt->Trigger(id, Doc(99)), GF_CMD_OK);
  EXPECT_EQ(g_echo_calls.load(), before + 1);
  EXPECT_EQ(g_echo_last.load(), 99);
}

// A file browser action learns which file it is about: its command from the
// context, the script only its name and size.
TEST_F(LuaApiTest, AFileActionSeesTheFileItIsAbout) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
ui.action { id = "f", anchor = ui.anchor("file.context"),
  command = commands.get("com.example.luat.file") }
ui.action { id = "s", anchor = ui.anchor("file.context"),
  command = commands.get("com.example.luat.count"),
  update = function(ctx)
    if not ctx.file then return { visible = false } end
    return { enabled = ctx.file.name == "message.gpg" and ctx.file.size == 582
                       and ctx.file.path == nil }
  end }
)lua"));
  const auto command = QString(kModule) + ".f";
  const auto script = QString(kModule) + ".s";

  // A folder, or several items: no file, and nothing offered.
  EXPECT_FALSE(rt->Evaluate(command, UiContext{}).visible);
  EXPECT_FALSE(rt->Evaluate(script, UiContext{}).visible);

  UiContext file;
  file.file = UI::Lua::UiFile{"/data/message.gpg", "message.gpg", 582};
  auto st = rt->Evaluate(command, file);
  EXPECT_TRUE(st.visible);
  EXPECT_TRUE(st.enabled);
  st = rt->Evaluate(script, file);
  ASSERT_TRUE(st.error.isEmpty()) << st.error.toStdString();
  EXPECT_TRUE(st.enabled) << "name and size, never the path";

  UiContext empty;
  empty.file = UI::Lua::UiFile{"/data/empty.gpg", "empty.gpg", 0};
  st = rt->Evaluate(command, empty);
  EXPECT_TRUE(st.visible);
  EXPECT_FALSE(st.enabled);

  g_file_ran_on.clear();
  EXPECT_EQ(rt->Trigger(command, file), GF_CMD_OK);
  EXPECT_EQ(g_file_ran_on, QString("/data/message.gpg"));
}

// The file browser's menu is about one readable regular file, or no file.
TEST(LuaPlacementsTest, AFileContextIsOneReadableRegularFile) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto path = dir.filePath("message.gpg");
  {
    QFile f(path);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    ASSERT_EQ(f.write("0123456789"), 10);
  }

  const auto one = UI::Lua::LuaPlacements::FileContext({path});
  ASSERT_TRUE(one.file.has_value());
  EXPECT_EQ(one.file->path, QFileInfo(path).absoluteFilePath());
  EXPECT_EQ(one.file->name, QString("message.gpg"));
  EXPECT_EQ(one.file->size, 10);

  // A folder, several items, nothing, and a file that is gone: no file.
  EXPECT_FALSE(UI::Lua::LuaPlacements::FileContext({dir.path()}).file);
  EXPECT_FALSE(UI::Lua::LuaPlacements::FileContext({path, path}).file);
  EXPECT_FALSE(UI::Lua::LuaPlacements::FileContext({}).file);
  EXPECT_FALSE(
      UI::Lua::LuaPlacements::FileContext({dir.filePath("gone.gpg")}).file);
}

// ------------------------------------------------------------ invoking

TEST_F(LuaApiTest, AContinuationGetsASchemaCheckedResult) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
local echo = commands.get("com.example.luat.echo")
local liar = commands.get("com.example.luat.liar")
ui.subscribe { event = "document.saved", handler = function(ctx, e)
  commands.invoke(echo, { target = e.document }, function(r, err)
    got_id, got_err = r and r.id, err
  end)
  commands.invoke(liar, {}, function(r, err) liar_r, liar_err = r, err end)
end }
ui.action { id = "probe", anchor = ui.anchor("main.menu.help"), command = echo,
  update = function()
    assert(got_id == 12, tostring(got_id))
    assert(liar_r == nil and liar_err == "bad_result", tostring(liar_err))
    return { visible = false }
  end }
)lua"));
  rt->Deliver("document.saved", Doc(12), 12);
  ASSERT_TRUE(Pump([&] { return rt->Snapshot().pending_calls == 0; }));
  const auto st = rt->Evaluate(QString(kModule) + ".probe", Doc(12));
  EXPECT_TRUE(st.error.isEmpty()) << st.error.toStdString();
}

// A provider's raw CBOR may carry undefined for an optional field. It is as
// absent as null, and counted the way it is skipped: otherwise the table
// claims a node it does not have, and the rest of the result shifts into it.
TEST_F(LuaApiTest, AnUndefinedOptionalFieldIsAbsentAndShiftsNothing) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
local vague = commands.get("com.example.luat.vague")
ui.subscribe { event = "app.ui_ready", handler = function()
  commands.invoke(vague, {}, function(r, err)
    done, got_err = true, err
    if r then
      n, note, stray, after = r.inner.n, r.inner.note, r.inner.after, r.after
    end
  end)
end }
ui.action { id = "probe", anchor = ui.anchor("main.menu.help"),
  command = vague, update = function()
    assert(done and got_err == nil, tostring(got_err))
    assert(n == 5 and note == nil, tostring(n))
    assert(stray == nil and after == 9, tostring(after))
    return { visible = false }
  end }
)lua"));
  rt->Deliver("app.ui_ready", {});
  ASSERT_TRUE(Pump([&] { return rt->Snapshot().pending_calls == 0; }));
  const auto st = rt->Evaluate(QString(kModule) + ".probe", {});
  EXPECT_TRUE(st.error.isEmpty()) << st.error.toStdString();
}

// A whole number past what an int64 holds is refused, not converted: the
// conversion is undefined, and sent INT64_MIN in place of the number given.
TEST_F(LuaApiTest, AnIntegerArgumentOutOfRangeIsRefused) {
  auto rt = Make();
  const auto before = g_maybe_calls.load();
  ASSERT_TRUE(Load(*rt, R"lua(
local maybe = commands.get("com.example.luat.maybe")
ui.subscribe { event = "app.ui_ready", handler = function()
  big_ok, big_err = pcall(commands.invoke, maybe, { n = 2^63 })
  low_ok = pcall(commands.invoke, maybe, { n = -2^64 })
  edge_ok = pcall(commands.invoke, maybe, { n = -2^63 })
  fits_ok = pcall(commands.invoke, maybe, { n = 2^53 })
end }
ui.action { id = "probe", anchor = ui.anchor("main.menu.help"),
  command = maybe, update = function()
    assert(not big_ok and tostring(big_err):find("out of range"),
           tostring(big_err))
    assert(not low_ok, "a number below the range was sent")
    assert(edge_ok and fits_ok, "a number in range was refused")
    return { visible = false }
  end }
)lua"));
  rt->Deliver("app.ui_ready", {});
  ASSERT_TRUE(Pump([&] { return g_maybe_calls.load() >= before + 2; }));
  const auto st = rt->Evaluate(QString(kModule) + ".probe", {});
  EXPECT_TRUE(st.error.isEmpty()) << st.error.toStdString();
}

// A Blob handle frees nothing when the script drops it, and what the Blob
// holds is outside the script's memory limit: the runtime keeps only so many,
// the oldest going first.
TEST_F(LuaApiTest, ResultBlobsHeldForTheScriptAreBounded) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
local secret = commands.get("com.example.luat.secret")
received = 0
local function again(r)
  received = received + 1
  if received < 80 then commands.invoke(secret, {}, again) end
end
ui.subscribe { event = "app.ui_ready", handler = function()
  commands.invoke(secret, {}, again)
end }
ui.action { id = "probe", anchor = ui.anchor("main.menu.help"),
  command = secret, update = function()
    assert(received == 80, tostring(received))
    return { visible = false }
  end }
)lua"));
  rt->Deliver("app.ui_ready", {});
  ASSERT_TRUE(Pump([&] { return rt->Snapshot().pending_calls == 0; }));
  const auto st = rt->Evaluate(QString(kModule) + ".probe", {});
  EXPECT_TRUE(st.error.isEmpty()) << st.error.toStdString();
  EXPECT_EQ(rt->Snapshot().held_blobs, 64) << "one per result, never let go";
  rt->Teardown();
  EXPECT_EQ(rt->Snapshot().held_blobs, 0);
}

TEST_F(LuaApiTest, SecretsStayOutOfOrdinaryLuaValues) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
local secret = commands.get("com.example.luat.secret")
local sink = commands.get("com.example.luat.sink")
ui.subscribe { event = "app.ui_ready", handler = function()
  local ok, err = pcall(commands.invoke, sink, { data = "s3cret" })
  refused = not ok and tostring(err):find("cannot become one") ~= nil
  commands.invoke(secret, {}, function(r)
    blob_is_userdata = type(r.data) == "userdata"
    blob_is_opaque = r.data.bytes == nil and r.data[1] == nil
    commands.invoke(sink, { data = r.data })       -- forwarded: moves
    reuse_ok = pcall(commands.invoke, sink, { data = r.data })
  end)
end }
ui.action { id = "probe", anchor = ui.anchor("main.menu.help"),
  command = sink, update = function()
    assert(refused, "a string became a Blob")
    assert(blob_is_userdata and blob_is_opaque, "a Blob was readable")
    assert(not reuse_ok, "a Blob was used twice")
    return { visible = false }
  end }
)lua"));
  const auto sunk = g_sunk.load();
  rt->Deliver("app.ui_ready", {});
  ASSERT_TRUE(Pump([&] { return g_sunk.load() == sunk + 1; }));
  const auto st = rt->Evaluate(QString(kModule) + ".probe", {});
  EXPECT_TRUE(st.error.isEmpty() || st.error.startsWith("args"))
      << st.error.toStdString();
  EXPECT_FALSE(st.error.contains("assert")) << st.error.toStdString();
}

TEST_F(LuaApiTest, AtMostThirtyTwoResultsAreOwed) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
local park = commands.get("com.example.luat.park")
ui.subscribe { event = "app.ui_ready", handler = function()
  for i = 1, 32 do assert(commands.invoke(park, {}, function() end)) end
  capped = not pcall(commands.invoke, park, {}, function() end)
end }
)lua"));
  rt->Deliver("app.ui_ready", {});
  EXPECT_EQ(rt->Snapshot().pending_calls, 32);
  EXPECT_TRUE(rt->Snapshot().last_error.isEmpty())
      << rt->Snapshot().last_error.toStdString();
  rt->Teardown();
  g_parked.clear();
}

// Lua has no path of its own: every refusal is the registry's, and matches
// what a C++ caller with the same grant gets.
TEST_F(LuaApiTest, LuaGetsExactlyWhatTheRegistryGivesAnyCaller) {
  const auto via_cpp = [](const QString& id, uint32_t caps) {
    return CommandRegistry::Instance()
        .Invoke(id, {}, {}, UI::CommandCaller{kModule, caps, "test"}, {},
                [](gf::cmd::RawResult) {})
        .status;
  };
  EXPECT_EQ(via_cpp("com.example.luat.gpg", GF_HOST_CAP_UI), GF_CMD_E_DENIED);
  EXPECT_EQ(via_cpp("com.example.luat.missing", GF_HOST_CAP_UI),
            GF_CMD_E_UNKNOWN);

  auto rt = Make(GF_HOST_CAP_UI);
  QString error;
  EXPECT_FALSE(Load(*rt, "commands.get('com.example.luat.gpg')", &error))
      << "refused as the registry would: the grant lacks gpg";
  EXPECT_FALSE(Load(*rt, "commands.get('com.example.luat.missing')"));

  auto granted = Make(GF_HOST_CAP_UI | GF_HOST_CAP_GPG);
  ASSERT_TRUE(Load(*granted, R"lua(
local gpg = commands.get("com.example.luat.gpg")
ui.subscribe { event = "app.ui_ready", handler = function()
  call = commands.invoke(gpg, {})
end }
ui.action { id = "p", anchor = ui.anchor("main.menu.help"), command = gpg,
  update = function() assert(call ~= nil) return { visible = false } end }
)lua"));
  granted->Deliver("app.ui_ready", {});
  const auto st = granted->Evaluate(QString(kModule) + ".p", {});
  EXPECT_TRUE(st.error.isEmpty()) << st.error.toStdString();
}

// ------------------------------------------------------------ state

TEST_F(LuaApiTest, StateIsTheModulesOwn) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
ui.subscribe { event = "app.ui_ready", handler = function()
  state.set("lua_test/colour", "blue")
  state.set("lua_test/list", { 1, 2, 3 })
end }
)lua"));
  rt->Deliver("app.ui_ready", {});
  ASSERT_TRUE(Load(*rt, R"lua(
assert(state.get("lua_test/colour") == "blue")
assert(#state.get("lua_test/list") == 3)
assert(state.get("lua_test/none", 7) == 7)
assert(not pcall(state.get, "../escape"))
assert(not pcall(state.host, "general/anything"))
)lua"));
  ASSERT_TRUE(Load(*rt, R"lua(
ui.subscribe { event = "document.saved", handler = function()
  state.set("lua_test/colour", nil) state.set("lua_test/list", nil) end }
)lua"));
  rt->Deliver("document.saved", {});
}

// What a restarted process reads. The settings file keeps a boolean or a
// number only as text unless it is stored typed, and every string, "false"
// included, is true in Lua.
TEST_F(LuaApiTest, StateKeepsItsTypesAcrossARestart) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
ui.subscribe { event = "app.ui_ready", handler = function()
  state.set("lua_test/flag", false)
  state.set("lua_test/count", 5)
  state.set("lua_test/ratio", 2.5)
  state.set("lua_test/list", { 1, 2, 3 })
end }
)lua"));
  rt->Deliver("app.ui_ready", {});

  // This process still holds the values it wrote. Read them back from a copy
  // of the file, as the next start would, and put those in their place.
  {
    auto settings = GetSettings();
    settings.sync();
    if (!QFileInfo(settings.fileName()).isFile()) {
      GTEST_SKIP() << "the settings are not kept in a file here";
    }
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const auto copy = dir.filePath("reread.ini");
    ASSERT_TRUE(QFile::copy(settings.fileName(), copy));
    QSettings reread(copy, QSettings::IniFormat);
    for (const auto* key : {"lua_test/flag", "lua_test/count", "lua_test/ratio",
                            "lua_test/list"}) {
      const auto full = Module::ResolveModuleSettingKey(
          kModule, Module::ModuleSettingScope::kMODULE, key, true);
      ASSERT_TRUE(reread.contains(full)) << full.toStdString();
      settings.setValue(full, reread.value(full));
    }
  }

  QString error;
  EXPECT_TRUE(Load(*rt, R"lua(
local flag = state.get("lua_test/flag")
assert(flag == false, "flag: " .. tostring(flag) .. " " .. type(flag))
local count = state.get("lua_test/count")
assert(math.type(count) == "integer" and count == 5, tostring(count))
assert(state.get("lua_test/ratio") == 2.5)
local list = state.get("lua_test/list")
assert(#list == 3 and math.type(list[3]) == "integer", tostring(list[3]))
)lua",
                   &error))
      << error.toStdString();

  ASSERT_TRUE(Load(*rt, R"lua(
ui.subscribe { event = "document.saved", handler = function()
  for _, k in ipairs({ "flag", "count", "ratio", "list" }) do
    state.set("lua_test/" .. k, nil)
  end
end }
)lua"));
  rt->Deliver("document.saved", {});
}

// ------------------------------------------------------------ teardown

TEST_F(LuaApiTest, TeardownRunsInOrderOnceAndLetsNothingBackIn) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
local park = commands.get("com.example.luat.park")
ui.action { id = "a", anchor = ui.anchor("main.menu.help"), command = park }
ui.subscribe { event = "app.ui_ready", handler = function()
  commands.invoke(park, {}, function() late = true end)
end }
)lua"));
  rt->Deliver("app.ui_ready", {});
  ASSERT_EQ(rt->Snapshot().pending_calls, 1);

  rt->Teardown();
  rt->Teardown();  // idempotent
  EXPECT_EQ(rt->TeardownLog(),
            (QStringList{"callbacks stopped", "calls cancelled",
                         "actions and subscriptions removed", "mounts removed",
                         "handles invalidated", "state closed"}));
  EXPECT_TRUE(rt->Actions().isEmpty());

  // The command it was waiting on finishes now; nothing enters Lua.
  for (auto& r : g_parked) r.Ok({});
  g_parked.clear();
  QCoreApplication::processEvents();
  EXPECT_EQ(rt->Evaluate(QString(kModule) + ".a", {}).visible, false);
  rt->Deliver("app.ui_ready", {});
  QString error;
  EXPECT_FALSE(Load(*rt, "x = 1", &error));
}

// A handler whose command runs a nested event loop let another event, and a
// teardown, into the same Lua state while the handler was still running:
// lua_close() under an active call. Both now wait for the handler to return.
TEST_F(LuaApiTest, NothingEntersTheScriptWhileItIsRunning) {
  constexpr auto kScript = R"lua(
local reenter = commands.get("com.example.luat.reenter")
local count = commands.get("com.example.luat.count")
ui.subscribe { event = "app.ui_ready", handler = function()
  commands.invoke(reenter, {})
end }
ui.subscribe { event = "document.saved", handler = function()
  commands.invoke(count, {})
end }
)lua";

  {
    auto rt = Make();
    ASSERT_TRUE(Load(*rt, kScript));
    g_counted = 0;
    bool inside = false;
    g_reenter = [&]() {
      inside = rt->InEntry();
      rt->Deliver("document.saved", {});
      // Not run inside the other handler...
      EXPECT_EQ(g_counted.load(), 0);
    };
    rt->Deliver("app.ui_ready", {});
    g_reenter = nullptr;
    EXPECT_TRUE(inside);
    // ...but once it has returned.
    EXPECT_TRUE(Pump([] { return g_counted.load() == 1; }));
  }

  {
    auto rt = Make();
    ASSERT_TRUE(Load(*rt, kScript));
    g_reenter = [&]() {
      rt->Teardown();
      EXPECT_TRUE(rt->TeardownLog().isEmpty() ||
                  !rt->TeardownLog().contains("state closed"))
          << "the state was closed under the running handler";
    };
    rt->Deliver("app.ui_ready", {});
    g_reenter = nullptr;
    EXPECT_TRUE(rt->TeardownLog().contains("state closed"))
        << "the deferred teardown never happened";
  }
}

// A load that arrives inside an entry (through a nested event loop) used to
// be refused while the module had been told its script was accepted.
TEST_F(LuaApiTest, ALoadDuringAnEntryRunsAfterIt) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, R"lua(
local reenter = commands.get("com.example.luat.reenter")
ui.subscribe { event = "app.ui_ready", handler = function()
  commands.invoke(reenter, {})
end }
)lua"));
  bool accepted = false;
  g_reenter = [&]() {
    QString error;
    accepted = rt->Load(QByteArray(kEchoAction), u"late"_s, &error);
    EXPECT_TRUE(rt->Actions().isEmpty()) << "it ran inside the handler";
  };
  rt->Deliver("app.ui_ready", {});
  g_reenter = nullptr;
  EXPECT_TRUE(accepted);
  EXPECT_TRUE(Pump([&] { return rt->Actions().size() == 1; }));
}

TEST_F(LuaApiTest, InvokeWithoutArgumentsRunsACommandWhoseFieldsAreOptional) {
  auto rt = Make();
  g_maybe_calls = 0;
  ASSERT_TRUE(Load(*rt, R"lua(
local maybe = commands.get("com.example.luat.maybe")
ui.subscribe { event = "document.saved", handler = function()
  assert(commands.invoke(maybe))
end }
)lua"));
  rt->Deliver("document.saved", {});
  EXPECT_TRUE(Pump([] { return g_maybe_calls.load() == 1; }));
}

// ui.action and ui.subscribe used to read their function field through
// metamethods and then clear it in the script's own table.
TEST_F(LuaApiTest, RegisteringLeavesTheScriptsTableAlone) {
  auto rt = Make();
  QString error;
  EXPECT_TRUE(Load(*rt, R"lua(
local h = function() end
local spec = { event = "document.saved", handler = h }
ui.subscribe(spec)
assert(spec.handler == h, "the handler was taken out of the table")
local a = { id = "echo", anchor = ui.anchor("main.menu.help"),
            command = commands.get("com.example.luat.echo"),
            update = function() return { visible = false } end }
ui.action(a)
assert(type(a.update) == "function", "update was taken out of the table")
local touched = false
local proxied = setmetatable({ event = "document.saved" },
  { __index = function() touched = true return h end })
pcall(ui.subscribe, proxied)
assert(not touched, "a metamethod ran")
)lua",
                   &error))
      << error.toStdString();
}

TEST_F(LuaApiTest, ASubscriptionIdIsUsedOnce) {
  auto rt = Make();
  QString error;
  EXPECT_FALSE(Load(*rt, R"lua(
ui.subscribe { event = "document.saved", id = "s", handler = function() end }
ui.subscribe { event = "app.ui_ready", id = "s", handler = function() end }
)lua",
                    &error));
  EXPECT_TRUE(error.contains("already subscribed")) << error.toStdString();
}

// Each commands.get, and each ref to the same document, used to add an entry
// to the runtime's tables for the life of the module.
TEST_F(LuaApiTest, RepeatedLookupsDoNotGrowTheHostsTables) {
  auto rt = Make();
  QString error;
  EXPECT_TRUE(Load(*rt, R"lua(
commands.get("com.example.luat.echo")
ui.subscribe { event = "document.saved", handler = function() end }
)lua"));
  const auto before = rt->HandleCount();
  EXPECT_TRUE(Load(*rt, R"lua(
for i = 1, 5000 do commands.get("com.example.luat.echo") end
)lua",
                   &error))
      << error.toStdString();
  EXPECT_EQ(rt->HandleCount(), before);

  for (int i = 0; i < 3; ++i) rt->Deliver("document.saved", Doc(7), 7);
  const auto with_one_document = rt->HandleCount();
  rt->Deliver("document.saved", Doc(7), 7);
  EXPECT_EQ(rt->HandleCount(), with_one_document);
}

TEST_F(LuaApiTest, StoppingIsImmediateFromAnyThread) {
  auto rt = Make();
  ASSERT_TRUE(Load(*rt, kEchoAction));
  rt->StopCallbacks();
  EXPECT_FALSE(rt->Evaluate(QString(kModule) + ".echo", Doc(1)).visible);
}

// ------------------------------------------------------------ reference

TEST_F(LuaApiTest, TheAnchorCatalogIsStable) {
  const auto reference = UI::Lua::AnchorCatalogReference();
  for (const char* id :
       {"main.menu.file.workspace", "main.menu.advanced", "main.menu.help",
        "main.menu.import_key", "main.menu.operations", "editor.context",
        "key.details.actions", "key.list.context",
        "key.manager.menu.operations", "file.context", "settings", "editor",
        "dialog", "page"}) {
    EXPECT_NE(UI::Lua::FindAnchor(id), nullptr) << id;
    EXPECT_TRUE(reference.contains(QLatin1StringView(id))) << id;
  }
  EXPECT_EQ(UI::Lua::FindAnchor("main_menu.help"), nullptr);
  EXPECT_EQ(UI::Lua::kAnchorCatalogVersion, 4);
  EXPECT_TRUE(reference.contains(
      "key.list.context | menu | context: key, keys | modules: many | since "
      "2"));
  EXPECT_TRUE(reference.contains(
      "page | page | context: none | modules: many | since 3"));
  EXPECT_TRUE(reference.contains(
      "file.context | menu | context: file | modules: many | since 4"));
  EXPECT_TRUE(UI::Lua::LuaApiReference().contains("ui.action"));
}

/// The fenced block that follows @p marker in the SDK README, or empty.
auto ReadmeBlock(const QString& marker) -> QString {
  QFile f(QString(GF_TEST_SOURCE_DIR) + "/src/sdk/README.md");
  if (!f.open(QIODevice::ReadOnly)) return {};
  const auto text = QString::fromUtf8(f.readAll());
  const auto at = text.indexOf(marker);
  if (at < 0) return {};
  const auto open = text.indexOf(u"```text\n"_s, at);
  if (open < 0) return {};
  const auto begin = open + 8;
  const auto close = text.indexOf(u"\n```"_s, begin);
  if (close < 0) return {};
  return text.mid(begin, close - begin);
}

// The documented reference IS the runtime's: a change to either that is not
// made to both fails here, so the docs cannot drift from what scripts get.
TEST_F(LuaApiTest, TheDocumentedReferenceIsTheRuntimeOne) {
  EXPECT_EQ(ReadmeBlock("<!-- lua-api-reference").toStdString(),
            UI::Lua::LuaApiReference().trimmed().toStdString());
  EXPECT_EQ(ReadmeBlock("<!-- anchor-catalog").toStdString(),
            UI::Lua::AnchorCatalogReference().toStdString());
}

}  // namespace GpgFrontend::Test
