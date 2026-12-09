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

#include "GFCoreExport.h"
#include "core/module/ModulePublisherKey.h"

namespace GpgFrontend::Module {

/**
 * @file ModuleExternalTrust.h
 * @brief The user's decisions about external modules, and nothing else.
 *
 * External modules cross a different boundary from the ones shipped inside
 * this application, and the difference is not a stricter check -- it is that
 * a person has to say yes. Discovery finds them; it never runs them.
 *
 * ```
 * Discovered -> Descriptor Verified -> Publisher Key Shown
 *            -> Publisher Key Trusted -> Module Enabled
 *            -> Strict Native Binding -> Loaded
 * ```
 *
 * Two decisions, kept apart on purpose:
 *
 *   trust a publisher key   "signatures by this key are worth considering"
 *   enable a module         "run this one"
 *
 * Neither implies the other. Trusting a key does not enable every module
 * signed by it, and enabling a module does not bypass key trust -- so a
 * single careless click cannot admit a set of modules the user never looked
 * at. The Host owns both; a module can influence neither.
 *
 * ## Publisher keys
 *
 * An external module is signed by its publisher's persistent Ed25519 key
 * (see ModulePublisherKey.h), never by a build key. The descriptor carries
 * that key so the Host can NAME the signer; carrying it grants nothing. This
 * store is the only place external trust comes from.
 *
 * Trust is specific to one exact key. A module re-signed under a different
 * key matches nothing here and returns to Pending. There is deliberately no
 * rotation, no succession and no catalog, and a publisher name or URL in a
 * manifest is never consulted.
 */

/// How this module stands with the user right now.
enum class ModuleAuthorizationState {
  kTRUSTED_AND_ENABLED,  ///< both decisions made; loading may proceed
  kPUBLISHER_UNTRUSTED,  ///< the publisher key has not been accepted
  kNOT_ENABLED,          ///< key accepted, but this module was not enabled
};

/// A publisher key the user has accepted, for listing and revocation.
struct GF_CORE_EXPORT ModuleTrustedPublisherKey {
  QByteArray publisher_key;  ///< the 32 raw bytes; canonical
  QString label;
  QString first_trusted;
};

/// Every publisher key the user has trusted.
auto GF_CORE_EXPORT ListTrustedModulePublisherKeys()
    -> QList<ModuleTrustedPublisherKey>;

/// Whether @p publisher_key is one of them.
auto GF_CORE_EXPORT IsModulePublisherKeyTrusted(const QByteArray& publisher_key)
    -> bool;

/// Record a decision to trust @p publisher_key. Enables nothing.
auto GF_CORE_EXPORT TrustModulePublisherKey(const QByteArray& publisher_key,
                                            const QString& label) -> bool;

/**
 * @brief Withdraw trust from @p publisher_key.
 *
 * Every module authorized under it returns to Pending, because an approval
 * granted on the strength of a key cannot outlive the decision it rested on.
 * The authorizations are left in place rather than deleted, so re-trusting
 * the key does not silently re-enable them: they are still gated on the key.
 */
auto GF_CORE_EXPORT RevokeModulePublisherKey(const QByteArray& publisher_key)
    -> bool;

/// Whether the user enabled @p module_id under exactly @p publisher_key.
auto GF_CORE_EXPORT IsExternalModuleEnabled(const QString& module_id,
                                            const QByteArray& publisher_key)
    -> bool;

/// Record the second decision. Does not trust the key. Enabling also clears
/// the recorded security epoch: the user accepts whatever release of the
/// module is installed now, an older one included.
auto GF_CORE_EXPORT SetExternalModuleEnabled(const QString& module_id,
                                             const QByteArray& publisher_key,
                                             bool enabled) -> bool;

/**
 * @brief The highest security epoch admitted for @p module_id under
 *        @p publisher_key; 0 when none was recorded.
 *
 * A descriptor whose `security_epoch` is lower is an older release that its
 * publisher superseded for a security reason. The loader holds it for the
 * user rather than loading it; enabling the module again accepts it.
 */
auto GF_CORE_EXPORT ExternalModuleSecurityEpoch(const QString& module_id,
                                                const QByteArray& publisher_key)
    -> int;

/**
 * @brief Raise the recorded security epoch to @p security_epoch.
 *
 * Only ever raises, and only for a module the user enabled under exactly this
 * key. Called by the loader once a module has passed every check.
 *
 * @return true when the record now holds at least @p security_epoch
 */
auto GF_CORE_EXPORT RaiseExternalModuleSecurityEpoch(
    const QString& module_id, const QByteArray& publisher_key,
    int security_epoch) -> bool;

/**
 * @brief Both decisions, as one answer.
 *
 * Order matters and is not arbitrary: the key is asked about first, so a
 * module whose key was never accepted reports that rather than "not enabled"
 * -- which would send the user to the wrong control.
 */
auto GF_CORE_EXPORT ExternalModuleAuthorization(const QString& module_id,
                                                const QByteArray& publisher_key)
    -> ModuleAuthorizationState;

/// For logs and reports.
auto GF_CORE_EXPORT
ModuleAuthorizationStateToString(ModuleAuthorizationState state) -> const char*;

/**
 * @brief Remove the module trust a profile package brought with it, once.
 *
 * A profile adopted from a package carries the writer's trusted publisher
 * keys and enabled modules in its sealed data objects. Those are decisions
 * made on somebody else's computer; this removes them on the first start
 * after adoption (ProfileMarker::reset_module_trust) and clears the flag.
 * Run before anything reads the trust store.
 *
 * @return true when nothing was pending or the trust store was emptied
 */
auto GF_CORE_EXPORT ForgetCarriedModuleTrust() -> bool;

}  // namespace GpgFrontend::Module
