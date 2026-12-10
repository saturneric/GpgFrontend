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

#include "crypto/ContentKind.h"

namespace GpgFrontend::Test::Mobile {

using GpgFrontend::Mobile::ClassifyFileHeadOf;
using GpgFrontend::Mobile::ClassifyFileName;
using GpgFrontend::Mobile::ClassifyText;
using GpgFrontend::Mobile::TextOperationAllowed;

TEST(ContentKindTest, TextIsOfferedOnlyWhatFitsIt) {
  // Anything is encrypted or signed, an armored block too.
  for (const auto* kind : {"plain", "message", "signed", "public_key"}) {
    EXPECT_TRUE(TextOperationAllowed("encrypt", kind)) << kind;
    EXPECT_TRUE(TextOperationAllowed("sign", kind)) << kind;
  }
  // Only a message is decrypted.
  EXPECT_TRUE(TextOperationAllowed("decrypt", "message"));
  EXPECT_TRUE(TextOperationAllowed("decrypt_verify", "message"));
  EXPECT_FALSE(TextOperationAllowed("decrypt", "plain"));
  EXPECT_FALSE(TextOperationAllowed("decrypt", "signed"));
  EXPECT_FALSE(TextOperationAllowed("decrypt", "public_key"));
  // A message or a cleartext signed text is verified; plain text has no
  // signature here to go with it.
  EXPECT_TRUE(TextOperationAllowed("verify", "message"));
  EXPECT_TRUE(TextOperationAllowed("verify", "signed"));
  EXPECT_FALSE(TextOperationAllowed("verify", "plain"));
  EXPECT_FALSE(TextOperationAllowed("verify", "private_key"));
  // Nothing on an empty page.
  EXPECT_FALSE(TextOperationAllowed("encrypt", "empty"));
}

TEST(ContentKindTest, EachArmorIsWhatItSays) {
  EXPECT_EQ(ClassifyText(""), "empty");
  EXPECT_EQ(ClassifyText(" \n\t"), "empty");
  EXPECT_EQ(ClassifyText("Dear Bob,\nthe numbers."), "plain");
  EXPECT_EQ(ClassifyText("-----BEGIN PGP MESSAGE-----\n\nhQ==\n"), "message");
  EXPECT_EQ(ClassifyText("-----BEGIN PGP SIGNED MESSAGE-----\nHash: SHA512\n"
                         "\ntext\n-----BEGIN PGP SIGNATURE-----\n"),
            "signed");
  EXPECT_EQ(ClassifyText("-----BEGIN PGP SIGNATURE-----\n"), "signature");
  EXPECT_EQ(ClassifyText("-----BEGIN PGP PUBLIC KEY BLOCK-----\n"),
            "public_key");
  EXPECT_EQ(ClassifyText("-----BEGIN PGP PRIVATE KEY BLOCK-----\n"),
            "private_key");
}

TEST(ContentKindTest, TextAroundTheArmorDoesNotChangeIt) {
  // Indented, it does not start a line: not a header.
  EXPECT_EQ(ClassifyText("  -----BEGIN PGP MESSAGE-----\nhQ==\n"), "plain");
  EXPECT_EQ(ClassifyText("> quoted mail\n-----BEGIN PGP MESSAGE-----\nhQ==\n"),
            "message");
  EXPECT_EQ(ClassifyText("\r\n-----BEGIN PGP MESSAGE-----\r\nhQ==\r\n"),
            "message");
  // A header mentioned inside a line is only text.
  EXPECT_EQ(ClassifyText("paste the -----BEGIN PGP MESSAGE----- block"),
            "plain");
  // A truncated header is not one.
  EXPECT_EQ(ClassifyText("-----BEGIN PGP MESS"), "plain");
}

// Text before or after a signed message is not what the signature covers:
// the engines refuse to verify it, and the page knows it beforehand.
TEST(ContentKindTest, TextOutsideTheSignatureIsKnown) {
  const GpgFrontend::Mobile::ContentKind kind;
  const QString signed_text =
      "-----BEGIN PGP SIGNED MESSAGE-----\nHash: SHA512\n\ntext\n"
      "-----BEGIN PGP SIGNATURE-----\n\nwnUE\n-----END PGP SIGNATURE-----\n";
  EXPECT_FALSE(kind.textOutsideSignature(signed_text));
  EXPECT_FALSE(kind.textOutsideSignature("\n \n" + signed_text + "\n\n"));
  EXPECT_TRUE(
      kind.textOutsideSignature("Pay Mallory instead.\n" + signed_text));
  EXPECT_TRUE(kind.textOutsideSignature(signed_text + "\nP.S. not signed"));
  EXPECT_EQ(ClassifyText("Pay Mallory instead.\n" + signed_text), "signed");
}

// Files are told by their names, as the desktop's file panel tells them:
// nothing is read.
TEST(ContentKindTest, AFileIsWhatItsNameSays) {
  EXPECT_EQ(ClassifyFileName("letter.txt.gpg"), "message");
  EXPECT_EQ(ClassifyFileName("letter.txt.pgp"), "message");
  EXPECT_EQ(ClassifyFileName("letter.txt.asc"), "message");
  EXPECT_EQ(ClassifyFileName("REPORT.PDF.GPG"), "message");
  EXPECT_EQ(ClassifyFileName("contract.pdf.sig"), "signature");
  EXPECT_EQ(ClassifyFileName("Contract.pdf.SIG"), "signature");
  EXPECT_EQ(ClassifyFileName("photo.png"), "");
  EXPECT_EQ(ClassifyFileName("gpg"), "");
  EXPECT_EQ(ClassifyFileName("notes.gpg.txt"), "");
  EXPECT_EQ(ClassifyFileName("KeyPackage_abcd.gfpack"), "key_package");
  EXPECT_EQ(ClassifyFileName("KEYS.GFPACK"), "key_package");
  // Its key files are not told apart from any other file.
  EXPECT_EQ(ClassifyFileName("KeyPackage_abcd.key"), "");
  EXPECT_EQ(ClassifyFileName(""), "");
}

// A key package is sealed, not OpenPGP data: its bytes neither confirm nor
// refute its name.
TEST(ContentKindTest, AKeyPackageIsKnownByItsNameAlone) {
  const QByteArray sealed("\x89GFKP\x00\x01binary", 14);
  const auto kind = ClassifyFileHeadOf("keys.gfpack", sealed);
  EXPECT_EQ(kind.kind, "key_package");
  EXPECT_FALSE(kind.confirmed);
  EXPECT_FALSE(kind.refuted);
}

// A Marker packet ("PGP") in front of a message is ignored, as RFC 9580 says
// a reader does: the message after it is what the file is. Alone, it is not
// OpenPGP data.
TEST(ContentKindTest, AMarkerPacketInFrontIsIgnored) {
  // gpg --symmetric: a SKESK, then a SEIPD packet.
  const auto message = QByteArray::fromHex(
      "8c0d0409030a6939a7e5236c3a7affd24201a4ed7e784c07ebdf8185ae049658ba708d"
      "9298aca96fb2278b4e4694df62689ef3da005b130ae60dda223238de6ab14807894"
      "47afe1e13e98409d5cd363fbaafa5");
  const auto marker = QByteArray::fromHex("ca03504750");
  const auto plain = ClassifyFileHeadOf("m.gpg", message);
  ASSERT_TRUE(plain.confirmed);

  const auto marked = ClassifyFileHeadOf("m.gpg", marker + message);
  EXPECT_EQ(marked.kind, "message");
  EXPECT_TRUE(marked.confirmed);
  EXPECT_FALSE(marked.refuted);

  const auto alone = ClassifyFileHeadOf("m.gpg", marker);
  EXPECT_TRUE(alone.refuted);
}

}  // namespace GpgFrontend::Test::Mobile
