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
#include "core/model/SettingsObject.h"
#include "ui/dialog/GeneralDialog.h"
#include "ui/function/WindowGeometry.h"
#include "ui/struct/settings_object/WindowStateSO.h"

namespace GpgFrontend::Test {

namespace {
const QRect kAvailable(0, 0, 1000, 800);  // 95% is 950 x 760
}

TEST(WindowGeometryTest, AFittingRectIsLeftAlone) {
  const QRect rect(100, 100, 400, 300);
  EXPECT_EQ(UI::ClampRectToAvailableGeometry(rect, kAvailable), rect);
}

TEST(WindowGeometryTest, OversizeIsClampedTo95Percent) {
  // Not 100%: a window filling the whole work area reads as broken rather
  // than as maximised, because none of its edges are visible.
  const auto out =
      UI::ClampRectToAvailableGeometry(QRect(0, 0, 5000, 5000), kAvailable);
  EXPECT_EQ(out.width(), 950);
  EXPECT_EQ(out.height(), 760);
}

TEST(WindowGeometryTest, ARectOffAnyEdgeIsMovedBackInside) {
  // The case that matters in practice: a geometry saved on a monitor that is
  // no longer attached restores wholly or partly off screen.
  for (const auto& rect :
       {QRect(-500, 100, 200, 200), QRect(100, -500, 200, 200),
        QRect(2000, 100, 200, 200), QRect(100, 2000, 200, 200)}) {
    const auto out = UI::ClampRectToAvailableGeometry(rect, kAvailable);
    EXPECT_TRUE(kAvailable.contains(out))
        << rect.x() << "," << rect.y() << " -> " << out.x() << "," << out.y();
    EXPECT_EQ(out.size(), rect.size());
  }
}

TEST(WindowGeometryTest, AnOffsetAvailableAreaIsHonoured) {
  // A second monitor does not start at the origin.
  const QRect available(1920, 0, 1000, 800);
  const auto out =
      UI::ClampRectToAvailableGeometry(QRect(0, 0, 200, 200), available);
  EXPECT_EQ(out.left(), 1920);
  EXPECT_TRUE(available.contains(out));
}

// Dialogs, wizards and main windows open in the same place.
TEST(WindowGeometryTest, AWindowOpensNudgedOverItsParent) {
  const QRect parent(100, 100, 600, 400);  // centre (399, 299)
  const auto out = UI::CenteredWindowRect(QSize(200, 100), parent, kAvailable);
  EXPECT_EQ(out.size(), QSize(200, 100));
  EXPECT_EQ(out.center(), parent.center() + QPoint(24, 24));
}

TEST(WindowGeometryTest, WithoutAParentAWindowOpensMidScreen) {
  const auto out = UI::CenteredWindowRect(QSize(200, 100), QRect(), kAvailable);
  EXPECT_EQ(out.center(), kAvailable.center());
  EXPECT_TRUE(UI::ParentWindowRect(nullptr).isNull());
}

TEST(WindowGeometryTest, ACentredWindowStaysOnScreen) {
  // A parent at the screen's edge: the nudge must not push it off.
  const QRect parent(800, 650, 200, 150);
  const auto out = UI::CenteredWindowRect(QSize(400, 300), parent, kAvailable);
  EXPECT_TRUE(kAvailable.contains(out));
  // Not laid out yet: no size is taken as a small one, never as none.
  EXPECT_EQ(UI::CenteredWindowRect(QSize(0, -1), {}, kAvailable).size(),
            QSize(100, 100));
}

TEST(WindowGeometryTest, ASavedSizeIsNeverBelowWhatTheContentsNeed) {
  // Saved by an older layout that needed less.
  const auto out = UI::RestoredWindowRect(QRect(100, 100, 300, 200),
                                          QSize(400, 150), kAvailable);
  EXPECT_EQ(out.topLeft(), QPoint(100, 100));
  EXPECT_EQ(out.size(), QSize(400, 200));
  // And never off screen.
  EXPECT_TRUE(kAvailable.contains(
      UI::RestoredWindowRect(QRect(5000, 100, 300, 200), QSize(), kAvailable)));
}

// GeneralDialog and GeneralWizard keep their geometry the same way.
TEST(WindowGeometryTest, ADialogsGeometryIsReadBackAsItWasKept) {
  const auto name = u"gtest_geometry_round_trip"_s;
  const QRect rect(130, 70, 610, 430);
  std::optional<QRect> back;
  std::optional<QRect> unnamed;
  std::optional<QRect> cleared;
  RunOnMainThread([&]() {
    UI::SaveDialogGeometry(name, rect);
    back = UI::LoadDialogGeometry(name);
    UI::SaveDialogGeometry({}, rect);
    unnamed = UI::LoadDialogGeometry({});
    SettingsObject(name + "_dialog_state").Store(QJsonObject{});
    cleared = UI::LoadDialogGeometry(name);
  });
  ASSERT_TRUE(back.has_value());
  EXPECT_EQ(*back, rect);
  EXPECT_FALSE(unnamed.has_value());
  EXPECT_FALSE(cleared.has_value());
}

TEST(WindowGeometryTest, AMaximizedWindowIsRememberedAsMaximized) {
  UI::WindowStateSO state;
  EXPECT_FALSE(state.maximized);
  state.maximized = true;
  state.width = 900;
  const UI::WindowStateSO back(state.Json());
  EXPECT_TRUE(back.maximized);
  EXPECT_EQ(back.width, 900);

  // Saved before the flag existed: not maximized.
  auto old = state.Json();
  old.remove("maximized");
  EXPECT_FALSE(UI::WindowStateSO(old).maximized);
}

namespace {

/// Shows a GeneralDialog, gives it @p rect, closes it with @p close and
/// returns what it saved.
auto SavedStateAfter(const QString& name, const QRect& rect,
                     const std::function<void(QDialog*)>& close)
    -> UI::WindowStateSO {
  RunOnMainThread([&]() {
    SettingsObject(name + "_dialog_state").Store(QJsonObject{});
    auto* dialog = new UI::GeneralDialog(name);
    dialog->show();
    dialog->setGeometry(rect);
    close(dialog);
    delete dialog;
  });
  UI::WindowStateSO state;
  RunOnMainThread([&]() {
    SettingsObject settings(name + "_dialog_state");
    state = UI::WindowStateSO(settings);
    settings.Store(QJsonObject{});
  });
  return state;
}

}  // namespace

TEST(WindowGeometryTest, ADialogClosedFromItsTitleBarRemembersItsRect) {
  const QRect rect(120, 90, 640, 480);
  const auto state = SavedStateAfter(u"gtest_geometry_close"_s, rect,
                                     [](QDialog* d) { d->close(); });
  EXPECT_TRUE(state.window_save);
  EXPECT_EQ(QSize(state.width, state.height), rect.size());
}

TEST(WindowGeometryTest, ADialogDismissedWithEscapeRemembersItsRect) {
  // Escape, Cancel and OK all end in done(). Since Qt 6.3 done() closes the
  // dialog but swallows the close event, so a save in closeEvent() alone
  // never sees any of them.
  const QRect rect(140, 110, 700, 520);
  const auto state = SavedStateAfter(u"gtest_geometry_reject"_s, rect,
                                     [](QDialog* d) { d->reject(); });
  EXPECT_TRUE(state.window_save);
  EXPECT_EQ(QSize(state.width, state.height), rect.size());
}

TEST(WindowGeometryTest, ADialogWithoutANameSavesNothing) {
  const auto state = SavedStateAfter(QString(), QRect(100, 80, 300, 200),
                                     [](QDialog* d) { d->reject(); });
  EXPECT_FALSE(state.window_save);
}

}  // namespace GpgFrontend::Test
