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

#include <cstddef>

#include "GpgFrontendTest.h"
#include "core/utils/BuildInfoUtils.h"
#include "host/SdkTestContext.h"
#include "sdk/GFSDKApp.h"
#include "sdk/GFSDKArchive.h"
#include "sdk/GFSDKCommand.h"
#include "sdk/GFSDKEditor.h"
#include "sdk/GFSDKGpg.h"
#include "sdk/GFSDKGpgList.h"
#include "sdk/GFSDKGpgResult.h"
#include "sdk/GFSDKHostApi.h"
#include "sdk/GFSDKHtmlView.h"
#include "sdk/GFSDKStorage.h"
#include "sdk/GFSDKTls.h"
#include "sdk/GFSDKUI.h"
#include "sdk/GFSDKWebEditor.h"

/**
 * @file GpgCoreTestSdkApp.cpp
 * @brief How the build ships, as a module asks it: the install kind and the
 * nightly identity the update check decides by.
 */

namespace GpgFrontend::Test {

TEST(SdkAppTest, TheBuildSaysHowItShipsAndWhichApplicationItIs) {
  SdkTestContext context("com.example.apptest.facts", 0);
  ASSERT_TRUE(context.live());

  EXPECT_FALSE(GetInstallKind().isEmpty());
  EXPECT_EQ(QString::fromUtf8(GFAppInstallKind(context.get())),
            GetInstallKind());
  EXPECT_EQ(GFAppIsNightlyIdentity(context.get()), IsStableBuild() ? 0 : 1);
}

// Ending the session is for a module with an interface, from a button the
// user pressed: one without the capability is refused, and nothing restarts.
TEST(SdkAppTest, OnlyAModuleWithAnInterfaceMayRestart) {
  SdkTestContext context("com.example.apptest.restart", 0);
  ASSERT_TRUE(context.live());
  EXPECT_EQ(GFAppRestart(context.get()), -1);
}

// The slots were appended to the app table: a host built before them
// ends its table earlier, and the module side must say "unknown" rather than
// read past its end.
TEST(SdkAppTest, AnOlderHostIsUnknownNotMisread) {
  SdkTestContext context("com.example.apptest.older", 0);
  ASSERT_TRUE(context.live());

  GFHostAppApi older = *context.get()->host->app;
  older.struct_size = offsetof(GFHostAppApi, install_kind);
  GFHostApi host = *context.get()->host;
  host.app = &older;
  GFSDKContext ctx = *context.get();
  ctx.host = &host;

  EXPECT_STREQ(GFAppInstallKind(&ctx), "");
  EXPECT_EQ(GFAppIsNightlyIdentity(&ctx), -1);
  EXPECT_EQ(GFAppRestart(&ctx), -1);
  // What the older table has still answers.
  EXPECT_EQ(QString::fromUtf8(GFAppVersion(&ctx)), GetProjectVersion());
}

namespace {

/// Stands in for a member past the end of an older host's table: a wrapper
/// that calls it read what that host never had.
template <typename Fn>
struct Trap;
template <typename R, typename... Args>
struct Trap<R (*)(Args...)> {
  static auto Call(Args... /*args*/) -> R {
    ADD_FAILURE() << "a wrapper called a member its host's table does not have";
    return R{};
  }
};

/// Runs @p call against a copy of @p live whose group at @p slot ends just
/// before @p member, as a host built before @p member was appended does. The
/// member itself is still set, to a trap: only the size says it is not there.
template <typename Group, typename Fn, typename Call>
auto CallWithAnOlderGroup(GFSDKContext* live, const Group* GFHostApi::* slot,
                          Fn Group::* member, Call call) {
  Group group{};
  group.struct_size =
      static_cast<size_t>(reinterpret_cast<const char*>(&(group.*member)) -
                          reinterpret_cast<const char*>(&group));
  group.*member = &Trap<Fn>::Call;

  GFHostApi host = *live->host;
  host.*slot = &group;
  GFSDKContext ctx = *live;
  ctx.host = &host;
  return call(&ctx);
}

/// The same for a whole group appended to GFHostApi: the host's table ends
/// before `command`, the first of them, though the group at @p slot is set.
template <typename Group, typename Fn, typename Call>
auto CallWithAnOlderHost(GFSDKContext* live, const Group* GFHostApi::* slot,
                         Fn Group::* member, Call call) {
  Group group{};
  group.struct_size = sizeof(Group);
  group.*member = &Trap<Fn>::Call;

  GFHostApi host = *live->host;
  host.*slot = &group;
  host.struct_size = offsetof(GFHostApi, command);
  GFSDKContext ctx = *live;
  ctx.host = &host;
  return call(&ctx);
}

}  // namespace

// Every member appended to a group is read only once the group's size says
// the host has it. Each wrapper here is run against a table that ends just
// before its member and must refuse, not call it.
TEST(SdkAppTest, AppendedMembersAreNotReadFromAnOlderTable) {
  SdkTestContext context("com.example.apptest.older.members", 0);
  ASSERT_TRUE(context.live());
  auto* live = context.get();

  GFBufferRef buffer = nullptr;
  GFGpgResultRef result = nullptr;
  GFGpgRecipientListRef recipients = nullptr;
  int dropped = 0;
  int64_t number = 0;

  EXPECT_EQ(CallWithAnOlderGroup(live, &GFHostApi::editor,
                                 &GFHostEditorApi::current_document,
                                 [&](GFSDKContext* ctx) {
                                   return GFEditorCurrentDocument(ctx, &buffer);
                                 }),
            -1);

  EXPECT_EQ(CallWithAnOlderGroup(
                live, &GFHostApi::gpg, &GFHostGpgApi::encrypt_symmetric,
                [&](GFSDKContext* ctx) {
                  return GFGpgEncryptSymmetric(ctx, 0, nullptr, 0, &result);
                }),
            -1);
  EXPECT_EQ(CallWithAnOlderGroup(
                live, &GFHostApi::gpg, &GFHostGpgApi::decrypt_verify,
                [&](GFSDKContext* ctx) {
                  return GFGpgDecryptVerify(ctx, 0, nullptr, &result);
                }),
            -1);
  EXPECT_EQ(CallWithAnOlderGroup(
                live, &GFHostApi::gpg, &GFHostGpgApi::import_keys_matching,
                [&](GFSDKContext* ctx) {
                  return GFGpgImportKeysMatching(ctx, 0, nullptr, "", &dropped);
                }),
            -1);
  EXPECT_EQ(CallWithAnOlderGroup(
                live, &GFHostApi::gpg, &GFHostGpgApi::sniff_signers,
                [&](GFSDKContext* ctx) {
                  return GFGpgSniffSigners(ctx, 0, nullptr, &recipients);
                }),
            -1);
  GFGpgKeyBriefListRef briefs = nullptr;
  EXPECT_EQ(
      CallWithAnOlderGroup(live, &GFHostApi::gpg, &GFHostGpgApi::key_brief_of,
                           [&](GFSDKContext* ctx) {
                             return GFGpgKeyBriefOf(ctx, 0, "", &briefs);
                           }),
      -1);

  EXPECT_EQ(CallWithAnOlderGroup(
                live, &GFHostApi::storage, &GFHostStorageApi::setting_get,
                [&](GFSDKContext* ctx) {
                  return GFStorageSettingGet(ctx, 0, "key", &buffer);
                }),
            -1);
  EXPECT_EQ(CallWithAnOlderGroup(
                live, &GFHostApi::storage, &GFHostStorageApi::setting_set,
                [&](GFSDKContext* ctx) {
                  return GFStorageSettingSet(ctx, 0, "key", nullptr);
                }),
            -1);
  EXPECT_EQ(CallWithAnOlderGroup(live, &GFHostApi::storage,
                                 &GFHostStorageApi::setting_remove,
                                 [&](GFSDKContext* ctx) {
                                   return GFStorageSettingRemove(ctx, 0, "key");
                                 }),
            -1);
  EXPECT_EQ(CallWithAnOlderGroup(
                live, &GFHostApi::storage, &GFHostStorageApi::state_get_int,
                [&](GFSDKContext* ctx) {
                  return GFStorageStateGetInt(ctx, "ns", "key", &number);
                }),
            -1);

  EXPECT_EQ(
      CallWithAnOlderGroup(
          live, &GFHostApi::ui, &GFHostUiApi::theme_color_role,
          [&](GFSDKContext* ctx) { return GFUIThemeColorForRole(ctx, 0); }),
      0U);
  EXPECT_EQ(CallWithAnOlderGroup(
                live, &GFHostApi::ui, &GFHostUiApi::copy_sensitive_text,
                [&](GFSDKContext* ctx) {
                  return GFUICopySensitiveText(ctx, nullptr, 0);
                }),
            -1);

  EXPECT_EQ(CallWithAnOlderGroup(live, &GFHostApi::native,
                                 &GFHostNativeWidgetApi::document_saved,
                                 [&](GFSDKContext* ctx) {
                                   return GFNativeDocumentSaved(ctx, 1, "", "");
                                 }),
            -1);
  EXPECT_EQ(CallWithAnOlderGroup(live, &GFHostApi::native,
                                 &GFHostNativeWidgetApi::document_result,
                                 [&](GFSDKContext* ctx) {
                                   return GFNativeDocumentResult(ctx, 1,
                                                                 nullptr);
                                 }),
            -1);
  EXPECT_EQ(
      CallWithAnOlderGroup(
          live, &GFHostApi::native, &GFHostNativeWidgetApi::page_ops_changed,
          [&](GFSDKContext* ctx) { return GFNativePageOpsChanged(ctx, 1); }),
      -1);
  EXPECT_EQ(CallWithAnOlderGroup(live, &GFHostApi::native,
                                 &GFHostNativeWidgetApi::page_subject_changed,
                                 [&](GFSDKContext* ctx) {
                                   return GFNativePageSubjectChanged(ctx, 1);
                                 }),
            -1);
  EXPECT_EQ(CallWithAnOlderGroup(
                live, &GFHostApi::native, &GFHostNativeWidgetApi::page_close,
                [&](GFSDKContext* ctx) { return GFNativePageClose(ctx, 1); }),
            -1);
  EXPECT_EQ(
      CallWithAnOlderGroup(
          live, &GFHostApi::native, &GFHostNativeWidgetApi::page_title_note,
          [&](GFSDKContext* ctx) { return GFNativePageTitleNote(ctx, 1, ""); }),
      -1);

  EXPECT_EQ(
      CallWithAnOlderGroup(
          live, &GFHostApi::command, &GFHostCommandApi::state_changed,
          [&](GFSDKContext* ctx) { return GFCommandStateChanged(ctx, "x"); }),
      GF_CMD_E_UNAVAILABLE);
}

// The same for the groups appended to the host table itself: a host built
// before them has none of them, whatever the pointers past its end hold.
TEST(SdkAppTest, AppendedGroupsAreNotReadFromAnOlderHost) {
  SdkTestContext context("com.example.apptest.older.groups", 0);
  ASSERT_TRUE(context.live());
  auto* live = context.get();

  GFBufferRef buffer = nullptr;
  int verdict = 0;

  EXPECT_EQ(CallWithAnOlderHost(
                live, &GFHostApi::command, &GFHostCommandApi::cancel,
                [&](GFSDKContext* ctx) { return GFCommandCancel(ctx, 1); }),
            GF_CMD_E_UNAVAILABLE);
  EXPECT_EQ(
      CallWithAnOlderHost(live, &GFHostApi::script, &GFHostScriptApi::load,
                          [&](GFSDKContext* ctx) {
                            return GFUILoadScript(ctx, "chunk", nullptr);
                          }),
      -1);
  EXPECT_EQ(CallWithAnOlderHost(live, &GFHostApi::native,
                                &GFHostNativeWidgetApi::unregister_widget,
                                [&](GFSDKContext* ctx) {
                                  return GFNativeWidgetUnregister(ctx,
                                                                  "widget");
                                }),
            -1);
  EXPECT_EQ(CallWithAnOlderHost(
                live, &GFHostApi::html_view, &GFHostHtmlViewApi::destroy_view,
                [&](GFSDKContext* ctx) { return GFHtmlViewDestroy(ctx, 1); }),
            GF_HTML_VIEW_E_DENIED);
  EXPECT_EQ(CallWithAnOlderHost(live, &GFHostApi::html_provider,
                                &GFHostHtmlProviderApi::unregister_provider,
                                [&](GFSDKContext* ctx) {
                                  return GFHtmlProviderUnregister(ctx,
                                                                  "provider");
                                }),
            GF_HTML_VIEW_E_DENIED);
  EXPECT_EQ(CallWithAnOlderHost(
                live, &GFHostApi::archive, &GFHostArchiveApi::zip_write,
                [&](GFSDKContext* ctx) {
                  return GFArchiveZipWrite(ctx, nullptr, 0, &buffer);
                }),
            -1);
  EXPECT_EQ(CallWithAnOlderHost(
                live, &GFHostApi::web_editor, &GFHostWebEditorApi::destroy,
                [&](GFSDKContext* ctx) { return GFWebEditorDestroy(ctx, 1); }),
            GF_HTML_VIEW_E_DENIED);
  EXPECT_EQ(CallWithAnOlderHost(
                live, &GFHostApi::web_editor_provider,
                &GFHostWebEditorProviderApi::unregister_provider,
                [&](GFSDKContext* ctx) {
                  return GFWebEditorProviderUnregister(ctx, "provider");
                }),
            GF_HTML_VIEW_E_DENIED);
  EXPECT_EQ(CallWithAnOlderHost(live, &GFHostApi::tls,
                                &GFHostTlsApi::verify_server_chain,
                                [&](GFSDKContext* ctx) {
                                  return GFTlsVerifyServerChain(
                                      ctx, nullptr, 0, "host", &verdict);
                                }),
            -1);
}

}  // namespace GpgFrontend::Test
