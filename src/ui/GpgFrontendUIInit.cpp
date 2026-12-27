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

#include "GpgFrontendUIInit.h"

#include <QtNetwork>

#include "core/GFConstants.h"
#include "core/function/CoreInitProgress.h"
#include "core/function/CoreSignalStation.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/model/SettingsObject.h"
#include "core/module/GlobalRegisterTableKeys.h"
#include "core/module/ModuleManager.h"
#include "core/utils/BuildInfoUtils.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "plat/common/PlatformClipboard.h"
#include "plat/common/PlatformHtmlView.h"
#include "plat/common/PlatformWebEditor.h"
#include "shell/present/TranslationUtils.h"
#include "ui/UIModuleManager.h"
#include "ui/UISignalStation.h"
#include "ui/function/ApplicationRestart.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/OpenPGPEnvGuard.h"
#include "ui/function/PassphrasePrompt.h"
#include "ui/function/SmartCards.h"
#include "ui/function/UIStyle.h"
#include "ui/main_window/MainWindow.h"

namespace GpgFrontend::UI {

namespace {

/// Set by the program; see SetStartupCancelHandler().
std::function<void()> g_startup_cancel_handler;

[[noreturn]] void TerminateSelfImmediately() {
  qWarning() << "Application startup was canceled. Terminating process.";
  if (g_startup_cancel_handler) g_startup_cancel_handler();
  std::_Exit(0);
}

/**
 * @brief The wording for one startup step.
 *
 * The core reports a code, not a sentence, because it begins initializing
 * before InitUITranslations() has installed a translator -- a string built
 * there would resolve against an empty catalog and reach the user in English
 * whatever their language. So the wording lives here, and QCoreApplication::tr
 * keeps these strings in the same catalog context as the rest of this dialog.
 */
auto DescribeCoreInitStep(CoreInitStep step, const QString& subject)
    -> QString {
  switch (step) {
    case CoreInitStep::kSTARTING_UP:
      return QCoreApplication::tr("Starting up...");
    case CoreInitStep::kCHECKING_GNUPG_ENV:
      return QCoreApplication::tr("Checking the GnuPG environment...");
    case CoreInitStep::kCHECKING_RUST_ENGINE:
      return QCoreApplication::tr("Checking the rPGP engine...");
    case CoreInitStep::kRESOLVING_PATHS:
      return QCoreApplication::tr("Resolving GnuPG paths...");
    case CoreInitStep::kREFRESHING_BACKEND_ENGINE:
      return QCoreApplication::tr("Preparing the OpenPGP backend engine...");
    case CoreInitStep::kBUILDING_DEFAULT_CONTEXT:
      return QCoreApplication::tr("Building the default engine context...");
    case CoreInitStep::kLOADING_KEY_DATABASE:
      return subject.isEmpty()
                 ? QCoreApplication::tr("Loading key databases...")
                 // The core reports the stored name; it has no id to give
                 // here, and a user's database can never be named like the
                 // built-in one (IsReservedKeyDatabaseName).
                 : QCoreApplication::tr("Loading key database \"%1\"...")
                       .arg(KeyDatabaseDisplayName({}, subject));
    case CoreInitStep::kSCANNING_MODULES:
      return QCoreApplication::tr("Scanning modules...");
    case CoreInitStep::kVERIFYING_MODULES:
      return QCoreApplication::tr("Verifying modules...");
    case CoreInitStep::kLOADING_MODULE:
      return subject.isEmpty()
                 ? QCoreApplication::tr("Loading modules...")
                 : QCoreApplication::tr("Loading module \"%1\"...")
                       .arg(subject);
    case CoreInitStep::kREADY:
      return QCoreApplication::tr("Ready.");
  }
  return {};
}

/// The startup dialog's width, and what the layout leaves inside its margins.
constexpr int kStartupDialogWidth = 460;
constexpr int kStartupDialogMargin = 28;
constexpr int kStartupDialogContentWidth =
    kStartupDialogWidth - 2 * kStartupDialogMargin;
/// The badge beside the heading.
constexpr int kStartupLogoSize = 48;
/// The progress track: a slim rounded line rather than the platform's slab.
constexpr int kStartupProgressHeight = 6;
/// Space between the step line and the percentage beside it.
constexpr int kStartupStatusSpacing = 12;

/**
 * @brief The logo, heading and version line that open the startup dialog.
 *
 * Built here rather than with CreateDialogHeader(): that one ends in a rule
 * and suits a dialog that asks something, where this one only reports, and a
 * rule across a window this small cuts it in half.
 */
auto CreateStartupHeader(QWidget* parent) -> QLayout* {
  auto* logo_label = new QLabel(parent);
  const auto dpr = parent->devicePixelRatioF();
  auto logo = QPixmap(u":/icons/gpgfrontend_logo.png"_s)
                  .scaled(QSize(kStartupLogoSize, kStartupLogoSize) * dpr,
                          Qt::KeepAspectRatio, Qt::SmoothTransformation);
  logo.setDevicePixelRatio(dpr);
  logo_label->setPixmap(logo);
  logo_label->setFixedSize(kStartupLogoSize, kStartupLogoSize);

  auto* title_label =
      new QLabel(QCoreApplication::tr("Preparing OpenPGP Environment"), parent);
  auto title_font = title_label->font();
  title_font.setBold(true);
  title_font.setPointSizeF(title_font.pointSizeF() * 1.3);
  title_label->setFont(title_font);

  auto* version_label =
      new QLabel(u"%1 %2"_s.arg(GetProjectName(), GetProjectVersion()), parent);
  version_label->setTextFormat(Qt::PlainText);
  SetLabelTextColor(version_label, MutedTextColor(version_label->palette()));

  auto* text_column = new QVBoxLayout();
  text_column->setSpacing(2);
  text_column->addStretch();
  text_column->addWidget(title_label);
  text_column->addWidget(version_label);
  text_column->addStretch();

  auto* header = new QHBoxLayout();
  header->setSpacing(16);
  header->addWidget(logo_label, 0, Qt::AlignVCenter);
  header->addLayout(text_column, 1);
  return header;
}

void WaitEnvCheckingProcess() {
  FLOG_D() << "we need to wait for env checking process";

  auto env_state = Module::RetrieveRTValueTypedOrDefault<>(
      Module::kGRTCoreNamespace, Module::kCoreStateAll, 0);
  FLOG_D("ui is ready to wait for env initialized, env_state: %d", env_state);

  if (env_state == 1) {
    FLOG_D("env state turned initialized before the looper start");
    return;
  }

  auto* dialog = new QDialog(nullptr);
  dialog->setAttribute(Qt::WA_DeleteOnClose);
  dialog->setWindowTitle(QCoreApplication::tr("Starting GpgFrontend"));
  dialog->setModal(true);
  dialog->setWindowFlag(Qt::WindowContextHelpButtonHint, false);
  dialog->setWindowFlag(Qt::MSWindowsFixedSizeDialogHint, true);

  // A slim rounded line in the palette's own highlight, the same on every
  // platform. The percentage is its own label beside the step line: a number
  // painted inside a 6px track cannot be read, and one hung off its end by the
  // style floats free of everything else.
  auto* progress_bar = new QProgressBar;
  progress_bar->setRange(0, 100);
  progress_bar->setValue(0);
  progress_bar->setTextVisible(false);
  progress_bar->setFixedHeight(kStartupProgressHeight);
  const auto radius = kStartupProgressHeight / 2;
  progress_bar->setStyleSheet(
      u"QProgressBar { border: none; border-radius: %1px;"
      " background: %2; }"
      "QProgressBar::chunk { border-radius: %1px;"
      " background: %3; }"_s.arg(radius)
          .arg(BorderColor(progress_bar->palette()).name(),
               progress_bar->palette().color(QPalette::Highlight).name()));

  // Reports arrive in jumps -- a whole key database or module at a time -- so
  // the bar glides to each new value instead of snapping to it.
  auto* progress_animation =
      new QPropertyAnimation(progress_bar, QByteArrayLiteral("value"), dialog);
  progress_animation->setDuration(250);
  progress_animation->setEasingCurve(QEasingCurve::OutCubic);

  // The one line that says what is actually happening. Elided rather than
  // wrapped: a key database is a filesystem path, and letting one wrap would
  // resize the dialog every few hundred milliseconds during a start.
  auto* detail_label = new QLabel;
  detail_label->setWordWrap(false);
  detail_label->setTextFormat(Qt::PlainText);
  SetLabelTextColor(detail_label, MutedTextColor(detail_label->palette()));

  // Wide enough for "100%" from the start, so the step line beside it never
  // shifts as the number grows a digit.
  auto* percent_label = new QLabel(u"0%"_s);
  percent_label->setTextFormat(Qt::PlainText);
  percent_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  percent_label->setFixedWidth(
      percent_label->fontMetrics().horizontalAdvance(u"100%"_s));
  SetLabelTextColor(percent_label, MutedTextColor(percent_label->palette()));
  // Follows the bar rather than the report, so the number counts up with the
  // glide instead of racing ahead of it.
  QObject::connect(progress_bar, &QProgressBar::valueChanged, percent_label,
                   [percent_label](int value) {
                     percent_label->setText(u"%1%"_s.arg(value));
                   });

  auto* status_layout = new QHBoxLayout;
  status_layout->setSpacing(kStartupStatusSpacing);
  status_layout->addWidget(detail_label, 1);
  status_layout->addWidget(percent_label);

  auto* cancel_button = new QPushButton(QCoreApplication::tr("Cancel"));

  auto* button_layout = new QHBoxLayout;
  button_layout->addStretch();
  button_layout->addWidget(cancel_button);

  auto* layout = new QVBoxLayout(dialog);
  layout->setContentsMargins(kStartupDialogMargin, 24, kStartupDialogMargin,
                             20);
  layout->setSpacing(0);
  layout->addLayout(CreateStartupHeader(dialog));
  layout->addSpacing(22);
  layout->addWidget(progress_bar);
  layout->addSpacing(8);
  layout->addLayout(status_layout);
  layout->addSpacing(18);
  layout->addLayout(button_layout);

  QEventLoop looper;

  const auto apply_progress = [progress_bar, progress_animation, detail_label,
                               percent_label](int percent, CoreInitStep step,
                                              const QString& subject) {
    // Glide forward; a report that goes back (a restarted phase) is shown as
    // it is rather than animated in reverse.
    progress_animation->stop();
    if (percent > progress_bar->value()) {
      progress_animation->setStartValue(progress_bar->value());
      progress_animation->setEndValue(percent);
      progress_animation->start();
    } else {
      progress_bar->setValue(percent);
    }

    const auto text = DescribeCoreInitStep(step, subject);

    // Reports can arrive before the dialog is mapped, when the label has no
    // width yet and eliding against it would leave nothing but the ellipsis.
    // Fall back to what the layout will give it: the dialog's width less its
    // horizontal margins and the percentage beside it.
    auto available = detail_label->width();
    const auto fallback = kStartupDialogContentWidth - kStartupStatusSpacing -
                          percent_label->width();
    if (available < fallback) available = fallback;

    detail_label->setText(detail_label->fontMetrics().elidedText(
        text, Qt::ElideMiddle, available));
    detail_label->setToolTip(text);
  };

  // Something true on the line before the first report arrives.
  apply_progress(0, CoreInitStep::kSTARTING_UP, {});

  // Fixed, not merely resized: the step line changes several times a second
  // and nothing it says should be able to move the window.
  dialog->setFixedSize(kStartupDialogWidth, dialog->sizeHint().height());

  QApplication::connect(
      CoreSignalStation::GetInstance(),
      &CoreSignalStation::SignalCoreInitProgress, dialog,
      [apply_progress](int percent, CoreInitStep step, QString subject) {
        apply_progress(percent, step, subject);
      });

  const auto close_dialog = [dialog]() {
    LOG_D() << "closing env checking dialog";

    if (dialog != nullptr) {
      dialog->accept();
      dialog->deleteLater();
    }
  };

  QApplication::connect(CoreSignalStation::GetInstance(),
                        &CoreSignalStation::SignalCoreFullyLoaded, dialog,
                        [close_dialog]() {
                          LOG_D() << "ui caught signal: core fully loaded";
                          close_dialog();
                        });

  QApplication::connect(CoreSignalStation::GetInstance(),
                        &CoreSignalStation::SignalBadOpenPGPEnv, dialog,
                        [close_dialog]() {
                          LOG_D() << "ui caught signal: core loading failed";
                          close_dialog();
                        });

  QApplication::connect(CoreSignalStation::GetInstance(),
                        &CoreSignalStation::SignalCoreFullyLoaded, &looper,
                        &QEventLoop::quit);

  QApplication::connect(CoreSignalStation::GetInstance(),
                        &CoreSignalStation::SignalBadOpenPGPEnv, &looper,
                        &QEventLoop::quit);

  QApplication::connect(cancel_button, &QPushButton::clicked, dialog, []() {
    FLOG_D("cancel clicked on waiting dialog");
    TerminateSelfImmediately();
  });

  QApplication::connect(dialog, &QDialog::rejected, dialog, []() {
    FLOG_D("waiting dialog rejected");
    TerminateSelfImmediately();
  });

  // The connections above already subscribe to the core's terminal state. They
  // are edge-triggered and cross-thread, though, so they only fire reliably
  // once looper.exec() is running. The gap is dialog->show(): on macOS it can
  // pump the event loop, delivering a queued QEventLoop::quit before exec()
  // starts -- where it is a no-op -- and the dialog would then wait forever
  // even though the core is already initialized (exactly the fresh-install
  // stall).
  dialog->show();
  dialog->raise();
  dialog->activateWindow();

  // Authoritative re-check, placed after show() (the only thing that pumps
  // events here) and immediately before blocking. The monitor publishes
  // env.state.* before emitting its signals, so reading the state now closes
  // the window the signals leave open -- no polling needed. From here to
  // looper.exec() nothing pumps events, so any later transition is safely
  // delivered to the running loop.
  const auto core_reached_terminal_state = []() -> bool {
    return Module::RetrieveRTValueTypedOrDefault<>(
               Module::kGRTCoreNamespace, Module::kCoreStateAll, 0) == 1 ||
           Module::RetrieveRTValueTypedOrDefault<>(
               Module::kGRTCoreNamespace, Module::kCoreStateBasic, 0) < 0;
  };

  // Same reasoning as the terminal-state re-check below, applied to the bar
  // itself: SignalCoreInitProgress is edge-triggered too, so every report that
  // landed before this dialog existed was delivered to nobody. Without this
  // the bar reads 0% for the whole of a fast start, which is the case it was
  // least useful in already.
  {
    auto& progress = CoreInitProgress::GetInstance();
    apply_progress(progress.Percent(), progress.CurrentStep(),
                   progress.CurrentSubject());
  }

  if (core_reached_terminal_state()) {
    LOG_D()
        << "core reached terminal state before waiting; skipping event loop";
    close_dialog();
    return;
  }

  looper.exec();
}

}  // namespace

void PreInitGpgFrontendUI() {
  // These must be subscribed before the core can report anything: it reports
  // a bad environment once, while starting, so a handler installed later
  // never hears it at all. Each one is idempotent.
  InstallBadOpenPGPEnvHandler();
  InstallRestartHandler();
  InstallKeyDatabaseRefreshHandler();
  InstallPassphrasePromptHandler();
  InstallSmartCardPromptHandler();
  // Before any module can embed a view; the renderer lands once its engine
  // is ready, and HTML mail shows as source until then.
  RegisterPlatformHtmlViewRenderer();
  // Likewise for web editors: unavailable until the engine is ready.
  RegisterPlatformWebEditorEngine();
}

namespace {

#if !defined(Q_OS_MACOS) && !defined(Q_OS_WIN)
/// Whether the application palette is the dark one set below.
bool g_dark_palette_set = false;

/**
 * @brief Darkens the palette when the system asks for dark colours and the
 *        platform theme still hands out light ones.
 *
 * The Flatpak on GNOME reads the dark scheme from the portal, while its GTK
 * theme keeps the light Adwaita colours: the window stayed light under a dark
 * title bar. Safe to call again at any time.
 */
void FollowSystemColorScheme() {
  const bool want_dark =
      QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;

  if (want_dark && !IsDarkPalette(QApplication::palette())) {
    // Fusion's own palette follows the scheme, with disabled and bevel colours
    // to match. A style whose palette does not gets the fixed dark one.
    auto palette = QApplication::style()->standardPalette();
    if (!IsDarkPalette(palette)) palette = DarkFusionPalette();
    QApplication::setPalette(palette);
    g_dark_palette_set = true;
  } else if (!want_dark && g_dark_palette_set) {
    // An empty palette hands the colours back to the platform theme.
    QApplication::setPalette(QPalette());
    g_dark_palette_set = false;
  } else {
    return;
  }

  // Qt passes the application palette from parent to child only, and never
  // into a widget a style sheet applies to, whose palette() colours are also
  // fixed when it is polished: after a live switch the views and tool bars
  // kept the old colours. Every widget is told directly instead, parents
  // first, so one that takes colours from an ancestor gets the new ones, and
  // each one under a style sheet is polished again.
  QEvent change(QEvent::ApplicationPaletteChange);
  const auto refresh = [&change](QWidget* widget) {
    QCoreApplication::sendEvent(widget, &change);
    if (widget->testAttribute(Qt::WA_StyleSheet)) {
      widget->style()->unpolish(widget);
      widget->style()->polish(widget);
    }
  };
  for (auto* window : QApplication::topLevelWidgets()) {
    refresh(window);
    for (auto* widget : window->findChildren<QWidget*>()) refresh(widget);
  }
}
#endif

}  // namespace

void InitGpgFrontendUI(QApplication* app) {
  // init locale
  InitUITranslations();

  auto settings = GetSettings();
  // The style the user picked, if it is installed. Otherwise Fusion on macOS
  // and the platform's default style elsewhere. Either way the colours come
  // from the system palette.
  auto* style = QStyleFactory::create(SettingItems::kTheme.Read(settings));
#if defined(Q_OS_MACOS)
  if (style == nullptr) style = QStyleFactory::create("Fusion");
#endif
  if (style != nullptr) QApplication::setStyle(style);

#if !defined(Q_OS_MACOS) && !defined(Q_OS_WIN)
  // After the style, which brings its own palette. Again whenever the system
  // switches between light and dark, once Qt has finished its own theme update,
  // which is what sends the signal.
  FollowSystemColorScheme();
  QObject::connect(
      QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, qApp,
      [](Qt::ColorScheme) { FollowSystemColorScheme(); }, Qt::QueuedConnection);
#endif

  // init signal station
  UISignalStation::GetInstance();

  // application proxy configure
  const auto proxy = ApplicationProxyFromSettings(
      SettingItems::kProxyEnable.Read(settings),
      SettingItems::kProxyType.Read(settings),
      SettingItems::kProxyHost.Read(settings),
      SettingItems::kProxyPort.Read(settings),
      SettingItems::kProxyUsername.Read(settings), StoredProxyPassword());

  // An application proxy of type DefaultProxy is not the system's proxy: it
  // means "no application proxy", and every connection went direct while the
  // settings said otherwise.
  QNetworkProxyFactory::setUseSystemConfiguration(!proxy.has_value());
  if (proxy) QNetworkProxy::setApplicationProxy(*proxy);
}

namespace {

/// The encrypted settings object that holds the proxy password.
constexpr auto kProxyCredentialObject = "proxy_credential";
constexpr auto kProxyPasswordField = "password";

}  // namespace

auto StoredProxyPassword() -> QString {
  SettingsObject credential(kProxyCredentialObject);

  auto settings = GetSettings();
  const auto legacy = SettingItems::kProxyPassword.Read(settings);
  // Left in the file while the object cannot be written: removed now, it
  // would be gone from both.
  if (credential.LoadFailed()) return legacy;

  if (!legacy.isEmpty()) {
    if (!credential.contains(kProxyPasswordField)) {
      credential[kProxyPasswordField] = legacy;
    }
    settings.remove(SettingItems::kProxyPassword.key);
  }
  return credential.value(kProxyPasswordField).toString();
}

void StoreProxyPassword(const QString& password) {
  SettingsObject credential(kProxyCredentialObject);
  if (password.isEmpty()) {
    credential.remove(kProxyPasswordField);
  } else {
    credential[kProxyPasswordField] = password;
  }

  auto settings = GetSettings();
  if (!credential.LoadFailed()) {
    settings.remove(SettingItems::kProxyPassword.key);
  }
}

auto ApplicationProxyFromSettings(bool enabled, const QString& type,
                                  const QString& host, int port,
                                  const QString& username,
                                  const QString& password)
    -> std::optional<QNetworkProxy> {
  if (!enabled) return QNetworkProxy(QNetworkProxy::NoProxy);

  QNetworkProxy::ProxyType proxy_type = QNetworkProxy::NoProxy;
  if (type == "HTTP") {
    proxy_type = QNetworkProxy::HttpProxy;
  } else if (type == "Socks5") {
    proxy_type = QNetworkProxy::Socks5Proxy;
  } else {
    return std::nullopt;
  }

  QNetworkProxy proxy;
  proxy.setType(proxy_type);
  proxy.setHostName(host);
  proxy.setPort(static_cast<quint16>(port));
  if (!username.isEmpty()) proxy.setUser(username);
  if (!password.isEmpty()) proxy.setPassword(password);
  return proxy;
}

void SetStartupCancelHandler(std::function<void()> handler) {
  g_startup_cancel_handler = std::move(handler);
}

void WaitingAllInitializationFinished() {
  if (Module::RetrieveRTValueTypedOrDefault<>(Module::kGRTCoreNamespace,
                                              Module::kCoreStateAll, 0) == 0) {
    LOG_D() << "ui init is done, but core doesn't, going to wait for core...";
    WaitEnvCheckingProcess();
  }
  LOG_D() << "application fully initialized...";
}

auto RunGpgFrontendUI(QApplication* app) -> int {
  // A restart runs this again after an earlier run marked the loop ended:
  // without the reset every module's GUI request would be refused from then
  // on.
  UIModuleManager::MarkGuiLoopStarted();

  // However this returns, the GUI loop is over: a module thread still asking
  // the GUI for something is told so instead of waiting on it.
  const auto loop_ended =
      qScopeGuard([]() { UIModuleManager::MarkGuiLoopEnded(); });

  // A leave asked for before there was a loop to leave -- a retry after a
  // broken environment, a close, a termination request -- is acted on before
  // a main window comes up over it.
  if (const auto pending = PendingApplicationExit()) {
    ClearPendingApplicationExit();
    FLOG_D("leaving before the main window, code: %d", *pending);
    return *pending;
  }

  // create main window and show it
  auto main_window = QSharedPointer<GpgFrontend::UI::MainWindow>::create();
  main_window->setAttribute(Qt::WA_DeleteOnClose, false);

  LOG_D() << "main window start to initialize...";

  // init main window
  main_window->Init();

  // show main windows
  main_window->show();

  const auto code = QApplication::exec();
  // A passphrase copied for a while must not outlive the application.
  ExpireSensitiveCopy(true);
  // Acted on by returning it; the next round of the loop starts clean.
  ClearPendingApplicationExit();
  return code;
}

/**
 * @brief setup the locale and load the translations
 *
 */
void InitUITranslations() {
  // The same catalogs the phone application installs (gf_boot).
  InstallTranslations(QLocale());
}

void InitModulesTranslations() {
  // register module's translations
  UIModuleManager::GetInstance().RegisterAllModuleTranslators();
}

}  // namespace GpgFrontend::UI
