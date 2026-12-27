# GpgFrontend

![Languages][badge-languages]
![License][badge-license]
[![Codacy Badge][badge-codacy]][codacy]

A modern, cross-platform OpenPGP tool with a unique dual-engine core: switch
freely between the battle-tested **GnuPG** and a modern, memory-safe Rust
**rPGP** backend. It makes encryption, signing, and key management easier and
more trustworthy in everyday privacy workflows.

**Key Features**

These follow the main line of development. See [Editions and Builds][builds].

- Easy: Make strong keys, then encrypt and sign text, files and folders in a
  few clicks.
- Cross-platform: Runs on Windows, macOS, Linux and Android.
- Mailbox: Read, write and answer your [OpenPGP mail][email] in one place.
- Encrypted notes: Write rich notes that only the people you pick can open.
- Chat: Encrypt short messages for any chat app, as codes that don't look
  encrypted.
- Future-proof: Try OpenPGP v6 (RFC 9580) and [post-quantum OpenPGP][pqc]
  (RFC 9980).
- Dual-engine: Use GnuPG or the Rust rPGP engine, one per key database.
- Organized keys: Key groups for teams, coloured categories, and separate
  [key databases][key-db].
- Private: No accounts, telemetry or tracking. See the [Privacy
  Policy][privacy].
- Free: No paid version, no locked features, and no donations. See [Free of
  Charge, No Donations][free].
- gfpipe: A [command-line companion][gfpipe] that uses your GpgFrontend keys
  in git and scripts.
- [Profiles][profiles]: Travel bags for your keys and settings. Switch
  between them, or pack one up to take along.
- Portable: On Windows and Linux, run it from a USB drive and take your keys
  with you.
- Smart cards: Use a YubiKey, Nitrokey or other OpenPGP card, with GnuPG or
  the rPGP engine.

> If you like GpgFrontend, give it a ⭐ on GitHub. A star helps more people
> find the project.

## Table of Contents

- [GpgFrontend](#gpgfrontend)
  - [Table of Contents](#table-of-contents)
  - [User Manual](#user-manual)
  - [Download and Install](#download-and-install)
  - [Supported Languages](#supported-languages)
  - [Modules](#modules)
  - [Contributing \& Bug Reports](#contributing--bug-reports)
    - [For Developers](#for-developers)
  - [Project's Logo](#projects-logo)
  - [Mission and Origins](#mission-and-origins)
  - [Project Maintainer](#project-maintainer)
  - [LICENSES](#licenses)

## User Manual

For detailed instructions on installation, usage, and troubleshooting, please
refer to the [User Manual][manual]. The User Manual is the primary and most
up-to-date resource for all users who want to use GpgFrontend. It provides
guidance on basic concepts, common workflows, and recommended practices for
using GpgFrontend effectively.

Good places to start:

- [Getting Started][getting-started]: install GpgFrontend and open it for the
  first time.
- [FAQ][faq]: answers to common questions and to the messages you may see.
- [Release Notes][release-notes]: what changed in each version.

> The source code for the user manual is maintained in this
> [repository][manual-repo].

## Download and Install

Get the latest version for your system from the [Downloads page][downloads].
On Windows and Linux there is also a portable version, which keeps its
settings and keys in its own folder.

You can also install GpgFrontend from an app store or a package manager:

| System  | Where                                                  |
| ------- | ------------------------------------------------------ |
| Windows | [Microsoft Store][ms-store], [WinGet][winget]          |
| macOS   | [Homebrew Cask][homebrew], [Mac App Store (Lite)][mas] |
| Linux   | [Flathub][flathub]                                     |

GpgFrontend Lite on the Mac App Store uses only the rPGP engine. It has no
GnuPG and no smart cards. See [Editions and Builds][builds] for what differs
between builds.

GpgFrontend runs on recent 64-bit Windows, macOS, Linux and Android. See
[System Requirements][requirements] for the exact versions.

## Supported Languages

GpgFrontend is written in English, and [our community][translators] has
translated it into:

Français · 简体中文 · Deutsch · 繁體中文 · Italiano · Español · Русский · Polski ·
Türkçe

Found a mistake, or want a new language? [Join the translation
work][translate].

## Modules

Much of GpgFrontend comes as modules, such as the Mailbox, encrypted notes,
chat messages and key servers, so you only turn on what you need in the
[Module Controller][module-controller]. Some builds leave a few of them out
(see [Editions and Builds][builds-parts]).

To write your own module, read [Write Your Own Module][write-modules], then
start from the [Module Repository][modules-repo] and the [SDK
reference][sdk].

## Contributing & Bug Reports

Contributions, bug reports, and suggestions are welcome. You can [open an
issue][new-issue] or submit PRs if you prefer to use GitHub. For anonymous
users, Git patches can be delivered by
[mail](mailto:eric@bktus.com). If you don't have a GitHub account or prefer not
to register, you are welcome to communicate with me via email.

The [Contributing Guide][contribute] covers the whole path: set up, build,
test, and send your changes.

### For Developers

GpgFrontend looks simple on purpose, and keeping it simple is the hard part.
It has to get every corner of OpenPGP right, keep heavy work off the window
with careful threading, stay flexible enough for new engines and platforms,
and make every feature look and behave the same way. The complexity is there
so that users never have to see it.

The project grows by evolving its architecture, not by piling on features. A
new feature comes only when the design underneath can carry it. Every change
follows the same discipline: it has one clear goal, comes with its tests, is
built and tested automatically, and goes out in a nightly build first. A
version becomes stable only after its release candidates have been tried.

AI tools are welcome to make you faster, but do not let them make your
decisions, and do not send work you do not understand. Know what your change
does and why, and keep to the same discipline. See the [AI Policy][ai-policy].

## Project's Logo

<img width="256" height="256" src="https://img.bktus.com/hdCIHD6j.webp" alt="Logo"/>

## Mission and Origins

GpgFrontend inherits the codebase from the discontinued but easy-to-use
**[gpg4usb][gpg4usb]**. As described in my blog post _["The Past and Present
of GpgFrontend: My Journey with an Open-Source Encryption Tool"][blog]_, the
project began with a simple question:

> "What if everyone could have a small, reliable, and secure 'crypto machine'. A
> tool that makes encryption as tangible and trustworthy as turning a key in a
> lock?"

## Project Maintainer

[@Saturneric][maintainer]

You can refer to [HERE][contact] for my contact details.

## LICENSES

GpgFrontend itself is licensed under the [GPLv3][license].

[![FOSSA Status][badge-fossa]][fossa]

<!-- Links -->

[badge-languages]: https://img.shields.io/badge/languages-C%2B%2B%20%7C%20Rust-blue
[badge-license]: https://img.shields.io/badge/License-GPL--3.0-orange
[badge-codacy]: https://app.codacy.com/project/badge/Grade/d1750e052a85430a8f1f84e58a0fceda
[codacy]: https://www.codacy.com/gh/saturneric/GpgFrontend/dashboard?utm_source=github.com&utm_medium=referral&utm_content=saturneric/GpgFrontend&utm_campaign=Badge_Grade
[free]: https://www.gpgfrontend.bktus.com/appendix/free-no-donation/
[profiles]: https://www.gpgfrontend.bktus.com/advanced/profiles/
[key-db]: https://www.gpgfrontend.bktus.com/advanced/key-database/
[email]: https://www.gpgfrontend.bktus.com/email/overview/
[pqc]: https://www.gpgfrontend.bktus.com/guides/post-quantum/
[privacy]: PrivacyPolicy.md
[manual]: https://www.gpgfrontend.bktus.com/overview/glance/
[getting-started]: https://www.gpgfrontend.bktus.com/overview/getting-started/
[faq]: https://www.gpgfrontend.bktus.com/overview/faq/
[release-notes]: https://www.gpgfrontend.bktus.com/overview/release-notes/
[manual-repo]: https://github.com/saturneric/GpgFrontend-Manual.git
[downloads]: https://www.gpgfrontend.bktus.com/overview/downloads/
[ms-store]: https://apps.microsoft.com/detail/9nh716mqk2b5?referrer=appbadge&mode=direct
[winget]: https://winstall.app/apps/Saturneric.GpgFrontend
[homebrew]: https://formulae.brew.sh/cask/gpgfrontend
[mas]: https://apps.apple.com/app/gpgfrontend-lite/id6763597446
[flathub]: https://flathub.org/apps/com.bktus.gpgfrontend
[builds]: https://www.gpgfrontend.bktus.com/appendix/builds/
[builds-parts]: https://www.gpgfrontend.bktus.com/appendix/builds/#engines-and-built-in-parts
[requirements]: https://www.gpgfrontend.bktus.com/appendix/system-requirement/
[translators]: TRANSLATORS
[translate]: https://www.gpgfrontend.bktus.com/appendix/translate-interface/
[module-controller]: https://www.gpgfrontend.bktus.com/advanced/module-controller/
[write-modules]: https://www.gpgfrontend.bktus.com/advanced/write-modules/
[modules-repo]: https://github.com/saturneric/GpgFrontend-Modules.git
[sdk]: src/sdk/README.md
[gfpipe]: https://github.com/saturneric/gfpipe
[new-issue]: https://github.com/saturneric/GpgFrontend/issues/new
[contribute]: https://www.gpgfrontend.bktus.com/appendix/contribute/
[ai-policy]: https://www.gpgfrontend.bktus.com/appendix/ai-policy/
[gpg4usb]: https://git.bktus.com/gpgfrontend/gpg4usb/
[blog]: https://blog.bktus.com/en/archives/u8hywl/
[maintainer]: https://github.com/saturneric
[contact]: https://www.gpgfrontend.bktus.com/overview/contact/
[license]: COPYING
[badge-fossa]: https://app.fossa.com/api/projects/git%2Bgithub.com%2Fsaturneric%2FGpgFrontend.svg?type=large
[fossa]: https://app.fossa.com/projects/git%2Bgithub.com%2Fsaturneric%2FGpgFrontend?ref=badge_large
