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

#pragma once

#include <gpgme.h>

#include "core/function/gpg/GpgErrorMap.h"
#include "core/model/GFBuffer.h"

namespace GpgFrontend {

/**
 * @brief Answers gpg's passphrase inquiries on one gpgme context from a
 * passphrase given up front, for as long as it lives.
 *
 * The context is switched to loopback so gpg asks us rather than the agent's
 * pinentry, and both the pinentry mode and the callback are put back when the
 * guard dies. The contexts handed out by GpgContext belong to the calling
 * thread, whose operations run one after another, so no other operation sees
 * the passphrase.
 */
class ScopedLoopbackPassphrase {
 public:
  ScopedLoopbackPassphrase(gpgme_ctx_t ctx, const GFBuffer& passphrase)
      : ctx_(ctx),
        passphrase_(passphrase),
        prev_mode_(gpgme_get_pinentry_mode(ctx)) {
    gpgme_get_passphrase_cb(ctx_, &prev_cb_, &prev_hook_);
    ok_ = CheckGpgError(gpgme_set_pinentry_mode(
              ctx_, GPGME_PINENTRY_MODE_LOOPBACK)) == GPG_ERR_NO_ERROR;
    if (ok_) gpgme_set_passphrase_cb(ctx_, &Answer, this);
  }

  ~ScopedLoopbackPassphrase() {
    gpgme_set_passphrase_cb(ctx_, prev_cb_, prev_hook_);
    gpgme_set_pinentry_mode(ctx_, prev_mode_);
  }

  ScopedLoopbackPassphrase(const ScopedLoopbackPassphrase&) = delete;
  auto operator=(const ScopedLoopbackPassphrase&)
      -> ScopedLoopbackPassphrase& = delete;

  [[nodiscard]] auto Ok() const -> bool { return ok_; }

 private:
  gpgme_ctx_t ctx_;
  const GFBuffer& passphrase_;
  gpgme_pinentry_mode_t prev_mode_;
  gpgme_passphrase_cb_t prev_cb_ = nullptr;
  void* prev_hook_ = nullptr;
  bool ok_ = false;

  static auto Answer(void* hook, const char* /*uid_hint*/,
                     const char* /*passphrase_info*/, int prev_was_bad, int fd)
      -> gpgme_error_t {
    // The passphrase is all we have; asking again would only loop.
    if (prev_was_bad != 0) return GPG_ERR_CANCELED;

    const auto& passphrase =
        static_cast<ScopedLoopbackPassphrase*>(hook)->passphrase_;
    if (gpgme_io_writen(fd, passphrase.Data(), passphrase.Size()) != 0 ||
        gpgme_io_writen(fd, "\n", 1) != 0) {
      return GPG_ERR_CANCELED;
    }
    return GPG_ERR_NO_ERROR;
  }
};

}  // namespace GpgFrontend
