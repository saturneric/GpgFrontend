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

#include "shot/battle/prim/KeyGen.h"

#include <QCheckBox>
#include <QComboBox>
#include <QPointer>
#include <QWizard>

#include "shot/battle/prim/Battle.h"
#include "shot/battle/prim/Ui.h"

namespace GpgFrontend::Screenshot::Prim {

namespace {

constexpr auto kWizardClass = "GpgFrontend::UI::KeyGenerateWizard";

/// The wizard's page shown now, by its title.
auto PageTitle(QWizard* wizard) -> QString {
  auto* page = wizard->currentPage();
  return page != nullptr ? page->title() : QString();
}

/// Continue to the next page: it shows a page titled @p title.
auto Continue(BattleContext& ctx, QWizard* wizard, const QString& title)
    -> bool {
  auto* next = wizard->button(QWizard::NextButton);
  return Click(ctx, next, u"continue-to:"_s + title) &&
         WaitFor(
             ctx, [&]() { return PageTitle(wizard).contains(title); },
             u"page:"_s + title, [&]() { return PageTitle(wizard); });
}

}  // namespace

auto GenerateKey(Battle& b, const KeyGenSpec& spec) -> bool {
  auto& ctx = b.Ctx();
  auto* opened = Opens(
      ctx,
      [&]() {
        Trigger(ctx, b.Action(u"generate_key_pair"_s), u"new-keypair"_s);
      },
      kWizardClass, u"key-wizard-shown"_s);
  const QPointer<QWizard> wizard = qobject_cast<QWizard*>(opened);
  if (!Expect(ctx, wizard != nullptr, u"key-wizard"_s)) return false;

  Tick(ctx, Find<QAbstractButton>(wizard, By::Name(u"expertSwitch"_s)),
       spec.expert, u"expert-mode"_s);
  Type(ctx, Find<QLineEdit>(wizard, By::Name(u"nameEdit"_s)), spec.name,
       u"name"_s);
  Type(ctx, Find<QLineEdit>(wizard, By::Name(u"emailEdit"_s)), spec.email,
       u"email"_s);

  if (spec.expert) {
    Continue(ctx, wizard, u"Key Details"_s);
    if (spec.version != 0) {
      QComboBox* format = nullptr;
      for (auto* combo : wizard->findChildren<QComboBox*>()) {
        if (combo->findData(spec.version) >= 0 &&
            combo->findText(u"v4"_s, Qt::MatchStartsWith) >= 0) {
          format = combo;
        }
      }
      if (!Expect(ctx, format != nullptr && format->isVisible(),
                  u"key-format-offered"_s)) {
        return false;
      }
      format->setCurrentIndex(format->findData(spec.version));
    }
  } else {
    Continue(ctx, wizard, u"Key Type"_s);
  }

  Continue(ctx, wizard, u"Protection"_s);
  Tick(ctx,
       Find<QCheckBox>(wizard, By::Text(u"Protect the secret key with a "
                                        u"passphrase"_s)),
       !spec.passphrase.isEmpty(), u"protect-with-passphrase"_s);
  Continue(ctx, wizard, u"Review"_s);

  if (!spec.passphrase.isEmpty()) {
    b.Answer(u"new-key-passphrase"_s, {spec.passphrase});
  }
  const auto report = OnDone(ctx, u"key-generated"_s, u"was generated"_s);
  if (!Click(ctx, wizard->button(QWizard::FinishButton), u"generate"_s) ||
      !Came(ctx, report, u"key-generated-reported"_s)) {
    return false;
  }
  Expect(ctx, report->contains(spec.email), u"report-names-the-key"_s,
         report->left(160));
  if (!b.Listed(spec.email, u"generated-key-listed"_s)) return false;

  b.Expect(b.TypeOf(spec.email).contains(u"sec"_s), u"secret-part-held"_s,
           b.TypeOf(spec.email));
  b.Expect(b.CanSignAndEncrypt(spec.email), u"signs-and-encrypts"_s);
  if (spec.version != 0) {
    b.Expect(b.KeyVersionOf(spec.email) == spec.version, u"key-version"_s,
             QString::number(b.KeyVersionOf(spec.email)));
  }
  return b.Ok();
}

}  // namespace GpgFrontend::Screenshot::Prim
