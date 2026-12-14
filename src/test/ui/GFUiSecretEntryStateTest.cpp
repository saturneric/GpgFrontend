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

#include "GpgFrontendTest.h"
#include "shell/rules/PassphraseEntryRules.h"
#include "ui/widgets/SecretEntryPanel.h"

namespace GpgFrontend::Test {

// Clearing a secret field zeroes the field's own copy of the text, not only a
// copy of it: the field lets go first, so the wipe lands where it lay.
TEST(SecretEntryStateTest, ScrubbingAFieldZeroesItsOwnBuffer) {
  RunOnMainThread(
      [] {
        for (const auto mode : {QLineEdit::Password, QLineEdit::Normal}) {
          QLineEdit edit;
          edit.setEchoMode(mode);
          // Built at run time, as typed text is: a literal is static data,
          // which no wipe can (or should) write to.
          edit.setText(QString(u"correct horse "_s) + u"battery staple"_s);
          int changes = 0;
          QObject::connect(&edit, &QLineEdit::textChanged,
                           [&changes]() { ++changes; });

          EXPECT_TRUE(UI::SecretEntryPanel::ScrubField(&edit))
              << "echo mode " << mode;
          EXPECT_TRUE(edit.text().isEmpty());
          EXPECT_FALSE(edit.isUndoAvailable());
          EXPECT_EQ(changes, 0) << "silent";
        }
      });
}

// The passphrase dialog and the secret panels grade a passphrase alike.
TEST(SecretEntryStateTest, EveryPromptGradesAPassphraseAlike) {
  RunOnMainThread([] {
    QProgressBar bar;
    QLabel label;
    const auto text = QString(u"correct horse "_s) + u"battery staple"_s;
    UI::SecretEntryPanel::ShowStrength(&bar, &label, text, false);
    const auto strength = Shell::CalculatePassphraseStrength(text);
    EXPECT_EQ(bar.value(), strength);
    EXPECT_EQ(label.text(), Shell::PassphraseStrengthDescription(strength));
    // Coloured through the palette, never a sheet of the label's own.
    EXPECT_TRUE(label.styleSheet().isEmpty());

    // Nothing typed: quiet where asked, graded where not.
    UI::SecretEntryPanel::ShowStrength(&bar, &label, {}, true);
    EXPECT_EQ(bar.value(), 0);
    EXPECT_TRUE(label.text().isEmpty());
    UI::SecretEntryPanel::ShowStrength(&bar, &label, {}, false);
    EXPECT_FALSE(label.text().isEmpty());
  });
}

}  // namespace GpgFrontend::Test
