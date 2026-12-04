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

// The certificate verifier the Host answers modules with (GFSDKTls.h).
//
// Everywhere: a certificate no authority vouches for, and malformed input,
// never come back trusted. On Linux and FreeBSD, where the check runs on
// Qt's TLS backend, a fixed test PKI made the only trusted root shows what a
// chain must get right: every signature, the dates, the purpose, and the
// name by RFC 6125. On Windows and macOS those checks are the system's own.

#include <gtest/gtest.h>

#include <QSslCertificate>
#include <QSslConfiguration>

#include "GpgFrontendTest.h"
#include "platform/common/PlatformTlsTrust.h"

namespace GpgFrontend::Test {

namespace {

/// Self-signed, EC P-256, for DNS:gpgfrontend.invalid, valid until 2126.
/// No system trusts it.
auto SelfSignedDer() -> QByteArray {
  return QByteArray::fromBase64(
      "MIIBszCCAVmgAwIBAgIUKA66Y0h/GRk+2k3yZrbs3P2C4iswCgYIKoZIzj0EAwIwHjEcMBoG"
      "A1UEAwwTZ3BnZnJvbnRlbmQuaW52YWxpZDAgFw0yNjEyMDMxNjQ3NDdaGA8yMTI2MTEwOTE2"
      "NDc0N1owHjEcMBoGA1UEAwwTZ3BnZnJvbnRlbmQuaW52YWxpZDBZMBMGByqGSM49AgEGCCqG"
      "SM49AwEHA0IABNup03U94Q0wMaX7QnOtnTMVXvS+9t1ksvyq07xCXhW5j2oerR4nl3DbtK78"
      "jvHmZxSx4lSG1v/KxXhspweNitqjczBxMB0GA1UdDgQWBBRKOeb1Y5kUFWvm1zhHvI0Hwdjt"
      "LTAfBgNVHSMEGDAWgBRKOeb1Y5kUFWvm1zhHvI0HwdjtLTAPBgNVHRMBAf8EBTADAQH/MB4G"
      "A1UdEQQXMBWCE2dwZ2Zyb250ZW5kLmludmFsaWQwCgYIKoZIzj0EAwIDSAAwRQIhAOYbcOon"
      "0deXYoDLRPeggCVEr8IVYEE84kEtctIummuFAiA22JMsHh8Vsf+kGlQXtOTOg2omOjMti+8p"
      "6BsAAVkONA==");
}

constexpr auto kHost = "gpgfrontend.invalid";

/// What every refusal of a stranger must be. Never "trusted".
auto Refused() -> PlatformTlsVerdict {
#ifdef Q_OS_ANDROID
  return PlatformTlsVerdict::kUnavailable;
#else
  return PlatformTlsVerdict::kNotTrusted;
#endif
}

}  // namespace

TEST(PlatformTlsTrustTest, ASelfSignedCertificateIsNotTrusted) {
  EXPECT_EQ(VerifyServerChainWithPlatform({SelfSignedDer()}, kHost), Refused());
}

TEST(PlatformTlsTrustTest, AnEmptyChainIsNotTrusted) {
  EXPECT_EQ(VerifyServerChainWithPlatform({}, kHost), Refused());
}

TEST(PlatformTlsTrustTest, AnEmptyHostIsNotTrusted) {
  // An empty reference identity would switch the name check off.
  EXPECT_EQ(VerifyServerChainWithPlatform({SelfSignedDer()}, {}), Refused());
}

TEST(PlatformTlsTrustTest, GarbageIsNotTrusted) {
  EXPECT_EQ(
      VerifyServerChainWithPlatform({QByteArray("not a certificate")}, kHost),
      Refused());
  // A broken hint after the leaf is skipped, and changes nothing.
  EXPECT_EQ(VerifyServerChainWithPlatform(
                {SelfSignedDer(), QByteArray("\x30\x03\x02\x01", 4)}, kHost),
            Refused());
}

#if (defined(Q_OS_LINUX) || defined(Q_OS_FREEBSD)) && !defined(Q_OS_ANDROID)

namespace {

/// "GpgFrontend Test Root", self-signed.
constexpr auto kRoot = R"(
-----BEGIN CERTIFICATE-----
MIIBcjCCARmgAwIBAgIBATAKBggqhkjOPQQDAjAgMR4wHAYDVQQDDBVHcGdGcm9u
dGVuZCBUZXN0IFJvb3QwIBcNMjYwMTAxMDAwMDAwWhgPMjEyNTEyMzEwMDAwMDBa
MCAxHjAcBgNVBAMMFUdwZ0Zyb250ZW5kIFRlc3QgUm9vdDBZMBMGByqGSM49AgEG
CCqGSM49AwEHA0IABFw6Thosd/wAyjxK8PwM22ImShtJjJW0MOjE2JimMY5e9RdL
umXXIi0NPj6rvpKKGD+yZfcLwIXNUcdqsXlmo6mjQjBAMA8GA1UdEwEB/wQFMAMB
Af8wDgYDVR0PAQH/BAQDAgEGMB0GA1UdDgQWBBSmjeck1BxyizqaRSZGkdPYm/sG
WTAKBggqhkjOPQQDAgNHADBEAiB0KpUW5Jtx7nVmX0qlQvM13ExXvIgtSzarNIGw
7l8APAIgZ3M29KOJFRM/qEuYjx03BLKYyXn5z1i6XSryfpShLz0=
-----END CERTIFICATE-----
)";

/// "GpgFrontend Test Intermediate", issued by kRoot.
constexpr auto kIntermediate = R"(
-----BEGIN CERTIFICATE-----
MIIBmzCCAUKgAwIBAgIBAjAKBggqhkjOPQQDAjAgMR4wHAYDVQQDDBVHcGdGcm9u
dGVuZCBUZXN0IFJvb3QwIBcNMjYwMTAxMDAwMDAwWhgPMjEyNTEyMzEwMDAwMDBa
MCgxJjAkBgNVBAMMHUdwZ0Zyb250ZW5kIFRlc3QgSW50ZXJtZWRpYXRlMFkwEwYH
KoZIzj0CAQYIKoZIzj0DAQcDQgAEwnO+xX0/IY6NRsGNU8v2FSdgPyL1E8wf20BM
+S6O7y0fn6nfsULkTxSOP/iNb/yhv8aKg6iPviX6aAPiMl8LMaNjMGEwDwYDVR0T
AQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMCAQYwHQYDVR0OBBYEFAzFgIOJAtgQT45+
kuaxid/x62+dMB8GA1UdIwQYMBaAFKaN5yTUHHKLOppFJkaR09ib+wZZMAoGCCqG
SM49BAMCA0cAMEQCICvE0NXLVjpU8Tcw6ZaR0lNwbI5m37FRRLF6+0nV0/7AAiAZ
yUnDfDy4dbaJr7PaXVUwaabJbcjcJu7Cf1P7OdQTYQ==
-----END CERTIFICATE-----
)";

/// kIntermediate's name and key, but signed by a stranger calling
/// itself "GpgFrontend Test Root".
constexpr auto kFakeIntermediate = R"(
-----BEGIN CERTIFICATE-----
MIIBmzCCAUKgAwIBAgIBBDAKBggqhkjOPQQDAjAgMR4wHAYDVQQDDBVHcGdGcm9u
dGVuZCBUZXN0IFJvb3QwIBcNMjYwMTAxMDAwMDAwWhgPMjEyNTEyMzEwMDAwMDBa
MCgxJjAkBgNVBAMMHUdwZ0Zyb250ZW5kIFRlc3QgSW50ZXJtZWRpYXRlMFkwEwYH
KoZIzj0CAQYIKoZIzj0DAQcDQgAEwnO+xX0/IY6NRsGNU8v2FSdgPyL1E8wf20BM
+S6O7y0fn6nfsULkTxSOP/iNb/yhv8aKg6iPviX6aAPiMl8LMaNjMGEwDwYDVR0T
AQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMCAQYwHQYDVR0OBBYEFAzFgIOJAtgQT45+
kuaxid/x62+dMB8GA1UdIwQYMBaAFFSQg9BsUdFL8Njn0ZBdYEpVgd9eMAoGCCqG
SM49BAMCA0cAMEQCIC2x5MMgjfZcfJn4Q4H8m+XavgilGrt8Ktyuiz0qVky9AiA3
H8C/8MCfo0h03AQ2+H+fT22VniqVBuRJ8BBylzmUPg==
-----END CERTIFICATE-----
)";

/// CN=mail.test; SAN DNS:mail.test, IP:127.0.0.1; serverAuth; by
/// kIntermediate.
constexpr auto kGood = R"(
-----BEGIN CERTIFICATE-----
MIIBqzCCAVGgAwIBAgIBCzAKBggqhkjOPQQDAjAoMSYwJAYDVQQDDB1HcGdGcm9u
dGVuZCBUZXN0IEludGVybWVkaWF0ZTAgFw0yNjAxMDEwMDAwMDBaGA8yMTI1MTIz
MTAwMDAwMFowFDESMBAGA1UEAwwJbWFpbC50ZXN0MFkwEwYHKoZIzj0CAQYIKoZI
zj0DAQcDQgAE2U9FAeUjpEGgVDf1kiMcNCUFWlzY4oTwfjtjmpx1Sol6ExMh8Ero
4T4uL1ZHA8DCtoD35vUNlLPTsZ/LK9BIZqN+MHwwCQYDVR0TBAIwADAaBgNVHREE
EzARggltYWlsLnRlc3SHBH8AAAEwEwYDVR0lBAwwCgYIKwYBBQUHAwEwHQYDVR0O
BBYEFArCp10LBbu0A+uzic9i5gE/U1oIMB8GA1UdIwQYMBaAFAzFgIOJAtgQT45+
kuaxid/x62+dMAoGCCqGSM49BAMCA0gAMEUCIQCBDNTBcSHQTVK9ZNoqi+O/eYsF
+n1uHzZyJNI+jkAVsgIgfRqKqx3d6aMGRN0YjLT2sZ/mwmXEE6TYUE585M6IWQE=
-----END CERTIFICATE-----
)";

/// SAN DNS:*.mail.test; serverAuth; by kIntermediate.
constexpr auto kWildcard = R"(
-----BEGIN CERTIFICATE-----
MIIBqTCCAU+gAwIBAgIBDDAKBggqhkjOPQQDAjAoMSYwJAYDVQQDDB1HcGdGcm9u
dGVuZCBUZXN0IEludGVybWVkaWF0ZTAgFw0yNjAxMDEwMDAwMDBaGA8yMTI1MTIz
MTAwMDAwMFowFjEUMBIGA1UEAwwLKi5tYWlsLnRlc3QwWTATBgcqhkjOPQIBBggq
hkjOPQMBBwNCAATZT0UB5SOkQaBUN/WSIxw0JQVaXNjihPB+O2OanHVKiXoTEyHw
SujhPi4vVkcDwMK2gPfm9Q2Us9Oxn8sr0Ehmo3oweDAJBgNVHRMEAjAAMBYGA1Ud
EQQPMA2CCyoubWFpbC50ZXN0MBMGA1UdJQQMMAoGCCsGAQUFBwMBMB0GA1UdDgQW
BBQKwqddCwW7tAPrs4nPYuYBP1NaCDAfBgNVHSMEGDAWgBQMxYCDiQLYEE+OfpLm
sYnf8etvnTAKBggqhkjOPQQDAgNIADBFAiB8IuijUx3GSLi0E/59qoJTkgLs02KH
2Sp/25y2m0+krAIhAJLGi4KdywiFbYQ/nFfNBrmxLgwJzFI6mAOXrYTpUf+4
-----END CERTIFICATE-----
)";

/// SAN DNS:mail.example.org; serverAuth; by kIntermediate.
constexpr auto kOtherHost = R"(
-----BEGIN CERTIFICATE-----
MIIBszCCAVmgAwIBAgIBDTAKBggqhkjOPQQDAjAoMSYwJAYDVQQDDB1HcGdGcm9u
dGVuZCBUZXN0IEludGVybWVkaWF0ZTAgFw0yNjAxMDEwMDAwMDBaGA8yMTI1MTIz
MTAwMDAwMFowGzEZMBcGA1UEAwwQbWFpbC5leGFtcGxlLm9yZzBZMBMGByqGSM49
AgEGCCqGSM49AwEHA0IABNlPRQHlI6RBoFQ39ZIjHDQlBVpc2OKE8H47Y5qcdUqJ
ehMTIfBK6OE+Li9WRwPAwraA9+b1DZSz07GfyyvQSGajfzB9MAkGA1UdEwQCMAAw
GwYDVR0RBBQwEoIQbWFpbC5leGFtcGxlLm9yZzATBgNVHSUEDDAKBggrBgEFBQcD
ATAdBgNVHQ4EFgQUCsKnXQsFu7QD67OJz2LmAT9TWggwHwYDVR0jBBgwFoAUDMWA
g4kC2BBPjn6S5rGJ3/Hrb50wCgYIKoZIzj0EAwIDSAAwRQIhANr3WZ6eiaoNu1Zl
TQr+7Of09Se6RHGhPC0aTcaYXv2AAiAJl5GExAKMC2waHCp9j0irfNhHvfOOCcoG
bnM0+kM0FA==
-----END CERTIFICATE-----
)";

/// SAN DNS:xmail.test; serverAuth; by kIntermediate.
constexpr auto kLookAlike = R"(
-----BEGIN CERTIFICATE-----
MIIBpzCCAU2gAwIBAgIBDjAKBggqhkjOPQQDAjAoMSYwJAYDVQQDDB1HcGdGcm9u
dGVuZCBUZXN0IEludGVybWVkaWF0ZTAgFw0yNjAxMDEwMDAwMDBaGA8yMTI1MTIz
MTAwMDAwMFowFTETMBEGA1UEAwwKeG1haWwudGVzdDBZMBMGByqGSM49AgEGCCqG
SM49AwEHA0IABNlPRQHlI6RBoFQ39ZIjHDQlBVpc2OKE8H47Y5qcdUqJehMTIfBK
6OE+Li9WRwPAwraA9+b1DZSz07GfyyvQSGajeTB3MAkGA1UdEwQCMAAwFQYDVR0R
BA4wDIIKeG1haWwudGVzdDATBgNVHSUEDDAKBggrBgEFBQcDATAdBgNVHQ4EFgQU
CsKnXQsFu7QD67OJz2LmAT9TWggwHwYDVR0jBBgwFoAUDMWAg4kC2BBPjn6S5rGJ
3/Hrb50wCgYIKoZIzj0EAwIDSAAwRQIhAOPMVEBJLvv5T1D3mUwdMFfB/jPJTbv/
6sssWobITiD6AiAfS8zPioLqexkQd5uJ7NJoEq3DxZFNWjjCsxpgbAJTQg==
-----END CERTIFICATE-----
)";

/// CN=mail.test but SAN DNS:other.test; by kIntermediate.
constexpr auto kCommonNameOnly = R"(
-----BEGIN CERTIFICATE-----
MIIBpTCCAUygAwIBAgIBDzAKBggqhkjOPQQDAjAoMSYwJAYDVQQDDB1HcGdGcm9u
dGVuZCBUZXN0IEludGVybWVkaWF0ZTAgFw0yNjAxMDEwMDAwMDBaGA8yMTI1MTIz
MTAwMDAwMFowFDESMBAGA1UEAwwJbWFpbC50ZXN0MFkwEwYHKoZIzj0CAQYIKoZI
zj0DAQcDQgAE2U9FAeUjpEGgVDf1kiMcNCUFWlzY4oTwfjtjmpx1Sol6ExMh8Ero
4T4uL1ZHA8DCtoD35vUNlLPTsZ/LK9BIZqN5MHcwCQYDVR0TBAIwADAVBgNVHREE
DjAMggpvdGhlci50ZXN0MBMGA1UdJQQMMAoGCCsGAQUFBwMBMB0GA1UdDgQWBBQK
wqddCwW7tAPrs4nPYuYBP1NaCDAfBgNVHSMEGDAWgBQMxYCDiQLYEE+OfpLmsYnf
8etvnTAKBggqhkjOPQQDAgNHADBEAiAj4bzIW1lcHW2Wrjsy1I0mRQXuktoMP3NP
hHsPwbxo9QIgIq8OgeBAPKsF2MZwIJZJlgFWjAV+FGn6dlwdMtjqRUc=
-----END CERTIFICATE-----
)";

/// SAN DNS:mail.test, valid only during 2020; by kIntermediate.
constexpr auto kExpired = R"(
-----BEGIN CERTIFICATE-----
MIIBozCCAUmgAwIBAgIBEDAKBggqhkjOPQQDAjAoMSYwJAYDVQQDDB1HcGdGcm9u
dGVuZCBUZXN0IEludGVybWVkaWF0ZTAeFw0yMDAxMDEwMDAwMDBaFw0yMTAxMDEw
MDAwMDBaMBQxEjAQBgNVBAMMCW1haWwudGVzdDBZMBMGByqGSM49AgEGCCqGSM49
AwEHA0IABNlPRQHlI6RBoFQ39ZIjHDQlBVpc2OKE8H47Y5qcdUqJehMTIfBK6OE+
Li9WRwPAwraA9+b1DZSz07GfyyvQSGajeDB2MAkGA1UdEwQCMAAwFAYDVR0RBA0w
C4IJbWFpbC50ZXN0MBMGA1UdJQQMMAoGCCsGAQUFBwMBMB0GA1UdDgQWBBQKwqdd
CwW7tAPrs4nPYuYBP1NaCDAfBgNVHSMEGDAWgBQMxYCDiQLYEE+OfpLmsYnf8etv
nTAKBggqhkjOPQQDAgNIADBFAiBnRF/WpYMPuXNrECppAG/BkgHX9t0Zyy6/F9yv
0C7aDgIhAIbyfkjRRWzAjUCzgMniCvnrSPMqFLISA3LOdK78Ae4W
-----END CERTIFICATE-----
)";

/// SAN DNS:mail.test, clientAuth only; by kIntermediate.
constexpr auto kClientOnly = R"(
-----BEGIN CERTIFICATE-----
MIIBpTCCAUugAwIBAgIBETAKBggqhkjOPQQDAjAoMSYwJAYDVQQDDB1HcGdGcm9u
dGVuZCBUZXN0IEludGVybWVkaWF0ZTAgFw0yNjAxMDEwMDAwMDBaGA8yMTI1MTIz
MTAwMDAwMFowFDESMBAGA1UEAwwJbWFpbC50ZXN0MFkwEwYHKoZIzj0CAQYIKoZI
zj0DAQcDQgAE2U9FAeUjpEGgVDf1kiMcNCUFWlzY4oTwfjtjmpx1Sol6ExMh8Ero
4T4uL1ZHA8DCtoD35vUNlLPTsZ/LK9BIZqN4MHYwCQYDVR0TBAIwADAUBgNVHREE
DTALggltYWlsLnRlc3QwEwYDVR0lBAwwCgYIKwYBBQUHAwIwHQYDVR0OBBYEFArC
p10LBbu0A+uzic9i5gE/U1oIMB8GA1UdIwQYMBaAFAzFgIOJAtgQT45+kuaxid/x
62+dMAoGCCqGSM49BAMCA0gAMEUCIQDRVA20oNEsWIIOCE05SAeV8cvOEZfFFZr+
pqKfdOft2AIgdAHJMXC/5CiEcXPDgnL2zHqnPKmJ/vvtZ3ZH5HQZ8Wo=
-----END CERTIFICATE-----
)";

/// SAN DNS:mail.test; names kIntermediate as its issuer, signed by a
/// key that is not kIntermediate's.
constexpr auto kForged = R"(
-----BEGIN CERTIFICATE-----
MIIBpTCCAUugAwIBAgIBHjAKBggqhkjOPQQDAjAoMSYwJAYDVQQDDB1HcGdGcm9u
dGVuZCBUZXN0IEludGVybWVkaWF0ZTAgFw0yNjAxMDEwMDAwMDBaGA8yMTI1MTIz
MTAwMDAwMFowFDESMBAGA1UEAwwJbWFpbC50ZXN0MFkwEwYHKoZIzj0CAQYIKoZI
zj0DAQcDQgAE2U9FAeUjpEGgVDf1kiMcNCUFWlzY4oTwfjtjmpx1Sol6ExMh8Ero
4T4uL1ZHA8DCtoD35vUNlLPTsZ/LK9BIZqN4MHYwCQYDVR0TBAIwADAUBgNVHREE
DTALggltYWlsLnRlc3QwEwYDVR0lBAwwCgYIKwYBBQUHAwEwHQYDVR0OBBYEFArC
p10LBbu0A+uzic9i5gE/U1oIMB8GA1UdIwQYMBaAFFSQg9BsUdFL8Njn0ZBdYEpV
gd9eMAoGCCqGSM49BAMCA0gAMEUCIQC+ow4ZPHOMhPfooKlkyzqbYoTXvaLrv33u
McZl4Y0wLgIgDZMBmcIsyy7qKVKhpAdBcuqdJKBalLzL675+i+smTqQ=
-----END CERTIFICATE-----
)";

auto Der(const char* pem) -> QByteArray {
  return QSslCertificate(QByteArray(pem), QSsl::Pem).toDer();
}

/// kRoot as the only trusted root, for the length of one test.
class PlatformTlsTrustChainTest : public ::testing::Test {
 protected:
  void SetUp() override {
    saved_ = QSslConfiguration::defaultConfiguration();
    auto test = saved_;
    test.setCaCertificates({QSslCertificate(QByteArray(kRoot), QSsl::Pem)});
    QSslConfiguration::setDefaultConfiguration(test);
  }

  void TearDown() override {
    QSslConfiguration::setDefaultConfiguration(saved_);
  }

  static auto Verify(std::initializer_list<const char*> chain,
                     const QString& host) -> PlatformTlsVerdict {
    QList<QByteArray> der;
    for (const auto* pem : chain) der.append(Der(pem));
    return VerifyServerChainWithPlatform(der, host);
  }

 private:
  QSslConfiguration saved_;
};

}  // namespace

TEST_F(PlatformTlsTrustChainTest, TheFixturesParse) {
  for (const auto* pem :
       {kRoot, kIntermediate, kFakeIntermediate, kGood, kWildcard, kOtherHost,
        kLookAlike, kCommonNameOnly, kExpired, kClientOnly, kForged}) {
    EXPECT_FALSE(Der(pem).isEmpty());
  }
}

TEST_F(PlatformTlsTrustChainTest, AChainToATrustedRootIsAccepted) {
  EXPECT_EQ(Verify({kGood, kIntermediate}, "mail.test"),
            PlatformTlsVerdict::kTrusted);
  EXPECT_EQ(Verify({kGood, kIntermediate}, "127.0.0.1"),
            PlatformTlsVerdict::kTrusted);
  // Names compare without case, and a trailing dot is the same name.
  EXPECT_EQ(Verify({kGood, kIntermediate}, "MAIL.Test."),
            PlatformTlsVerdict::kTrusted);
}

TEST_F(PlatformTlsTrustChainTest, AMissingIntermediateIsNotFetched) {
  // Nothing is downloaded here: a server that does not send its
  // intermediate is refused.
  EXPECT_EQ(Verify({kGood}, "mail.test"), PlatformTlsVerdict::kNotTrusted);
}

TEST_F(PlatformTlsTrustChainTest, ALeafSignedByAnotherKeyIsRefused) {
  // The attack vmime's own verifier let through: the issuer NAME is the real
  // intermediate's, the real intermediate is sent along, but the leaf was
  // signed with a key the attacker made up.
  EXPECT_EQ(Verify({kForged, kIntermediate}, "mail.test"),
            PlatformTlsVerdict::kNotTrusted);
}

TEST_F(PlatformTlsTrustChainTest, AnIntermediateNotSignedByTheRootIsRefused) {
  EXPECT_EQ(Verify({kGood, kFakeIntermediate}, "mail.test"),
            PlatformTlsVerdict::kNotTrusted);
}

TEST_F(PlatformTlsTrustChainTest, ACertificateForAnotherHostIsRefused) {
  EXPECT_EQ(Verify({kOtherHost, kIntermediate}, "mail.test"),
            PlatformTlsVerdict::kNameMismatch);
  EXPECT_EQ(Verify({kGood, kIntermediate}, "127.0.0.2"),
            PlatformTlsVerdict::kNameMismatch);
}

TEST_F(PlatformTlsTrustChainTest, ALookAlikeNameIsRefused) {
  // An unanchored suffix match took "xmail.test" for "mail.test".
  EXPECT_EQ(Verify({kLookAlike, kIntermediate}, "mail.test"),
            PlatformTlsVerdict::kNameMismatch);
}

TEST_F(PlatformTlsTrustChainTest, TheCommonNameIsIgnoredWhenTheSanNamesAHost) {
  // Qt's own matcher would accept this one.
  EXPECT_EQ(Verify({kCommonNameOnly, kIntermediate}, "mail.test"),
            PlatformTlsVerdict::kNameMismatch);
}

TEST_F(PlatformTlsTrustChainTest, AWildcardCoversExactlyOneLabel) {
  EXPECT_EQ(Verify({kWildcard, kIntermediate}, "imap.mail.test"),
            PlatformTlsVerdict::kTrusted);
  EXPECT_EQ(Verify({kWildcard, kIntermediate}, "a.imap.mail.test"),
            PlatformTlsVerdict::kNameMismatch);
  EXPECT_EQ(Verify({kWildcard, kIntermediate}, "mail.test"),
            PlatformTlsVerdict::kNameMismatch);
}

TEST_F(PlatformTlsTrustChainTest, AnExpiredLeafIsRefused) {
  EXPECT_EQ(Verify({kExpired, kIntermediate}, "mail.test"),
            PlatformTlsVerdict::kExpired);
}

TEST_F(PlatformTlsTrustChainTest, AClientCertificateCannotServeTls) {
  // Qt does not check the purpose; the Host does.
  EXPECT_EQ(Verify({kClientOnly, kIntermediate}, "mail.test"),
            PlatformTlsVerdict::kNotTrusted);
}

TEST(PlatformTlsTrustUnixTest, TheTestRootIsNotTrustedBySystem) {
  // Without the fixture, only the system's roots count.
  const QList<QByteArray> chain = {
      QSslCertificate(QByteArray(kGood), QSsl::Pem).toDer(),
      QSslCertificate(QByteArray(kIntermediate), QSsl::Pem).toDer()};
  EXPECT_EQ(VerifyServerChainWithPlatform(chain, "mail.test"),
            PlatformTlsVerdict::kNotTrusted);
}

#endif

}  // namespace GpgFrontend::Test
