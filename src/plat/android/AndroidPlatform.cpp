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

#include <QCoreApplication>

#include "plat/common/PlatformClipboard.h"
#include "plat/common/PlatformDisplay.h"
#include "plat/common/PlatformFolder.h"
#include "plat/common/PlatformInbox.h"
#include "plat/common/PlatformPrivacy.h"
#include "plat/common/PlatformRestart.h"
#include "plat/common/PlatformShare.h"

// The Android backends of the mobile platform interfaces, through
// com.bktus.gpgfrontend.PlatformBridge (src/plat/android/package).
#if defined(Q_OS_ANDROID)

#include <QGuiApplication>
#include <QJniEnvironment>
#include <QJniObject>
#include <array>
#include <mutex>
#include <utility>

namespace GpgFrontend {

namespace {

constexpr auto kBridge = "com/bktus/gpgfrontend/PlatformBridge";
constexpr auto kActivity = "com/bktus/gpgfrontend/GpgFrontendActivity";

auto Activity() -> QJniObject {
  return QJniObject(QNativeInterface::QAndroidApplication::context());
}

void JNICALL OnShareTargetChosen(JNIEnv*, jclass, jint request) {
  ShareSession::Instance().TargetChosen(static_cast<int>(request));
}

auto SharedArrivedSlot() -> std::function<void()>& {
  static std::function<void()> arrived;
  return arrived;
}

void JNICALL OnShared(JNIEnv*, jclass) {
  // On Android's main thread: handed to the application's.
  auto* app = QCoreApplication::instance();
  if (app == nullptr) return;
  QMetaObject::invokeMethod(
      app,
      []() {
        if (const auto& arrived = SharedArrivedSlot(); arrived) arrived();
      },
      Qt::QueuedConnection);
}

auto DocumentsPickedSlot() -> DocumentsPicked& {
  static DocumentsPicked picked;
  return picked;
}

void JNICALL OnDocumentsPicked(JNIEnv* env, jclass, jobjectArray uris) {
  // On Android's main thread: read here, handed to the application's.
  QList<QUrl> urls;
  const auto length = uris != nullptr ? env->GetArrayLength(uris) : 0;
  for (jsize i = 0; i < length; ++i) {
    const auto uri =
        QJniObject::fromLocalRef(env->GetObjectArrayElement(uris, i))
            .toString();
    if (!uri.isEmpty()) urls << QUrl(uri);
  }
  auto* app = QCoreApplication::instance();
  if (app == nullptr) return;
  QMetaObject::invokeMethod(
      app,
      [urls]() {
        // Taken first: what it does may ask for the picker again.
        const auto picked = std::exchange(DocumentsPickedSlot(), {});
        if (picked) picked(urls);
      },
      Qt::QueuedConnection);
}

/// GpgFrontendActivity is being destroyed for good: on Android's main thread,
/// which Qt then holds until main() returns. exit(), not quit(): quit() asks
/// the window to close first, and the window refuses on a phone (Back takes
/// the application to the background instead).
void JNICALL OnScreenEnded(JNIEnv*, jclass) {
  auto* app = QCoreApplication::instance();
  if (app == nullptr) return;
  QMetaObject::invokeMethod(
      app, []() { QCoreApplication::exit(0); }, Qt::QueuedConnection);
}

void RegisterNatives() {
  static bool registered = false;
  if (registered) return;
  QJniEnvironment env;
  std::array<JNINativeMethod, 3> methods{{
      {"onDocumentsPicked", "([Ljava/lang/String;)V",
       reinterpret_cast<void*>(OnDocumentsPicked)},
      {"onShareTargetChosen", "(I)V",
       reinterpret_cast<void*>(OnShareTargetChosen)},
      {"onShared", "()V", reinterpret_cast<void*>(OnShared)},
  }};
  registered = env.registerNativeMethods(kBridge, methods.data(),
                                         static_cast<int>(methods.size()));
}

}  // namespace

auto CanShare() -> bool { return true; }

void ShareText(const QString& text, const QString& title, ShareCallback done) {
  RegisterNatives();
  auto& session = ShareSession::Instance();
  const auto request = session.Begin(std::move(done));

  const auto shown = QJniObject::callStaticMethod<jboolean>(
      kBridge, "shareText",
      "(Landroid/app/Activity;Ljava/lang/String;Ljava/lang/String;I)Z",
      Activity().object(), QJniObject::fromString(text).object<jstring>(),
      QJniObject::fromString(title).object<jstring>(),
      static_cast<jint>(request));
  if (!shown) session.Failed(request, QStringLiteral("no share sheet"));
}

void ShareFile(const QString& path, const QString& mime_type,
               const QString& title, ShareCallback done) {
  RegisterNatives();
  auto& session = ShareSession::Instance();
  const auto request = session.Begin(std::move(done));

  const auto shown = QJniObject::callStaticMethod<jboolean>(
      kBridge, "shareFile",
      "(Landroid/app/Activity;Ljava/lang/String;Ljava/lang/String;"
      "Ljava/lang/String;I)Z",
      Activity().object(), QJniObject::fromString(path).object<jstring>(),
      QJniObject::fromString(mime_type).object<jstring>(),
      QJniObject::fromString(title).object<jstring>(),
      static_cast<jint>(request));
  if (!shown) session.Failed(request, QStringLiteral("no share sheet"));
}

void ShareFiles(const QStringList& paths, const QString& mime_type,
                const QString& title, ShareCallback done) {
  RegisterNatives();
  auto& session = ShareSession::Instance();
  const auto request = session.Begin(std::move(done));

  QJniEnvironment env;
  auto* strings = env.findClass("java/lang/String");
  auto* array = strings == nullptr
                    ? nullptr
                    : env->NewObjectArray(static_cast<jsize>(paths.size()),
                                          strings, nullptr);
  if (array == nullptr) {
    // Out of memory, with an exception pending that must not reach the next
    // JNI call.
    env.checkAndClearExceptions();
    session.Failed(request, QStringLiteral("no share sheet"));
    return;
  }
  for (qsizetype i = 0; i < paths.size(); ++i) {
    const auto path = QJniObject::fromString(paths.at(i));
    env->SetObjectArrayElement(array, static_cast<jsize>(i),
                               path.object<jstring>());
  }
  const auto shown = QJniObject::callStaticMethod<jboolean>(
      kBridge, "shareFiles",
      "(Landroid/app/Activity;[Ljava/lang/String;Ljava/lang/String;"
      "Ljava/lang/String;I)Z",
      Activity().object(), array,
      QJniObject::fromString(mime_type).object<jstring>(),
      QJniObject::fromString(title).object<jstring>(),
      static_cast<jint>(request));
  env->DeleteLocalRef(array);
  if (!shown) session.Failed(request, QStringLiteral("no share sheet"));
}

void OpenFile(const QString& path, const QString& mime_type,
              const QString& title, ShareCallback done) {
  RegisterNatives();
  auto& session = ShareSession::Instance();
  const auto request = session.Begin(std::move(done));

  const auto shown = QJniObject::callStaticMethod<jboolean>(
      kBridge, "openFile",
      "(Landroid/app/Activity;Ljava/lang/String;Ljava/lang/String;"
      "Ljava/lang/String;I)Z",
      Activity().object(), QJniObject::fromString(path).object<jstring>(),
      QJniObject::fromString(mime_type).object<jstring>(),
      QJniObject::fromString(title).object<jstring>(),
      static_cast<jint>(request));
  if (!shown) session.Failed(request, QStringLiteral("no application"));
}

void RevokeSharedFile(const QString& path) {
  QJniObject::callStaticMethod<void>(
      kBridge, "revokeFile", "(Landroid/content/Context;Ljava/lang/String;)V",
      Activity().object(), QJniObject::fromString(path).object<jstring>());
}

auto SetSensitiveClipboardText(const QString& text) -> bool {
  return QJniObject::callStaticMethod<jboolean>(
             kBridge, "setSensitiveClip",
             "(Landroid/content/Context;Ljava/lang/String;)Z",
             Activity().object(),
             QJniObject::fromString(text).object<jstring>()) != JNI_FALSE;
}

auto ProbeSensitiveClipboardText() -> SensitiveCopyState {
  // PlatformBridge.probeSensitiveClip's answers.
  switch (QJniObject::callStaticMethod<jint>(kBridge, "probeSensitiveClip",
                                             "(Landroid/content/Context;)I",
                                             Activity().object())) {
    case 1:
      // No description in the foreground: the clipboard is empty, so
      // whatever cleared it took the copy with it.
      return QGuiApplication::applicationState() == Qt::ApplicationActive
                 ? SensitiveCopyState::kREPLACED
                 : SensitiveCopyState::kNOT_NOW;
    case 2:
      return SensitiveCopyState::kSTILL_THERE;
    case 3:
      return SensitiveCopyState::kREPLACED;
    default:
      return SensitiveCopyState::kUNKNOWN;
  }
}

auto SystemFontScale() -> qreal {
  const auto configuration =
      Activity()
          .callObjectMethod("getResources", "()Landroid/content/res/Resources;")
          .callObjectMethod("getConfiguration",
                            "()Landroid/content/res/Configuration;");
  if (!configuration.isValid()) return 1.0;
  const auto scale = configuration.getField<jfloat>("fontScale");
  return scale > 0 ? static_cast<qreal>(scale) : 1.0;
}

void HideLaunchScreen() {
  // A short fade: the launch screen's logo and the loading page's are at
  // nearly, not exactly, the same place.
  QNativeInterface::QAndroidApplication::hideSplashScreen(250);
}

namespace {

auto Strings(const QJniObject& array) -> QStringList {
  QStringList strings;
  if (!array.isValid()) return strings;
  QJniEnvironment env;
  auto* items = array.object<jobjectArray>();
  const auto length = env->GetArrayLength(items);
  for (jsize i = 0; i < length; ++i) {
    strings << QJniObject::fromLocalRef(env->GetObjectArrayElement(items, i))
                   .toString();
  }
  return strings;
}

}  // namespace

auto TakeSharedItems() -> SharedItems {
  SharedItems items;
  const auto uris = Strings(QJniObject::callStaticObjectMethod(
      kBridge, "takeSharedUris", "()[Ljava/lang/String;"));
  for (const auto& uri : uris) {
    if (uri.startsWith(QStringLiteral("content:"))) {
      items.files << QUrl(uri);
    } else {
      ++items.refused;
    }
  }
  items.text = QJniObject::callStaticObjectMethod(kBridge, "takeSharedText",
                                                  "()Ljava/lang/String;")
                   .toString();
  return items;
}

void SetSharedItemsArrived(std::function<void()> arrived) {
  RegisterNatives();
  SharedArrivedSlot() = std::move(arrived);
}

auto FolderDocumentNames(const QUrl& folder) -> std::optional<QStringList> {
  const auto names = QJniObject::callStaticObjectMethod(
      kBridge, "childNames",
      "(Landroid/content/Context;Ljava/lang/String;)[Ljava/lang/String;",
      Activity().object(),
      QJniObject::fromString(folder.toString(QUrl::FullyEncoded))
          .object<jstring>());
  if (!names.isValid()) return std::nullopt;
  return Strings(names);
}

auto FolderTreeOf(const QUrl& folder) -> std::optional<FolderTree> {
  const auto found = QJniObject::callStaticObjectMethod(
      kBridge, "treeDocuments",
      "(Landroid/content/Context;Ljava/lang/String;II)[Ljava/lang/String;",
      Activity().object(),
      QJniObject::fromString(folder.toString(QUrl::FullyEncoded))
          .object<jstring>(),
      static_cast<jint>(kMaxFolderTreeNodes),
      static_cast<jint>(kMaxFolderTreeDepth));
  if (!found.isValid()) return std::nullopt;
  const auto items = Strings(found);
  if (items.isEmpty()) return std::nullopt;
  FolderTree tree;
  tree.name = items.first();
  qsizetype at = 1;
  for (; at + 3 < items.size(); at += 4) {
    FolderNode node;
    node.folder = items.at(at) == QStringLiteral("d");
    node.path = items.at(at + 1);
    node.url = QUrl(items.at(at + 2));
    node.size = items.at(at + 3).toLongLong();
    tree.nodes.append(node);
  }
  tree.truncated = at < items.size() && items.at(at) == QStringLiteral("!");
  return tree;
}

auto CreateFolderChild(const QUrl& folder, const QString& name) -> QUrl {
  const auto uri = QJniObject::callStaticObjectMethod(
      kBridge, "createFolder",
      "(Landroid/content/Context;Ljava/lang/String;Ljava/lang/String;)"
      "Ljava/lang/String;",
      Activity().object(),
      QJniObject::fromString(folder.toString(QUrl::FullyEncoded))
          .object<jstring>(),
      QJniObject::fromString(name).object<jstring>());
  return uri.isValid() ? QUrl(uri.toString()) : QUrl();
}

auto DeleteFolderDocument(const QUrl& document) -> bool {
  return QJniObject::callStaticMethod<jboolean>(
             kBridge, "deleteDocument",
             "(Landroid/content/Context;Ljava/lang/String;)Z",
             Activity().object(),
             QJniObject::fromString(document.toString(QUrl::FullyEncoded))
                 .object<jstring>()) != JNI_FALSE;
}

auto RenameFolderDocument(const QUrl& document, const QString& name) -> QUrl {
  const auto uri = QJniObject::callStaticObjectMethod(
      kBridge, "renameDocument",
      "(Landroid/content/Context;Ljava/lang/String;Ljava/lang/String;)"
      "Ljava/lang/String;",
      Activity().object(),
      QJniObject::fromString(document.toString(QUrl::FullyEncoded))
          .object<jstring>(),
      QJniObject::fromString(name).object<jstring>());
  return uri.isValid() ? QUrl(uri.toString()) : QUrl();
}

auto FindFolderDocument(const QUrl& folder, const QString& name) -> QUrl {
  const auto uri = QJniObject::callStaticObjectMethod(
      kBridge, "findChild",
      "(Landroid/content/Context;Ljava/lang/String;Ljava/lang/String;)"
      "Ljava/lang/String;",
      Activity().object(),
      QJniObject::fromString(folder.toString(QUrl::FullyEncoded))
          .object<jstring>(),
      QJniObject::fromString(name).object<jstring>());
  return uri.isValid() ? QUrl(uri.toString()) : QUrl();
}

auto CreateFolderDocument(const QUrl& folder, const QString& name,
                          const QString& mime_type) -> QUrl {
  const auto uri = QJniObject::callStaticObjectMethod(
      kBridge, "createChild",
      "(Landroid/content/Context;Ljava/lang/String;Ljava/lang/String;"
      "Ljava/lang/String;)Ljava/lang/String;",
      Activity().object(),
      QJniObject::fromString(folder.toString(QUrl::FullyEncoded))
          .object<jstring>(),
      QJniObject::fromString(mime_type).object<jstring>(),
      QJniObject::fromString(name).object<jstring>());
  return uri.isValid() ? QUrl(uri.toString()) : QUrl();
}

auto CanSecureWindow() -> bool { return true; }

void SetWindowSecure(QWindow*, bool secure) {
  // One activity, one window: the flag is the activity's.
  QJniObject::callStaticMethod<void>(kBridge, "setSecure",
                                     "(Landroid/app/Activity;Z)V",
                                     Activity().object(),
                                     static_cast<jboolean>(secure));
}

auto PickDocuments(bool multiple, DocumentsPicked done) -> bool {
  RegisterNatives();
  DocumentsPickedSlot() = std::move(done);
  const auto shown =
      QJniObject::callStaticMethod<jboolean>(
          kBridge, "pickDocuments", "(Landroid/app/Activity;Z)Z",
          Activity().object(), static_cast<jboolean>(multiple)) != JNI_FALSE;
  if (!shown) DocumentsPickedSlot() = {};
  return shown;
}

auto SendToBackground() -> bool {
  return Activity().callMethod<jboolean>("moveTaskToBack", "(Z)Z",
                                         jboolean(true)) != JNI_FALSE;
}

auto RestartApplication() -> bool {
  return QJniObject::callStaticMethod<jboolean>(
             kBridge, "restart", "(Landroid/content/Context;)Z",
             Activity().object()) != JNI_FALSE;
}

void QuitWhenScreenEnds() {
  static std::once_flag once;
  std::call_once(once, []() {
    QJniEnvironment env;
    std::array<JNINativeMethod, 1> methods{{
        {"nativeQuit", "()V", reinterpret_cast<void*>(OnScreenEnded)},
    }};
    env.registerNativeMethods(kActivity, methods.data(),
                              static_cast<int>(methods.size()));
  });
}

}  // namespace GpgFrontend

#endif
