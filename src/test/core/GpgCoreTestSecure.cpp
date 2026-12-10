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

#include <QScopeGuard>
#include <array>
#include <cstring>

#include "GFCoreTest.h"
#include "core/function/AESCryptoHelper.h"
#include "core/function/GFBufferFactory.h"
#include "core/function/PassphraseGenerator.h"
#include "core/function/SecureMemoryAllocator.h"
#include "core/function/SecureRandomGenerator.h"
#include "core/function/rpgp/RustEngineFunctions.h"
#include "core/utils/MemoryUtils.h"

namespace GpgFrontend::Test {

TEST(SecureMemoryAllocatorTest, BasicMallocAndFree) {
  void* ptr = SMAMalloc(128);
  ASSERT_NE(ptr, nullptr);
  memset(ptr, 0xAA, 128);  // try writing
  SMAFree(ptr);
}

TEST(SecureMemoryAllocatorTest, MallocZero) {
  void* ptr = SMAMalloc(0);
  // malloc(0) may return nullptr or a valid pointer, but it must be safe to
  // free.
  SMAFree(ptr);
}

TEST(SecureMemoryAllocatorTest, ReallocAndDataIntegrity) {
  const char* data = "test";
  size_t len = strlen(data);
  // +1 for the terminating NUL; a strlen-sized buffer would overflow by a byte.
  char* ptr = static_cast<char*>(SMAMalloc(len + 1));
  strcpy(ptr, data);

  ptr = static_cast<char*>(SMARealloc(ptr, 2 * len));
  ASSERT_NE(ptr, nullptr);
  EXPECT_EQ(memcmp(ptr, data, len), 0);
  SMAFree(ptr);
}

TEST(SecureMemoryAllocatorTest, ReallocNullPointer) {
  void* ptr = SMARealloc(nullptr, 32);
  ASSERT_NE(ptr, nullptr);
  SMAFree(ptr);
}

TEST(SecureMemoryAllocatorTest, FreeNullPointer) {
  SMAFree(nullptr);  // Should not crash or leak
}

TEST(SecureMemoryAllocatorTest, DoubleFreeShouldWarn) {
  // The secure tier, because it is tracked at every level. The normal tier's
  // untracked blocks are covered by UntrackedDoubleFreeIsReported.
  void* ptr = SMASecMalloc(64);
  ASSERT_NE(ptr, nullptr);
  SMASecFree(ptr);

#ifdef DEBUG
  EXPECT_DEATH({ SMASecFree(ptr); }, "");
#else
  // Second free: implementation should warn but not crash
  SMASecFree(ptr);
#endif
}

TEST(SecureMemoryAllocatorTest, SecMallocAndFree) {
  void* ptr = SMASecMalloc(256);
  ASSERT_NE(ptr, nullptr);
  memset(ptr, 0xBB, 256);
  SMASecFree(ptr);
}

TEST(SecureMemoryAllocatorTest, SecReallocAndDataIntegrity) {
  const char* data = "secure_data";
  size_t len = strlen(data);
  // +1 for the terminating NUL. sodium_malloc places the region flush against
  // a guard page, so a strlen-sized buffer segfaults on the NUL write.
  char* ptr = static_cast<char*>(SMASecMalloc(len + 1));
  strcpy(ptr, data);

  ptr = static_cast<char*>(SMASecRealloc(ptr, len + 10));
  ASSERT_NE(ptr, nullptr);
  EXPECT_EQ(memcmp(ptr, data, len), 0);
  SMASecFree(ptr);
}

TEST(SecureMemoryAllocatorTest, SecFreeNullPointer) { SMASecFree(nullptr); }

TEST(SecureMemoryAllocatorTest, UntrackedDoubleFreeIsReported) {
  // Below level 1 a plain block is untracked and goes back to free(). The
  // allocator remembers what it released, so a second release of the same
  // pointer is reported (fatal in a debug build) instead of reaching free()
  // again, for a plain block and for a secure one released through SMAFree.
  const auto applied = qApp->property("GFSecureLevel").toInt();
  const auto restore = qScopeGuard([applied]() { SMASetSecureLevel(applied); });
  SMASetSecureLevel(0);

  void* plain = SMAMalloc(48);
  ASSERT_NE(plain, nullptr);
  SMAFree(plain);

  void* secure = SMASecMalloc(48);
  ASSERT_NE(secure, nullptr);
  SMAFree(secure);

#ifdef DEBUG
  EXPECT_DEATH({ SMAFree(plain); }, "");
  EXPECT_DEATH({ SMAFree(secure); }, "");
  EXPECT_DEATH({ (void)SMARealloc(plain, 96); }, "");
#else
  SMAFree(plain);
  SMAFree(secure);
#endif
}

TEST(SecureMemoryAllocatorTest, AReleasedAddressHandedOutAgainIsReleasedOnce) {
  // The heap reuses addresses. Once the allocator hands a released address
  // out again it is a live block, and its one release must succeed.
  const auto applied = qApp->property("GFSecureLevel").toInt();
  const auto restore = qScopeGuard([applied]() { SMASetSecureLevel(applied); });
  SMASetSecureLevel(0);

  for (int i = 0; i < 10000; ++i) {
    void* ptr = SMAMalloc(40);
    ASSERT_NE(ptr, nullptr);
    ptr = SMARealloc(ptr, (i % 3 == 0) ? 4000 : 24);
    ASSERT_NE(ptr, nullptr);
    SMAFree(ptr);
  }
}

TEST(SecureMemoryAllocatorTest, SecDoubleFreeShouldWarn) {
  // At the raised levels, set here rather than taken from the profile, which
  // runs at 0. A secure block released through SMAFree leaves the registry,
  // so a second release is reported as an invalid free (fatal in a debug
  // build) instead of reaching the C library. The second release goes through
  // SMASecFree: SMAFree of a pointer it does not know hands it to plain free()
  // once the normal tier ever ran untracked, which boot always does.
  const auto applied = qApp->property("GFSecureLevel").toInt();
  const auto restore = qScopeGuard([applied]() { SMASetSecureLevel(applied); });

  for (const int level : {1, 2}) {
    SCOPED_TRACE(level);
    SMASetSecureLevel(level);

    void* ptr = SMASecMalloc(128);
    ASSERT_NE(ptr, nullptr);
    EXPECT_EQ(SMASecIsGuarded(ptr), level >= 2);
    SMAFree(ptr);

#ifdef DEBUG
    EXPECT_DEATH({ SMASecFree(ptr); }, "");
#else
    SMASecFree(ptr);
#endif
  }
}

TEST(SecureMemoryAllocatorTest, SecMallocReturnsZeroedMemory) {
  // Both tiers hand back cleared memory: calloc below level 2, an explicit
  // memset on the guarded pages above it. Callers rely on not inheriting
  // whatever the previous owner left there.
  auto* ptr = static_cast<unsigned char*>(SMASecMalloc(256));
  ASSERT_NE(ptr, nullptr);

  for (size_t i = 0; i < 256; ++i) EXPECT_EQ(ptr[i], 0);

  SMASecFree(ptr);
}

TEST(SecureMemoryAllocatorTest, SecReallocGrowKeepsTheContents) {
  auto* ptr = static_cast<char*>(SMASecMalloc(8));
  ASSERT_NE(ptr, nullptr);
  std::memcpy(ptr, "secret", 6);

  auto* grown = static_cast<char*>(SMASecRealloc(ptr, 64));
  ASSERT_NE(grown, nullptr);
  EXPECT_EQ(std::memcmp(grown, "secret", 6), 0);

  SMASecFree(grown);
}

TEST(SecureMemoryAllocatorTest, SecReallocShrinkKeepsTheLeadingBytes) {
  auto* ptr = static_cast<char*>(SMASecMalloc(64));
  ASSERT_NE(ptr, nullptr);
  std::memcpy(ptr, "secret", 6);

  auto* shrunk = static_cast<char*>(SMASecRealloc(ptr, 6));
  ASSERT_NE(shrunk, nullptr);
  EXPECT_EQ(std::memcmp(shrunk, "secret", 6), 0);

  SMASecFree(shrunk);
}

TEST(SecureMemoryAllocatorTest, SecReallocToZeroReleasesTheBlock) {
  auto* ptr = SMASecMalloc(32);
  ASSERT_NE(ptr, nullptr);

  EXPECT_EQ(SMASecRealloc(ptr, 0), nullptr);
}

TEST(SecureMemoryAllocatorTest, SecureMemoryCanBeReleasedThroughSMAFree) {
  // The secure tier registers its allocations at every level, so the plain
  // free path recognises the pointer and still wipes it rather than handing a
  // secret straight back to the heap.
  auto* ptr = SMASecMalloc(128);
  ASSERT_NE(ptr, nullptr);

  SMAFree(ptr);
}

// The level is known only once a profile is mounted, and mounting already
// allocates: the allocator takes the level up later, and what it made before
// is still released the way it was made.
TEST(SecureMemoryAllocatorTest, TheSecureLevelIsTakenUpLater) {
  const auto applied = qApp->property("GFSecureLevel").toInt();
  const auto restore = qScopeGuard([applied]() { SMASetSecureLevel(applied); });

  SMASetSecureLevel(2);
  void* guarded = SMASecMalloc(64);
  ASSERT_NE(guarded, nullptr);
  EXPECT_TRUE(SMASecIsGuarded(guarded));

  SMASetSecureLevel(0);
  void* plain = SMASecMalloc(64);
  ASSERT_NE(plain, nullptr);
  EXPECT_FALSE(SMASecIsGuarded(plain));

  // Released as made: the guarded one through sodium_free though the level
  // is 0 now, the plain one wiped and freed though it is 2 again.
  SMASecFree(guarded);
  SMASetSecureLevel(2);
  SMASecFree(plain);
}

TEST(SecureMemoryAllocatorTest, APlainBlockFromBeforeARiseIsStillReleased) {
  const auto applied = qApp->property("GFSecureLevel").toInt();
  const auto restore = qScopeGuard([applied]() { SMASetSecureLevel(applied); });

  SMASetSecureLevel(0);
  void* before = SMAMalloc(32);
  ASSERT_NE(before, nullptr);
  std::memset(before, 0x5A, 32);

  // Untracked when made; neither a realloc nor a free of it after the level
  // rose is taken for a foreign pointer.
  SMASetSecureLevel(1);
  before = SMARealloc(before, 64);
  ASSERT_NE(before, nullptr);
  EXPECT_EQ(static_cast<unsigned char*>(before)[31], 0x5A);
  SMAFree(before);

  void* after = SMAMalloc(16);
  ASSERT_NE(after, nullptr);
  SMAFree(after);
}

TEST(SecureMemoryAllocatorTest, ParallelAllocAndFree) {
  constexpr int kThreads = 8;
  constexpr int kIters = 100;
  std::vector<std::thread> threads;
  threads.reserve(kThreads);
  for (int i = 0; i < kThreads; ++i) {
    threads.emplace_back([&]() {
      for (int j = 0; j < kIters; ++j) {
        void* ptr = SMAMalloc(32 + j);
        memset(ptr, 0xCD, 32 + j);
        SMAFree(ptr);
      }
    });
  }
  for (auto& t : threads) t.join();
}

TEST(SecureMemoryAllocatorTest, ParallelSecAllocAndFree) {
  constexpr int kThreads = 8;
  constexpr int kIters = 100;
  std::vector<std::thread> threads;
  threads.reserve(kThreads);
  for (int i = 0; i < kThreads; ++i) {
    threads.emplace_back([&]() {
      for (int j = 0; j < kIters; ++j) {
        void* ptr = SMASecMalloc(32 + j);
        memset(ptr, 0xCD, 32 + j);
        SMASecFree(ptr);
      }
    });
  }
  for (auto& t : threads) t.join();
}

TEST_F(GFCoreTest, CoreSecureTestC) {
  auto buffer = SecureRandomGenerator::Generate(256);
  ASSERT_TRUE(buffer.has_value());
  ASSERT_EQ(buffer->Size(), 256);
}

TEST_F(GFCoreTest, CoreSecureTestD) {
  auto key = SecureRandomGenerator::Generate(256);
  ASSERT_TRUE(key.has_value());
  ASSERT_EQ(key->Size(), 256);

  GFBuffer plaintext(QString::fromUtf8("HELLO WORLD!"));
  auto encrypted = AESCryptoHelper::Encrypt(*key, plaintext);
  ASSERT_TRUE(encrypted.has_value());

  auto decrypted = AESCryptoHelper::Decrypt(*key, *encrypted);
  ASSERT_TRUE(decrypted.has_value());
  ASSERT_EQ(decrypted, plaintext);
}

TEST_F(GFCoreTest, CoreSecureTestE) {
  GFBuffer plaintext(QString::fromUtf8("HELLO WORLD! HELLO!!!"));

  auto encoded = GFBufferFactory::ToBase64(plaintext);
  ASSERT_TRUE(encoded.has_value());

  auto decoded = GFBufferFactory::FromBase64(*encoded);
  ASSERT_TRUE(decoded.has_value());
  ASSERT_EQ(*decoded, plaintext);
}

TEST_F(GFCoreTest, CoreSecureTestF) {
  GFBuffer plaintext(QString::fromUtf8("LOL!!! HELLO WORLD! HELLO!!!"));
  ASSERT_TRUE(!plaintext.Empty());

  auto sha256 = GFBufferFactory::ToSha256(plaintext);
  ASSERT_TRUE(sha256.has_value());
  ASSERT_EQ(sha256->ConvertToQByteArray().toHex(),
            "b30649a855a5bbca09084a0b351aace5cfb850e583dea1b3e1782c3123c36113");
}

TEST_F(GFCoreTest, CoreSecureTestG) {
  GFBuffer plaintext(QString::fromUtf8("LOL!!! HELLO WORLD! HELLO!!!"));
  ASSERT_TRUE(!plaintext.Empty());

  auto sha256 = GFBufferFactory::ToHMACSha256(GFBuffer("123456"), plaintext);
  ASSERT_TRUE(sha256.has_value());
  ASSERT_EQ(sha256->ConvertToQByteArray().toHex(),
            "5651ab54d616162a71a1e04937105ac2e731a9025f9b8735a9bc4ca975bbaeb1");
}

TEST(GFBufferFactoryTest, RandomGpgPassphase) {
  GFBufferFactory factory;
  for (int len : {16, 32, 64}) {
    auto pass = factory.RandomGpgPassphase(len);
    ASSERT_TRUE(pass.has_value());
    EXPECT_EQ(pass->Size(), len);
  }
}

TEST(GFBufferFactoryTest, RandomGpgZBasePassphase) {
  GFBufferFactory factory;
  auto pass = factory.RandomGpgZBasePassphase();
  ASSERT_TRUE(pass.has_value());
  EXPECT_EQ(pass->Size(), 31);
}

TEST(GFBufferFactoryTest, EncryptAndDecrypt) {
  GFBufferFactory factory;
  GFBuffer pass("testpassword");
  GFBuffer plain("supersecretdata");

  auto enc = GpgFrontend::GFBufferFactory::Encrypt(pass, plain);
  ASSERT_TRUE(enc.has_value());
  auto dec = GpgFrontend::GFBufferFactory::Decrypt(pass, *enc);
  ASSERT_TRUE(dec.has_value());
  EXPECT_EQ(*dec, plain);

  // Test empty
  GFBuffer empty;
  EXPECT_FALSE(factory.Encrypt(pass, empty).has_value());
  EXPECT_FALSE(factory.Decrypt(pass, empty).has_value());
}

TEST(GFBufferFactoryTest, EncryptLiteAndDecryptLite) {
  GFBufferFactory factory;
  GFBuffer pass("litepw");
  GFBuffer plain("hellolite");

  auto enc = factory.EncryptLite(pass, plain);
  ASSERT_TRUE(enc.has_value());
  auto dec = factory.DecryptLite(pass, *enc);
  ASSERT_TRUE(dec.has_value());
  EXPECT_EQ(*dec, plain);
}

// The container is authenticated end to end: a change to any one byte (the
// magic, the salt, the nonce, the ciphertext or the tag), a byte cut off or
// one added, and nothing comes back, rather than a plaintext that is wrong.
TEST(AESCryptoHelperTest, ATamperedContainerDecryptsToNothing) {
  const auto key = SecureRandomGenerator::Generate(32);
  ASSERT_TRUE(key.has_value());
  const GFBuffer plain("a secret worth keeping");

  const auto sealed = AESCryptoHelper::EncryptLite(*key, plain);
  ASSERT_TRUE(sealed.has_value());
  const auto bytes = sealed->ConvertToQByteArray();

  // Untouched, it opens: the failures below are the changes, not the copy.
  const auto intact = AESCryptoHelper::DecryptLite(*key, GFBuffer(bytes));
  ASSERT_TRUE(intact.has_value());
  EXPECT_EQ(*intact, plain);

  for (qsizetype i = 0; i < bytes.size(); ++i) {
    auto flipped = bytes;
    flipped[i] = static_cast<char>(flipped[i] ^ 0x01);
    EXPECT_FALSE(
        AESCryptoHelper::DecryptLite(*key, GFBuffer(flipped)).has_value())
        << "a change at byte " << i << " of " << bytes.size()
        << " went unnoticed";
  }

  EXPECT_FALSE(AESCryptoHelper::DecryptLite(*key, GFBuffer(bytes.chopped(1)))
                   .has_value());
  EXPECT_FALSE(
      AESCryptoHelper::DecryptLite(*key, GFBuffer(bytes + '\0')).has_value());

  // The passphrase variant shares the container. One change, at the tag,
  // since each attempt runs the slow key derivation.
  const auto slow = AESCryptoHelper::Encrypt(*key, plain);
  ASSERT_TRUE(slow.has_value());
  auto slow_bytes = slow->ConvertToQByteArray();
  slow_bytes.back() = static_cast<char>(slow_bytes.back() ^ 0x01);
  EXPECT_FALSE(
      AESCryptoHelper::Decrypt(*key, GFBuffer(slow_bytes)).has_value());
}

TEST(GFBufferFactoryTest, ToFileAndFromFile) {
  GFBufferFactory factory;
  GFBuffer buf("write and read");
  QString path = "tmp_gfbuffertest_file";

  bool succ = GpgFrontend::GFBufferFactory::ToFile(path, buf);
  ASSERT_TRUE(succ);

  auto loaded = GpgFrontend::GFBufferFactory::FromFile(path);
  ASSERT_TRUE(loaded.has_value());
  EXPECT_EQ(*loaded, buf);

  // Cleanup
  QFile::remove(path);
}

namespace {

auto IsAlphanum(char c) -> bool {
  return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
         (c >= 'a' && c <= 'z');
}

}  // namespace

TEST(PassphraseAlphabetTest, MappingCoversAllByteValues) {
  // every one of the 256 possible input bytes must either be rejected or map
  // to a character inside the alphabet. a signed-char cast breaks this for
  // everything from 0x80 up.
  std::array<char, 256> src{};
  for (size_t i = 0; i < src.size(); ++i) {
    src[i] = static_cast<char>(i);
  }

  std::array<char, 256> dst{};
  auto written =
      MapRandomBytesToAlphanum(src.data(), src.size(), dst.data(), dst.size());

  ASSERT_GT(written, 0U);
  for (size_t i = 0; i < written; ++i) {
    EXPECT_TRUE(IsAlphanum(dst[i]))
        << "index " << i << " produced non-alphanumeric byte "
        << static_cast<int>(static_cast<unsigned char>(dst[i]));
  }
}

TEST(PassphraseAlphabetTest, MappingRejectsBiasInducingBytes) {
  // 248..255 are the eight bytes that would fold onto '0'..'7' a fifth time.
  // they must be discarded, not mapped.
  std::array<char, 8> src{};
  for (size_t i = 0; i < src.size(); ++i) {
    src[i] = static_cast<char>(248 + i);
  }

  std::array<char, 8> dst{};
  EXPECT_EQ(
      MapRandomBytesToAlphanum(src.data(), src.size(), dst.data(), dst.size()),
      0U);
}

TEST(PassphraseAlphabetTest, MappingIsUnbiased) {
  // deterministic input: every accepted byte value exactly once. each of the
  // 62 characters must therefore appear exactly 248/62 == 4 times. no RNG is
  // involved, so this cannot flake.
  std::array<char, 248> src{};
  for (size_t i = 0; i < src.size(); ++i) {
    src[i] = static_cast<char>(i);
  }

  std::array<char, 248> dst{};
  auto written =
      MapRandomBytesToAlphanum(src.data(), src.size(), dst.data(), dst.size());
  ASSERT_EQ(written, 248U);

  QMap<char, int> histogram;
  for (size_t i = 0; i < written; ++i) {
    histogram[dst[i]]++;
  }

  EXPECT_EQ(histogram.size(), 62);
  for (auto it = histogram.begin(); it != histogram.end(); ++it) {
    EXPECT_EQ(it.value(), 4) << "character '" << it.key() << "' appeared "
                             << it.value() << " times, expected 4";
  }
}

TEST(PassphraseAlphabetTest, MappingRespectsDestinationCapacity) {
  std::array<char, 64> src{};
  for (size_t i = 0; i < src.size(); ++i) {
    src[i] = static_cast<char>(i);
  }

  std::array<char, 8> dst{};
  dst.fill('\0');

  EXPECT_EQ(MapRandomBytesToAlphanum(src.data(), src.size(), dst.data(), 4),
            4U);
  // must not have written past the requested capacity.
  EXPECT_EQ(dst[4], '\0');
}

TEST(PassphraseAlphabetTest, MappingHandlesEmptyAndNullInput) {
  std::array<char, 4> dst{};

  EXPECT_EQ(MapRandomBytesToAlphanum(nullptr, 16, dst.data(), dst.size()), 0U);
  EXPECT_EQ(MapRandomBytesToAlphanum(dst.data(), 0, dst.data(), dst.size()),
            0U);
}

TEST(PassphraseAlphabetTest, GenerateReturnsRequestedLength) {
  for (int len : {1, 8, 32, 256}) {
    auto passphrase = PassphraseGenerator::GetInstance().Generate(len);
    ASSERT_TRUE(passphrase.has_value()) << "failed at len " << len;
    EXPECT_EQ(passphrase->Size(), static_cast<size_t>(len));
  }
}

TEST(PassphraseAlphabetTest, GenerateProducesOnlyAlphanum) {
  constexpr int kLen = 512;

  auto passphrase = PassphraseGenerator::GetInstance().Generate(kLen);
  ASSERT_TRUE(passphrase.has_value());

  const auto bytes = passphrase->ConvertToQByteArray();
  ASSERT_EQ(bytes.size(), kLen);
  for (int i = 0; i < bytes.size(); ++i) {
    EXPECT_TRUE(IsAlphanum(bytes[i]))
        << "index " << i << " produced non-alphanumeric byte "
        << static_cast<int>(static_cast<unsigned char>(bytes[i]));
  }
}

TEST(PassphraseAlphabetTest, GenerateRejectsNonPositiveLength) {
  EXPECT_FALSE(PassphraseGenerator::GetInstance().Generate(0).has_value());
  EXPECT_FALSE(PassphraseGenerator::GetInstance().Generate(-1).has_value());
}

// --- MemoryWipeTest ------------------------------------------------------
//
// These pin the wipe primitives themselves. Note what is deliberately NOT
// tested: GFBuffer::Impl's wipe-on-release. Observing it would mean reading
// memory after it was freed, which is undefined behaviour and would trip ASan.
// The primitive below is tested, the safety argument (impl_ is a shared_ptr,
// so the destructor runs only after the last copy-on-write share is gone)
// lives in a comment at the call site, and the wiring is a review fact.

TEST(MemoryWipeTest, SecureWipeMemoryZeroesEveryByte) {
  std::array<unsigned char, 64> buf{};
  buf.fill(0xAB);

  SecureWipeMemory(buf.data(), buf.size());

  for (const auto byte : buf) EXPECT_EQ(byte, 0);
}

TEST(MemoryWipeTest, SecureWipeMemoryToleratesNullAndZeroLength) {
  SecureWipeMemory(nullptr, 16);

  std::array<unsigned char, 4> buf{};
  buf.fill(0xCD);
  SecureWipeMemory(buf.data(), 0);

  // A zero length must leave the region untouched rather than guess.
  for (const auto byte : buf) EXPECT_EQ(byte, 0xCD);
}

TEST(MemoryWipeTest, WipeStringOverwritesAnUnsharedStringWhereItLies) {
  QString secret = u"correct horse battery staple"_s;
  secret.detach();

  const auto* storage = secret.constData();
  const auto size = secret.size();

  // Read back before anything frees the storage: the overwrite alone, then
  // WipeString(), which also clears.
  EXPECT_TRUE(WipeStringContents(secret));

  // The wipe happened in the original storage, so the characters that were
  // there are gone rather than merely unreferenced.
  ASSERT_EQ(secret.constData(), storage);
  ASSERT_EQ(secret.size(), size);
  for (qsizetype i = 0; i < size; ++i) EXPECT_EQ(storage[i].unicode(), 0);

  EXPECT_TRUE(WipeString(secret));
  EXPECT_TRUE(secret.isEmpty());
}

TEST(MemoryWipeTest, WipeStringReportsThatASharedStringCouldNotBeOverwritten) {
  QString secret = u"shared secret"_s;
  QString other = secret;  // implicit sharing: same storage

  // data() has to detach, so the wipe lands on a private copy and the original
  // characters survive in `other`. Saying so is the whole point of the bool.
  EXPECT_FALSE(WipeString(secret));
  EXPECT_EQ(other, u"shared secret"_s);
  EXPECT_TRUE(secret.isEmpty());
}

TEST(MemoryWipeTest, WipeStringOnAnEmptyStringIsANoOp) {
  QString empty;
  EXPECT_TRUE(WipeString(empty));
  EXPECT_TRUE(empty.isEmpty());
}

TEST(MemoryWipeTest, WipeByteArrayOverwritesAnUnsharedArrayWhereItLies) {
  QByteArray secret("super secret bytes");
  secret.detach();

  const auto* storage = secret.constData();
  const auto size = secret.size();

  EXPECT_TRUE(WipeByteArrayContents(secret));

  ASSERT_EQ(secret.constData(), storage);
  ASSERT_EQ(secret.size(), size);
  for (qsizetype i = 0; i < size; ++i) EXPECT_EQ(storage[i], 0);

  EXPECT_TRUE(WipeByteArray(secret));
  EXPECT_TRUE(secret.isEmpty());
}

// The engine gives back the host's length-delimited buffers (a passphrase's
// bytes) through gfc_secure_free_buffer: wiped by their length, never up to a
// terminator, and released by the secure allocator they came from. Under the
// ASan build a read past the buffer fails here.
TEST(SecureMemoryAllocatorTest, TheEngineFreesAHostBufferByItsLength) {
  const auto applied = qApp->property("GFSecureLevel").toInt();
  const auto restore = qScopeGuard([applied]() { SMASetSecureLevel(applied); });
  SMASetSecureLevel(2);

  constexpr std::size_t kLen = 48;
  auto* bytes = static_cast<uint8_t*>(SMASecMalloc(kLen));
  ASSERT_NE(bytes, nullptr);
  std::memset(bytes, 0xAA, kLen);  // no NUL anywhere for a strlen to stop at
  ASSERT_TRUE(SMASecIsGuarded(bytes));
  gfc_secure_free_buffer(bytes, kLen);
  EXPECT_FALSE(SMASecIsGuarded(bytes));

  // Nothing to wipe, but still released.
  auto* empty = static_cast<uint8_t*>(SMASecMalloc(1));
  ASSERT_NE(empty, nullptr);
  ASSERT_TRUE(SMASecIsGuarded(empty));
  gfc_secure_free_buffer(empty, 0);
  EXPECT_FALSE(SMASecIsGuarded(empty));

  // No buffer is nothing to do, whatever the length says.
  gfc_secure_free_buffer(nullptr, kLen);
}

// gfc_secure_free_cstr is for C strings only: it wipes up to the terminator.
TEST(SecureMemoryAllocatorTest, TheEngineFreesAHostStringUpToItsEnd) {
  const auto applied = qApp->property("GFSecureLevel").toInt();
  const auto restore = qScopeGuard([applied]() { SMASetSecureLevel(applied); });
  SMASetSecureLevel(2);

  constexpr std::array<char, 7> kText{"secret"};
  auto* text = static_cast<char*>(SMASecMalloc(kText.size()));
  ASSERT_NE(text, nullptr);
  std::memcpy(text, kText.data(), kText.size());
  ASSERT_TRUE(SMASecIsGuarded(text));
  gfc_secure_free_cstr(text);
  EXPECT_FALSE(SMASecIsGuarded(text));

  gfc_secure_free_cstr(nullptr);
}

TEST(MemoryWipeTest,
     WipeByteArrayReportsThatASharedArrayCouldNotBeOverwritten) {
  QByteArray secret("shared bytes");
  QByteArray other = secret;

  EXPECT_FALSE(WipeByteArray(secret));
  EXPECT_EQ(other, QByteArray("shared bytes"));
  EXPECT_TRUE(secret.isEmpty());
}

TEST(MemoryWipeTest, WipeByteArrayOnAnEmptyArrayIsANoOp) {
  QByteArray empty;
  EXPECT_TRUE(WipeByteArray(empty));
  EXPECT_TRUE(empty.isEmpty());
}

}  // namespace GpgFrontend::Test
