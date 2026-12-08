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

#include <QMessageBox>

#include "MainWindow.h"
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/module/ModuleNamespace.h"
#include "core/utils/GpgUtils.h"
#include "sdk/GFSDKHostCommands.hpp"
#include "ui/command/CommandRegistry.h"
#include "ui/dialog/KeysPicker.h"
#include "ui/function/FileTypeUtils.h"
#include "ui/function/ImportKey.h"
#include "ui/function/ShowKeyDetails.h"
#include "ui/lua/LuaMounts.h"
#include "ui/widgets/KeyList.h"
#include "ui/widgets/PlainTextEditorPage.h"
#include "ui/widgets/TextEdit.h"
#include "ui/widgets/TextEditTabWidget.h"

/**
 * @file MainWindowCommands.cpp
 * @brief The Host's own commands, and the menu actions that invoke them.
 *
 * The command registry is the one path to "do something", for the Host as
 * much as for a module: the Save menu entry, a module's C++ and a module's UI
 * script all reach `org.gpgfrontend.document.save` the same way, with the
 * same checks. What lives here is the Host's implementation of each, wrapped
 * around the slots that already existed.
 *
 * Titles are marked in MainWindow's own translation context with the same
 * source text as the menu entries, so a command shows exactly the words the
 * menu always did, in every language that already had them.
 */

namespace GpgFrontend::UI {

namespace {

namespace host = gf::cmd::host;
using gf::cmd::CommandContext;
using gf::cmd::Outcome;
using gf::cmd::Unit;

constexpr auto kContext = "GpgFrontend::UI::MainWindow";

auto Ok() -> Outcome<Unit> { return Outcome<Unit>::Success({}); }

auto NoWindow() -> Outcome<Unit> {
  return Outcome<Unit>::Failure(GF_CMD_E_UNAVAILABLE,
                                u"the main window is gone"_s);
}

auto NoDocument() -> Outcome<Unit> {
  return Outcome<Unit>::Failure(GF_CMD_E_BAD_ARGS, u"no such document"_s);
}

}  // namespace

/**
 * @brief The implementations. A friend of MainWindow, so each one wraps a
 *        slot rather than reimplementing it.
 */
struct HostCommandHandlers {
  static QPointer<MainWindow> window;

  /// The target document, made current -- the existing slots all act on
  /// the current tab, of any type. Null when there is no such document.
  static auto Focus(const gf::cmd::DocumentRef& target) -> QWidget* {
    if (window.isNull()) return nullptr;
    auto* tabs = window->edit_->TabWidget();
    auto* page = tabs->PageForDocument(target.id);
    if (page != nullptr) tabs->setCurrentWidget(page);
    return page;
  }

  static auto DocumentNew(const CommandContext&,
                          const host::DocumentNew::Args& a)
      -> Outcome<host::DocumentNew::Result> {
    using R = Outcome<host::DocumentNew::Result>;
    if (window.isNull()) return R::Failure(GF_CMD_E_UNAVAILABLE, {});
    auto* page = window->edit_->TabWidget()->SlotNewTab(
        a.type.isEmpty() ? u"text"_s : a.type, SanitizedDocumentTitle(a.title),
        QIcon(), {});
    return R::Success({TextEditTabWidget::DocumentIdOf(page)});
  }

  static auto DocumentOpen(const CommandContext& ctx,
                           const host::DocumentOpen::Args& a)
      -> Outcome<host::DocumentOpen::Result> {
    using R = Outcome<host::DocumentOpen::Result>;
    if (window.isNull()) return R::Failure(GF_CMD_E_UNAVAILABLE, {});
    // A module cannot bind a tab to a file. A bound, saved tab is one the next
    // Save writes straight back to its path without asking, so letting a
    // module name that path would let it write any file the user can write.
    // What a module opens is always a new, unsaved document; saving it asks.
    const bool from_host = ctx.caller.isEmpty();
    const auto id = window->edit_->OpenDocument(
        a.type, SanitizedDocumentTitle(a.title), from_host ? a.path : QString(),
        BlobToGFBuffer(a.content), from_host && a.saved, a.modified);
    if (id == 0) return R::Failure(GF_CMD_E_FAILED, {});
    return R::Success({id});
  }

  static auto Save(const CommandContext&, const host::DocumentSave::Args& a)
      -> Outcome<Unit> {
    if (window.isNull()) return NoWindow();
    if (Focus(a.target) == nullptr) return NoDocument();
    window->edit_->SlotSave();
    return Ok();
  }

  static auto SaveAs(const CommandContext&, const host::DocumentSaveAs::Args& a)
      -> Outcome<Unit> {
    if (window.isNull()) return NoWindow();
    if (Focus(a.target) == nullptr) return NoDocument();
    window->edit_->SlotSaveAs();
    return Ok();
  }

  static auto Close(const CommandContext&, const host::DocumentClose::Args& a)
      -> Outcome<Unit> {
    if (window.isNull()) return NoWindow();
    if (Focus(a.target) == nullptr) return NoDocument();
    window->edit_->SlotCloseTab();
    return Ok();
  }

  static auto DocumentFocus(const CommandContext&,
                            const host::DocumentFocus::Args& a)
      -> Outcome<Unit> {
    if (window.isNull()) return NoWindow();
    if (Focus(a.target) == nullptr) return NoDocument();
    return Ok();
  }

  // --- the crypto family: one implementation, parameterized by operation

  enum class Op {
    kEncrypt,
    kDecrypt,
    kSign,
    kVerify,
    kEncryptSign,
    kDecryptVerify
  };

  static auto ActionFor(Op op) -> QAction* {
    if (window.isNull()) return nullptr;
    switch (op) {
      case Op::kEncrypt:
        return window->encrypt_act_;
      case Op::kDecrypt:
        return window->decrypt_act_;
      case Op::kSign:
        return window->sign_act_;
      case Op::kVerify:
        return window->verify_act_;
      case Op::kEncryptSign:
        return window->encrypt_sign_act_;
      case Op::kDecryptVerify:
        return window->decrypt_verify_act_;
    }
    return nullptr;
  }

  template <Op kOp>
  static auto Crypto(const CommandContext&, const host::detail::TargetArgs& a)
      -> Outcome<Unit> {
    if (window.isNull()) return NoWindow();
    if (Focus(a.target) == nullptr) return NoDocument();
    switch (kOp) {
      case Op::kEncrypt:
        window->SlotGeneralEncrypt(false);
        break;
      case Op::kDecrypt:
        window->SlotGeneralDecrypt(false);
        break;
      case Op::kSign:
        window->SlotGeneralSign(false);
        break;
      case Op::kVerify:
        window->SlotGeneralVerify(false);
        break;
      case Op::kEncryptSign:
        window->SlotGeneralEncryptSign(false);
        break;
      case Op::kDecryptVerify:
        window->SlotGeneralDecryptVerify(false);
        break;
    }
    return Ok();
  }

  /// Whether the operation applies to the current document: the menu has
  /// always worked this out, so the command asks the menu entry.
  template <Op kOp>
  static auto CryptoState(const CommandContext&) -> uint32_t {
    const auto* act = ActionFor(kOp);
    if (act == nullptr) return 0;
    return act->isEnabled() ? GF_CMD_STATE_ENABLED | GF_CMD_STATE_VISIBLE
                            : GF_CMD_STATE_VISIBLE;
  }

  /**
   * @brief Encrypt the Host's way, then encode with the caller's own encoder.
   *
   * A module may name only an encoder in its own namespace: it asks the Host
   * to run its codec, never somebody else's.
   */
  static auto EncryptEncoded(const CommandContext& ctx,
                             const host::CryptoEncryptEncoded::Args& a)
      -> Outcome<Unit> {
    if (window.isNull()) return NoWindow();
    if (!ctx.caller.isEmpty() && !Module::IsOwnedName(ctx.caller, a.encoder)) {
      return Outcome<Unit>::Failure(GF_CMD_E_DENIED,
                                    u"not the caller's own encoder"_s);
    }
    if (!CommandRegistry::Instance()
             .ProvidersWithFlag(gf::cmd::kOutputEncoder)
             .contains(a.encoder)) {
      return Outcome<Unit>::Failure(GF_CMD_E_UNKNOWN, u"no such encoder"_s);
    }
    if (Focus(a.target) == nullptr) return NoDocument();
    window->exec_encoded_encrypt_helper(a.encoder, a.sign);
    return Ok();
  }

  /**
   * @brief Only a text tab, where the encoding replaces the text; and only
   *        when an encryption applies to it.
   *
   * With no key checked, Encrypt is disabled and Sym. Encrypt is what
   * applies -- this encrypts with a passphrase then -- so any of the three
   * enables it. Whether this call needs a key is checked when it runs.
   */
  static auto EncryptEncodedState(const CommandContext&) -> uint32_t {
    if (window.isNull()) return 0;
    const bool text = window->edit_->CurPageIsPlainText();
    const bool any = window->encrypt_act_->isEnabled() ||
                     window->sym_encrypt_act_->isEnabled() ||
                     window->encrypt_sign_act_->isEnabled();
    return text && any ? GF_CMD_STATE_ENABLED | GF_CMD_STATE_VISIBLE
                       : GF_CMD_STATE_VISIBLE;
  }

  static auto ImportKeys(const CommandContext&, const host::KeysImport::Args& a)
      -> Outcome<Unit> {
    if (window.isNull()) return NoWindow();
    UI::ImportKeys(window, window->GetCurrentGpgContextChannel(),
                   BlobToGFBuffer(a.data));
    return Ok();
  }

  static auto OpenKeyManager(const CommandContext&, const Unit&)
      -> Outcome<Unit> {
    if (window.isNull()) return NoWindow();
    window->slot_open_key_management();
    return Ok();
  }

  /// A subkey shows the certificate owning it; a channel no database was
  /// opened on is refused rather than given a context built on the spot.
  static auto ShowKeyDetails(const CommandContext&,
                             const host::KeysShowDetails::Args& a)
      -> Outcome<Unit> {
    if (window.isNull()) return NoWindow();
    const int channel =
        a.channel >= 0 ? static_cast<int>(a.channel)
                       : window->m_key_list_->GetCurrentGpgContextChannel();
    if (LookupChannelHandle(channel).state != ChannelHandleState::kAVAILABLE) {
      return Outcome<Unit>::Failure(GF_CMD_E_BAD_ARGS,
                                    u"no key database on that channel"_s);
    }
    auto key = AbstractKeyRepository::GetInstance(channel).GetKey(a.key);
    if (key != nullptr && key->KeyType() == GpgAbstractKeyType::kGPG_SUBKEY) {
      const auto* sub = dynamic_cast<const GpgSubKey*>(key.get());
      key = sub == nullptr ? nullptr : sub->Convert2GpgKey();
    }
    if (key == nullptr || key->KeyType() != GpgAbstractKeyType::kGPG_KEY) {
      return Outcome<Unit>::Failure(GF_CMD_E_BAD_ARGS, u"no such key"_s);
    }
    QWidget* parent = QApplication::activeModalWidget();
    if (parent == nullptr) parent = window;
    UI::ShowKeyDetails(parent, channel, key);
    return Ok();
  }

  static auto OpenSettings(const CommandContext&, const Unit&)
      -> Outcome<Unit> {
    if (window.isNull()) return NoWindow();
    window->slot_open_settings_dialog();
    return Ok();
  }

  /// A module's own dialog or page mount, and only its own.
  static auto ViewOpen(const CommandContext& ctx, const host::ViewOpen::Args& a)
      -> Outcome<Unit> {
    if (window.isNull()) return NoWindow();
    // A page goes in the main window's tab area; anything else is a dialog,
    // which refuses what is not one.
    const auto mount = Lua::FindViewMount(ctx.caller, a.view.id);
    if (mount.has_value() && mount->kind == Lua::AnchorKind::kPAGE) {
      const auto status =
          window->edit_->TabWidget()->OpenModulePage(ctx.caller, *mount, {});
      if (status != GF_CMD_OK) {
        return Outcome<Unit>::Failure(status, u"no such view"_s);
      }
      return Ok();
    }
    const auto status = Lua::OpenDialogMount(ctx.caller, a.view.id, {}, window);
    if (status != GF_CMD_OK) {
      return Outcome<Unit>::Failure(status, u"no such view"_s);
    }
    return Ok();
  }

  static auto CheckedKeys(const CommandContext&, const Unit&)
      -> Outcome<host::KeysChecked::Result> {
    using R = Outcome<host::KeysChecked::Result>;
    if (window.isNull()) return R::Failure(GF_CMD_E_UNAVAILABLE, {});
    host::KeysChecked::Result result;
    result.channel = window->m_key_list_->GetCurrentGpgContextChannel();
    // Key groups stand for their members: the answer is always real keys.
    QSet<QString> seen;
    for (const auto& key :
         ConvertKey2GpgKeyList(static_cast<int>(result.channel),
                               window->m_key_list_->GetCheckedKeys())) {
      if (key == nullptr || seen.contains(key->Fingerprint())) continue;
      seen.insert(key->Fingerprint());
      result.keys.append(gf::cmd::KeyRef{
          result.channel, key->ID(), key->Fingerprint(), key->IsPrivateKey()});
    }
    return R::Success(result);
  }

  static auto SetCheckedKeys(const CommandContext&,
                             const host::KeysSetChecked::Args& a)
      -> Outcome<host::KeysSetChecked::Result> {
    using R = Outcome<host::KeysSetChecked::Result>;
    if (window.isNull()) return R::Failure(GF_CMD_E_UNAVAILABLE, {});
    host::KeysSetChecked::Result result;
    if (a.channel >= 0 &&
        a.channel != window->m_key_list_->GetCurrentGpgContextChannel()) {
      return R::Success(result);
    }
    result.applied = true;
    result.checked = window->m_key_list_->CheckOnly(a.fingerprints);
    return R::Success(result);
  }

  /// Answered when the picker closes. Parented on whatever is in front --
  /// the Settings dialog, say -- so it is never opened behind a modal one.
  static void PickKeys(const CommandContext&, host::KeysPick::Args a,
                       gf::cmd::Reply<host::KeysPick::Result> reply) {
    if (window.isNull()) {
      reply.Fail(GF_CMD_E_UNAVAILABLE, u"the main window is gone"_s);
      return;
    }
    const int channel =
        a.channel >= 0 ? static_cast<int>(a.channel)
                       : window->m_key_list_->GetCurrentGpgContextChannel();
    auto& repository = AbstractKeyRepository::GetInstance(channel);
    const auto offer = repository.GetKeys(a.offer);
    if (!a.offer.isEmpty() && offer.isEmpty()) {
      reply.Fail(GF_CMD_E_BAD_ARGS, u"none of the offered keys exist"_s);
      return;
    }

    QWidget* parent = QApplication::activeModalWidget();
    if (parent == nullptr) parent = QApplication::activeWindow();
    if (parent == nullptr) parent = window;
    KeysPicker* picker = nullptr;
    if (a.sign) {
      picker = new SigningKeysPicker(channel, offer, parent);
    } else {
      picker = new EncryptionKeysPicker(channel, offer, parent);
    }
    picker->SetCheckedKeys(repository.GetKeys(a.checked));

    QObject::connect(
        picker, &QDialog::finished, picker, [picker, channel, reply](int code) {
          host::KeysPick::Result result;
          result.picked = code == QDialog::Accepted;
          if (result.picked) {
            const auto add = [&result](const QString& fpr, const QString& use) {
              if (fpr.isEmpty() || use.isEmpty()) return;
              if (result.use.contains(use)) return;
              result.fingerprints.append(fpr);
              result.use.append(use);
            };
            for (const auto& k : PreferPickedSubkeys(picker->GetKeys())) {
              const auto owner = PickedKeyOwner(k);
              if (!owner.isEmpty()) {
                add(owner, PickedKeySpec(k));
                continue;
              }
              // A group: its members, each as a whole key.
              for (const auto& key : ConvertKey2GpgKeyList(channel, {k})) {
                if (key != nullptr) {
                  add(key->Fingerprint(), key->Fingerprint());
                }
              }
            }
          }
          reply.Ok(result);
          picker->deleteLater();
        });
    picker->open();
  }

  static auto Message(const CommandContext& ctx,
                      const host::AppMessage::Args& a) -> Outcome<Unit> {
    if (window.isNull()) return NoWindow();
    auto icon = QMessageBox::Information;
    switch (a.severity) {
      case host::AppMessage::Severity::kWarning:
        icon = QMessageBox::Warning;
        break;
      case host::AppMessage::Severity::kError:
        icon = QMessageBox::Critical;
        break;
      default:
        break;
    }
    // A module's words, shown as words: rich text from it would be markup the
    // Host renders, links included. Said who it is from, and not waited on,
    // so the command returns at once.
    auto* box = new QMessageBox(icon, a.title, a.text, QMessageBox::Ok, window);
    box->setTextFormat(Qt::PlainText);
    if (!ctx.caller.isEmpty()) {
      box->setInformativeText(
          QCoreApplication::translate("GpgFrontend::UI::MainWindow",
                                      "From the module %1.")
              .arg(ctx.caller));
    }
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->open();
    return Ok();
  }
};

QPointer<MainWindow> HostCommandHandlers::window;

void MainWindow::register_host_commands() {
  using H = HostCommandHandlers;
  H::window = this;

  auto& r = CommandRegistry::Instance();
  auto reg = [&r](gf::cmd::Binding b, const char* title,
                  const char* description = "") {
    r.RegisterHost(b, HostCommandText{kContext, title, description, ""});
  };
  auto crypto = [&r](gf::cmd::Binding b, auto state, const char* title,
                     const char* description) {
    b.state = state;
    r.RegisterHost(
        b, HostCommandText{
               kContext, title, description,
               QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Crypto")});
  };

  reg(gf::cmd::Bind<host::DocumentNew, &H::DocumentNew>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "New Text Editor"));
  reg(gf::cmd::Bind<host::DocumentOpen, &H::DocumentOpen>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Open"));
  reg(gf::cmd::Bind<host::DocumentSave, &H::Save>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Save File"),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow",
                        "Save the current File"));
  reg(gf::cmd::Bind<host::DocumentSaveAs, &H::SaveAs>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Save As"),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow",
                        "Save the current File as..."));
  reg(gf::cmd::Bind<host::DocumentClose, &H::Close>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Close Tab"),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow",
                        "Close the current tab"));
  reg(gf::cmd::Bind<host::DocumentFocus, &H::DocumentFocus>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Show Tab"),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow",
                        "Bring an open document's tab to the front"));

  crypto(gf::cmd::Bind<host::CryptoEncrypt, &H::Crypto<H::Op::kEncrypt>>(),
         &H::CryptoState<H::Op::kEncrypt>,
         QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Encrypt"),
         QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Encrypt Message"));
  crypto(gf::cmd::Bind<host::CryptoDecrypt, &H::Crypto<H::Op::kDecrypt>>(),
         &H::CryptoState<H::Op::kDecrypt>,
         QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Decrypt"),
         QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Decrypt Message"));
  crypto(gf::cmd::Bind<host::CryptoSign, &H::Crypto<H::Op::kSign>>(),
         &H::CryptoState<H::Op::kSign>,
         QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Sign"),
         QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Sign Message"));
  crypto(gf::cmd::Bind<host::CryptoVerify, &H::Crypto<H::Op::kVerify>>(),
         &H::CryptoState<H::Op::kVerify>,
         QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Verify"),
         QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Verify Message"));
  crypto(
      gf::cmd::Bind<host::CryptoEncryptSign, &H::Crypto<H::Op::kEncryptSign>>(),
      &H::CryptoState<H::Op::kEncryptSign>,
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Encrypt && Sign"),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow",
                        "Encrypt and Sign Message"));
  crypto(gf::cmd::Bind<host::CryptoDecryptVerify,
                       &H::Crypto<H::Op::kDecryptVerify>>(),
         &H::CryptoState<H::Op::kDecryptVerify>,
         QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Decrypt && Verify"),
         QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow",
                           "Decrypt and Verify Message"));

  crypto(gf::cmd::Bind<host::CryptoEncryptEncoded, &H::EncryptEncoded>(),
         &H::EncryptEncodedState,
         QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Encrypt and Encode"),
         QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow",
                           "Encrypt the message, then encode it with a "
                           "module's encoder"));

  reg(gf::cmd::Bind<host::KeysImport, &H::ImportKeys>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Import Key"));
  reg(gf::cmd::Bind<host::KeysOpenManager, &H::OpenKeyManager>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Manage Keys"),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Open Key Management"));
  reg(gf::cmd::Bind<host::KeysShowDetails, &H::ShowKeyDetails>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Key Details"));
  reg(gf::cmd::Bind<host::AppOpenSettings, &H::OpenSettings>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Settings"),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Open settings dialog"));
  reg(gf::cmd::Bind<host::ViewOpen, &H::ViewOpen>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Open"));
  reg(gf::cmd::Bind<host::KeysChecked, &H::CheckedKeys>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Checked Keys"));
  reg(gf::cmd::Bind<host::KeysSetChecked, &H::SetCheckedKeys>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Check Keys"));
  reg(gf::cmd::Bind<host::KeysPick, &H::PickKeys>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Select Keys"));
  reg(gf::cmd::Bind<host::AppMessage, &H::Message>(),
      QT_TRANSLATE_NOOP("GpgFrontend::UI::MainWindow", "Message"));
}

void MainWindow::invoke_host_command(const char* id) {
  gf::cmd::EncodeState st;
  const auto target =
      gf::cmd::EncodeMap(gf::cmd::host::detail::TargetArgs{}, st);
  const auto command = QString::fromLatin1(id);

  // Commands that take no arguments are given none: the registry refuses an
  // argument a command does not declare, which is what makes a typo in a
  // module's call fail loudly instead of being ignored. Everything else a
  // menu reaches through here acts on the current document, so it gets the
  // current-document target; a command with other arguments has to be given
  // them by its caller, through the overload below.
  const auto descriptor = CommandRegistry::Instance().Describe(command);
  const auto declares_args =
      descriptor.has_value() && !descriptor->value(u"args"_s)
                                     .toMap()
                                     .value(u"fields"_s)
                                     .toArray()
                                     .isEmpty();
  invoke_host_command(id, declares_args ? target : QCborMap{});
}

void MainWindow::invoke_host_command(const char* id, const QCborMap& args) {
  const auto command = QString::fromLatin1(id);
  const auto ticket = CommandRegistry::Instance().Invoke(
      command, args, {}, CommandCaller{{}, 0, u"host"_s}, {},
      [command](gf::cmd::RawResult r) {
        if (r.status != GF_CMD_OK) {
          LOG_W() << "host command" << command << "failed:" << r.status
                  << r.error;
        }
      });
  if (ticket.status != GF_CMD_OK && ticket.status != GF_CMD_E_DISABLED) {
    LOG_W() << "host command" << command << "refused:" << ticket.status;
  }
}

}  // namespace GpgFrontend::UI
