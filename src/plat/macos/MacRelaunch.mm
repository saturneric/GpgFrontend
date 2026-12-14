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

#include "GpgFrontend.h"

#ifdef Q_OS_MACOS

#include <QString>
#include <QStringList>

// gf_ui's precompiled header is C++, which an Objective-C++ translation unit
// cannot consume, so this file is built with the PCH skipped -- and the PCH is
// what force-includes the generated export header everywhere else. Without it
// GF_UI_EXPORT would not be defined here and the definition below would keep
// the target's hidden default visibility, leaving the application unable to
// link against it. The interface's header is included by hand for the same
// reason, for LOG_W: the core's defines it only inside gf_core.
#include "GFCoreExport.h"
#include "GFUiExport.h"
#include "core/GpgFrontendCore.h"
#include "plat/common/PlatformRelaunch.h"
#include "ui/GpgFrontendUI.h"

#import <AppKit/AppKit.h>

namespace GpgFrontend::UI {

// NOLINTNEXTLINE
GF_UI_EXPORT bool RelaunchApplication(const QString& program,
                                      const QStringList& arguments) {
  Q_UNUSED(program)
  @autoreleasepool {
    NSURL* bundle_url = [[NSBundle mainBundle] bundleURL];
    if (bundle_url == nil) {
      LOG_W() << "failed to get main bundle url";
      return false;
    }

    NSWorkspaceOpenConfiguration* config =
        [NSWorkspaceOpenConfiguration configuration];

    config.activates = YES;

    if ([config respondsToSelector:@selector(setCreatesNewApplicationInstance:)]) {
      config.createsNewApplicationInstance = YES;
    }

    NSMutableArray<NSString*>* ns_args = [NSMutableArray array];

    for (const auto& arg : arguments) {
      [ns_args addObject:arg.toNSString()];
    }

    config.arguments = ns_args;

    // The launch completes on a queue of NSWorkspace's own, not this thread,
    // so it can be waited for here. The caller quits when this says yes, and
    // a yes given before the answer came would quit into nothing when the
    // launch fails.
    __block bool failed = false;
    dispatch_semaphore_t done = dispatch_semaphore_create(0);
    [[NSWorkspace sharedWorkspace]
        openApplicationAtURL:bundle_url
               configuration:config
           completionHandler:^(NSRunningApplication* app, NSError* error) {
             Q_UNUSED(app)
             if (error != nil) {
               LOG_W() << "failed to relaunch application:"
                          << QString::fromNSString([error localizedDescription]);
               failed = true;
             }
             dispatch_semaphore_signal(done);
           }];

    // Not heard back in time: the launch is still under way and may yet
    // succeed, so it counts as handed off rather than as a failure that
    // would keep this instance and then show a second one.
    const auto waited = dispatch_semaphore_wait(
        done, dispatch_time(DISPATCH_TIME_NOW, 15 * NSEC_PER_SEC));
    dispatch_release(done);
    if (waited != 0) {
      LOG_W() << "the relaunch was not confirmed in time";
      return true;
    }
    return !failed;
  }
}

} // namespace GpgFrontend::UI

#endif