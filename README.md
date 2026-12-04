# GpgFrontend

![Languages][badge-languages]
![License][badge-license]
[![Codacy Badge][badge-codacy]][codacy]

A modern, cross-platform OpenPGP tool with a unique dual-engine core: switch
freely between the battle-tested **GnuPG** and a modern, memory-safe Rust
**rPGP** backend. It makes encryption, signing, and key management easier and
more trustworthy in everyday privacy workflows.

**Key Features**

- Easy: Encrypt and sign your texts, files and more in just a few clicks.
- Cross-platform: Native support for Windows, macOS and Linux.
- Portable: On Windows and Linux, run it from a USB drive and carry your keys
  with you.
- Profiles: Keep separate sets of keys and settings, switch between them, and
  carry one in a single passphrase-protected file.
- Key databases: Keep keys apart, such as work and personal keys, each in its
  own key database.
- Email: Write, sign, encrypt and send email, and read it from your mail
  server.
- Dual-engine: Use the mature GnuPG or the Rust rPGP engine. Each key database
  uses one of them.
- Future-proof: Explore OpenPGP v6 (RFC 9580) and post-quantum OpenPGP (RFC
  9980).
- Smart cards: Use an OpenPGP smart card such as a YubiKey or Nitrokey, with
  GnuPG in the official downloads.
- Memory-safe: Sensitive data is guarded in secure memory while in use.
- Privacy-focused: Everything runs locally, with no accounts, telemetry or
  tracking. The app only goes online for features you use, such as key
  servers, email or the update check.
- Free: No paid version, no locked features, and no donations. See [Free of
  Charge, No Donations][free].

> If you like GpgFrontend, give it a ⭐ on GitHub. A star helps more people
> find the project.

## Table of Contents

- [GpgFrontend](#gpgfrontend)
  - [Table of Contents](#table-of-contents)
  - [User Manual](#user-manual)
  - [Download and Install](#download-and-install)
  - [Release Channels](#release-channels)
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

See [Editions and Builds][builds] for what differs between builds.

GpgFrontend runs on 64-bit Windows 10 (version 1809) or later, macOS 15 or
later, and Linux (x86_64 with glibc 2.35 or newer, such as Ubuntu 22.04; arm64
on Ubuntu 24.04 or later). See [System Requirements][requirements].

## Release Channels

- **v2.2.x (Stable, recommended):** The current stable series and the
  recommended choice for daily use. It introduces the dual-engine core, adding
  the Rust **rPGP** engine for OpenPGP v6 (RFC 9580) and post-quantum
  OpenPGP (RFC 9980) alongside **GnuPG**, which remains the default and most
  interoperable engine. rPGP-related features continue to evolve over time.

- **v2.1.x (Legacy):** The previous GnuPG-only stable series. It remains in
  maintenance mode, focusing on bug fixes and security updates, with no new
  major features or breaking changes planned. Choose this if you need a pure
  GnuPG build or are not ready to adopt the multi-engine 2.2 line.

## Supported Languages

GpgFrontend currently supports an array of languages including:

- English
- Chinese (Simplified/Traditional)
- French
- German
- Italian
- Spanish
- Russian
- Polish
- Turkish

And these translations are contributed by our community: [SHOW][translators]

If you find an error in any of the translations or need to add a new one, we
welcome you to [join our translation work][translate].

## Modules

GpgFrontend can be extended with modules, so you only enable the features you
need. These come with GpgFrontend:

- **Email**: write, read and protect email.
- **KeyServerSync**: find, publish and refresh keys on key servers.
- **InstantMessaging**: short encrypted messages for chat apps.
- **PGPInspect**: show what is inside OpenPGP data.
- **VersionChecking**: check for a newer GpgFrontend.
- **GatherGnupgInfo**: show details about your GnuPG installation.

Turn them on or off in the [Module Controller][module-controller]. Some builds
leave a few of them out (see [Editions and Builds][builds-parts]).

Modules ship as signed packages and are verified before they load. A module can
only use the features it declares, and third-party modules run only after you
approve their publisher. Modules can add their own menus, tabs, views and
settings pages.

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

You may use AI tools, but you must understand every line you send, and you
must have built and run it yourself. See the [AI Policy][ai-policy].

### For Developers

Although GpgFrontend's UI looks simple, its architecture is not trivial,
especially for developers unfamiliar with C++, Qt, asynchronous workflows, and
multithreading. An [AI-assisted Wiki][deepwiki] built from the source code can
help you find your way around, but it may be wrong in details. Use it together
with the source code, not instead of it.

For setting up the development environment, please refer to [Set Up Your
Environment][setup-env] in the Contributing Guide.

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
[new-issue]: https://github.com/saturneric/GpgFrontend/issues/new
[contribute]: https://www.gpgfrontend.bktus.com/appendix/contribute/
[ai-policy]: https://www.gpgfrontend.bktus.com/appendix/ai-policy/
[deepwiki]: https://deepwiki.com/saturneric/GpgFrontend
[setup-env]: https://www.gpgfrontend.bktus.com/appendix/contribute/#set-up-your-environment
[gpg4usb]: https://git.bktus.com/gpgfrontend/gpg4usb/
[blog]: https://blog.bktus.com/en/archives/u8hywl/
[maintainer]: https://github.com/saturneric
[contact]: https://www.gpgfrontend.bktus.com/overview/contact/
[license]: COPYING
[badge-fossa]: https://app.fossa.com/api/projects/git%2Bgithub.com%2Fsaturneric%2FGpgFrontend.svg?type=large
[fossa]: https://app.fossa.com/projects/git%2Bgithub.com%2Fsaturneric%2FGpgFrontend?ref=badge_large
