#include <gtest/gtest.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "microreader/firmware/FirmwareImage.h"

using namespace microreader;

namespace {

std::string hex(const uint8_t* d, size_t n) {
  std::string s;
  char b[3];
  for (size_t i = 0; i < n; ++i) {
    std::snprintf(b, sizeof(b), "%02x", d[i]);
    s += b;
  }
  return s;
}

void put32(std::vector<uint8_t>& v, uint32_t x) {
  for (int i = 0; i < 4; ++i)
    v.push_back(static_cast<uint8_t>(x >> (8 * i)));
}

// Builds a minimal ESP-IDF app image: header, segments (the first starting
// with an app description), padding, checksum and optional SHA-256.
std::vector<uint8_t> make_image(uint16_t chip, const std::string& project, const std::string& version,
                                const std::string& extra_data, bool with_hash = true, int segments = 2) {
  std::vector<uint8_t> img(24, 0);
  img[0] = 0xE9;
  img[1] = static_cast<uint8_t>(segments);
  img[12] = static_cast<uint8_t>(chip & 0xFF);
  img[13] = static_cast<uint8_t>(chip >> 8);
  img[23] = with_hash ? 1 : 0;
  uint8_t cs = 0xEF;
  for (int s = 0; s < segments; ++s) {
    std::vector<uint8_t> data;
    if (s == 0) {
      data.resize(256, 0);
      const uint32_t magic = 0xABCD5432u;
      std::memcpy(data.data(), &magic, 4);
      std::memcpy(data.data() + 16, version.data(), std::min<size_t>(version.size(), 31));
      std::memcpy(data.data() + 48, project.data(), std::min<size_t>(project.size(), 31));
    } else {
      data.assign(extra_data.begin(), extra_data.end());
      while (data.size() % 4)
        data.push_back(0);
      for (int i = 0; i < 1000; ++i)
        data.push_back(static_cast<uint8_t>(i * 7 + s));
    }
    put32(img, 0x3C000000u + s * 0x10000);
    put32(img, static_cast<uint32_t>(data.size()));
    for (uint8_t b : data)
      cs ^= b;
    img.insert(img.end(), data.begin(), data.end());
  }
  while ((img.size() + 1) % 16 != 0)
    img.push_back(0);
  img.push_back(cs);
  if (with_hash) {
    Sha256 sha;
    sha.update(img.data(), img.size());
    uint8_t d[32];
    sha.finish(d);
    img.insert(img.end(), d, d + 32);
  }
  return img;
}

FirmwareImageCheck::Result check(const std::vector<uint8_t>& img, FirmwareImageCheck& c, size_t chunk = 4096,
                                 uint16_t chip = kChipIdEsp32C3, size_t slot = 0) {
  for (size_t off = 0; off < img.size(); off += chunk)
    c.feed(img.data() + off, std::min(chunk, img.size() - off));
  return c.finish(chip, slot);
}

}  // namespace

TEST(Sha256Test, KnownVectors) {
  Sha256 s;
  uint8_t d[32];
  s.finish(d);
  EXPECT_EQ(hex(d, 32), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
  s.reset();
  s.update(reinterpret_cast<const uint8_t*>("abc"), 3);
  s.finish(d);
  EXPECT_EQ(hex(d, 32), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  // Fed one byte at a time across block boundaries.
  const std::string m = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
  s.reset();
  for (char ch : m)
    s.update(reinterpret_cast<const uint8_t*>(&ch), 1);
  s.finish(d);
  EXPECT_EQ(hex(d, 32), "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
}

TEST(FirmwareImageTest, ValidImageInAnyChunkSize) {
  const auto img = make_image(kChipIdEsp32C3, "crosspoint", "1.6.0", "hello");
  for (size_t chunk : {1u, 3u, 7u, 24u, 64u, 4096u}) {
    FirmwareImageCheck c;
    EXPECT_EQ(check(img, c, chunk), FirmwareImageCheck::Result::Ok) << "chunk " << chunk;
    EXPECT_EQ(c.project_name(), "crosspoint");
    EXPECT_EQ(c.version(), "1.6.0");
    EXPECT_TRUE(c.hash_appended());
    EXPECT_EQ(c.image_bytes(), img.size());
    EXPECT_EQ(c.sami_board(), "");
  }
}

TEST(FirmwareImageTest, NoHashStillChecksChecksum) {
  auto img = make_image(kChipIdEsp32C3, "other", "1", "x", /*with_hash=*/false);
  FirmwareImageCheck ok;
  EXPECT_EQ(check(img, ok), FirmwareImageCheck::Result::Ok);
  img[100] ^= 0x01;
  FirmwareImageCheck bad;
  EXPECT_EQ(check(img, bad), FirmwareImageCheck::Result::ChecksumMismatch);
}

TEST(FirmwareImageTest, DetectsDamage) {
  const auto img = make_image(kChipIdEsp32C3, "other", "1", "data");
  // Flip a data byte and fix nothing else: checksum catches it.
  auto a = img;
  a[300] ^= 0x40;
  FirmwareImageCheck ca;
  EXPECT_EQ(check(a, ca), FirmwareImageCheck::Result::ChecksumMismatch);
  // Flip two bytes the same way (XOR checksum cancels): SHA-256 catches it.
  auto b = img;
  b[300] ^= 0x40;
  b[301] ^= 0x40;
  FirmwareImageCheck cb;
  EXPECT_EQ(check(b, cb), FirmwareImageCheck::Result::HashMismatch);
  // Damaged stored hash.
  auto h = img;
  h.back() ^= 1;
  FirmwareImageCheck ch;
  EXPECT_EQ(check(h, ch), FirmwareImageCheck::Result::HashMismatch);
}

TEST(FirmwareImageTest, Truncated) {
  auto img = make_image(kChipIdEsp32C3, "other", "1", "data");
  for (size_t cut : {1u, 10u, 40u, 200u}) {
    std::vector<uint8_t> t(img.begin(), img.end() - cut);
    FirmwareImageCheck c;
    EXPECT_EQ(check(t, c), FirmwareImageCheck::Result::Truncated) << cut;
  }
}

TEST(FirmwareImageTest, NotFirmware) {
  std::vector<uint8_t> zip = {'P', 'K', 3, 4};
  zip.resize(5000, 0);
  FirmwareImageCheck c;
  EXPECT_EQ(check(zip, c), FirmwareImageCheck::Result::NotFirmware);
  std::vector<uint8_t> empty;
  FirmwareImageCheck e;
  EXPECT_EQ(e.finish(kChipIdEsp32C3, 0), FirmwareImageCheck::Result::NotFirmware);
}

TEST(FirmwareImageTest, BadSegmentTable) {
  auto img = make_image(kChipIdEsp32C3, "other", "1", "data");
  img[1] = 0;  // zero segments
  FirmwareImageCheck c0;
  EXPECT_EQ(check(img, c0), FirmwareImageCheck::Result::BadSegments);
  img[1] = 40;  // more than 16
  FirmwareImageCheck c1;
  EXPECT_EQ(check(img, c1), FirmwareImageCheck::Result::BadSegments);
}

TEST(FirmwareImageTest, WrongChipAndTooBig) {
  const auto s3 = make_image(kChipIdEsp32S3, "other", "1", "data");
  FirmwareImageCheck c;
  EXPECT_EQ(check(s3, c), FirmwareImageCheck::Result::WrongChip);
  EXPECT_EQ(chip_display_name(c.chip_id()), "ESP32-S3");

  const auto img = make_image(kChipIdEsp32C3, "other", "1", "data");
  FirmwareImageCheck big;
  EXPECT_EQ(check(img, big, 4096, kChipIdEsp32C3, img.size() - 1), FirmwareImageCheck::Result::TooBig);
  FirmwareImageCheck fits;
  EXPECT_EQ(check(img, fits, 4096, kChipIdEsp32C3, img.size()), FirmwareImageCheck::Result::Ok);
}

TEST(FirmwareImageTest, TrailingDataAllowedAndScanned) {
  auto img = make_image(kChipIdEsp32C3, "microreader2", "build-15", "x");
  const size_t image_size = img.size();
  const std::string tail = "....SAMI-BOARD:x3\0....";
  img.insert(img.end(), tail.begin(), tail.begin() + 22);
  FirmwareImageCheck c;
  EXPECT_EQ(check(img, c, 5), FirmwareImageCheck::Result::Ok);
  EXPECT_EQ(c.image_bytes(), image_size);
  EXPECT_EQ(c.total_bytes(), img.size());
  EXPECT_EQ(c.sami_board(), "x3");
}

TEST(FirmwareImageTest, BoardTagAcrossChunks) {
  const auto img = make_image(kChipIdEsp32C3, "microreader2", "build-15", std::string("ab SAMI-BOARD:x4pro\0", 20));
  for (size_t chunk : {1u, 2u, 13u, 4096u}) {
    FirmwareImageCheck c;
    ASSERT_EQ(check(img, c, chunk), FirmwareImageCheck::Result::Ok);
    EXPECT_EQ(c.sami_board_tag(), "x4pro") << chunk;
  }
  // A near-miss isn't a tag.
  const auto miss = make_image(kChipIdEsp32C3, "microreader2", "b", std::string("SAMI-BOARDx3 SAMI-BOAR:x3", 25));
  FirmwareImageCheck m;
  ASSERT_EQ(check(miss, m), FirmwareImageCheck::Result::Ok);
  EXPECT_EQ(m.sami_board_tag(), "");
}

TEST(FirmwareImageTest, OlderSamiBuildsGuessedFromX3Driver) {
  const auto x3 = make_image(kChipIdEsp32C3, "microreader2", "build-13", "I (%lu) %s: X3 panel ready (%s)");
  FirmwareImageCheck c3;
  ASSERT_EQ(check(x3, c3, 7), FirmwareImageCheck::Result::Ok);
  EXPECT_EQ(c3.sami_board(), "x3");
  const auto x4 = make_image(kChipIdEsp32C3, "microreader2", "build-13", "I (%lu) %s: panel ready");
  FirmwareImageCheck c4;
  ASSERT_EQ(check(x4, c4), FirmwareImageCheck::Result::Ok);
  EXPECT_EQ(c4.sami_board(), "x4");
  // Not Sami/Microreader: no guess, even with the string in it.
  const auto other = make_image(kChipIdEsp32C3, "crosspoint", "1", "X3 panel ready");
  FirmwareImageCheck co;
  ASSERT_EQ(check(other, co), FirmwareImageCheck::Result::Ok);
  EXPECT_EQ(co.sami_board(), "");
}

TEST(FirmwareImageTest, ThisBuildHasABoardName) {
  EXPECT_STREQ(this_board_name(), "x4");  // tests build without a board define
  EXPECT_EQ(board_display_name("x3"), "X3");
}

// Real release files, when SAMI_FIRMWARE_DIR points at a folder holding them
// (e.g. downloaded from the Releases page). Skipped otherwise.
TEST(FirmwareImageTest, RealReleaseFiles) {
  const char* dir = std::getenv("SAMI_FIRMWARE_DIR");
  if (!dir)
    GTEST_SKIP() << "SAMI_FIRMWARE_DIR not set";
  struct Case {
    const char* file;
    uint16_t chip;
    const char* board;
  } cases[] = {{"sami-firmware.bin", kChipIdEsp32C3, "x4"},
               {"sami-firmware-x3.bin", kChipIdEsp32C3, "x3"},
               {"sami-firmware-x4c.bin", kChipIdEsp32S3, ""}};
  for (const auto& tc : cases) {
    std::ifstream f(std::string(dir) + "/" + tc.file, std::ios::binary);
    if (!f)
      continue;
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    FirmwareImageCheck c;
    EXPECT_EQ(check(data, c, 4096, tc.chip), FirmwareImageCheck::Result::Ok) << tc.file;
    EXPECT_EQ(c.project_name(), "microreader2") << tc.file;
    if (tc.chip == kChipIdEsp32C3)
      EXPECT_EQ(c.sami_board(), tc.board) << tc.file;
    // And on the X3/X4 (ESP32-C3), an S3 build is refused.
    if (tc.chip == kChipIdEsp32S3) {
      FirmwareImageCheck wrong;
      EXPECT_EQ(check(data, wrong, 4096, kChipIdEsp32C3), FirmwareImageCheck::Result::WrongChip);
    }
    // One flipped bit anywhere in the image is caught.
    data[data.size() / 2] ^= 0x10;
    FirmwareImageCheck bad;
    EXPECT_NE(check(data, bad, 4096, tc.chip), FirmwareImageCheck::Result::Ok) << tc.file;
  }
}
