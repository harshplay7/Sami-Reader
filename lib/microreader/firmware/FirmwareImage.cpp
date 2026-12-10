#include "FirmwareImage.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace microreader {

// ---------------------------------------------------------------------------
// Board tag. Every Sami build carries "SAMI-BOARD:<board>" exactly once (this
// array), so Install Firmware can refuse another reader's build. The prefix
// used for matching is taken from this same array, so it never appears in
// the firmware a second time.
// ---------------------------------------------------------------------------
#if defined(MICROREADER_X3)
#define SAMI_BOARD_NAME "x3"
#elif defined(MICROREADER_X4C)
#define SAMI_BOARD_NAME "x4c"
#elif defined(MICROREADER_X4PRO)
#define SAMI_BOARD_NAME "x4pro"
#elif defined(MICROREADER_PICCO)
#define SAMI_BOARD_NAME "picco"
#else
#define SAMI_BOARD_NAME "x4"
#endif

static const char kBoardTag[] = "SAMI-BOARD:" SAMI_BOARD_NAME;
static constexpr size_t kBoardPrefixLen = 11;  // "SAMI-BOARD:"

// Older builds have no tag. The X3 ones are told apart by the X3 display
// driver's start-up message. Stored shifted by one so that this needle isn't
// itself found in every new firmware.
static const char kX3NeedleShifted[] = "Y4!qbofm!sfbez";  // "X3 panel ready"
static constexpr size_t kX3NeedleLen = sizeof(kX3NeedleShifted) - 1;

const char* this_board_name() {
  return kBoardTag + kBoardPrefixLen;
}

std::string board_display_name(const std::string& board) {
  if (board == "x4")
    return "X4";
  if (board == "x3")
    return "X3";
  if (board == "x4c")
    return "X4 Classic";
  if (board == "x4pro")
    return "X4 Pro";
  if (board == "picco")
    return "Boox Picco";
  return board;
}

std::string chip_display_name(uint16_t chip_id) {
  switch (chip_id) {
    case 0x0000:
      return "ESP32";
    case 0x0002:
      return "ESP32-S2";
    case kChipIdEsp32C3:
      return "ESP32-C3";
    case kChipIdEsp32S3:
      return "ESP32-S3";
    case 0x000C:
      return "ESP32-C2";
    case 0x000D:
      return "ESP32-C6";
    case 0x0010:
      return "ESP32-H2";
    default: {
      char b[16];
      std::snprintf(b, sizeof(b), "chip %u", static_cast<unsigned>(chip_id));
      return b;
    }
  }
}

// ---------------------------------------------------------------------------
// SHA-256 (FIPS 180-4). Small and portable: runs the same in the unit tests
// and on the reader.
// ---------------------------------------------------------------------------
static const uint32_t kK[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

static inline uint32_t rotr(uint32_t x, int n) {
  return (x >> n) | (x << (32 - n));
}

void Sha256::reset() {
  static const uint32_t init[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                   0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  std::memcpy(h_, init, sizeof(h_));
  buf_len_ = 0;
  total_ = 0;
}

void Sha256::block_(const uint8_t* p) {
  uint32_t w[64];
  for (int i = 0; i < 16; ++i)
    w[i] = (uint32_t(p[i * 4]) << 24) | (uint32_t(p[i * 4 + 1]) << 16) | (uint32_t(p[i * 4 + 2]) << 8) |
           uint32_t(p[i * 4 + 3]);
  for (int i = 16; i < 64; ++i) {
    const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
    const uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
    w[i] = w[i - 16] + s0 + w[i - 7] + s1;
  }
  uint32_t a = h_[0], b = h_[1], c = h_[2], d = h_[3], e = h_[4], f = h_[5], g = h_[6], h = h_[7];
  for (int i = 0; i < 64; ++i) {
    const uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
    const uint32_t ch = (e & f) ^ (~e & g);
    const uint32_t t1 = h + S1 + ch + kK[i] + w[i];
    const uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
    const uint32_t mj = (a & b) ^ (a & c) ^ (b & c);
    const uint32_t t2 = S0 + mj;
    h = g;
    g = f;
    f = e;
    e = d + t1;
    d = c;
    c = b;
    b = a;
    a = t1 + t2;
  }
  h_[0] += a;
  h_[1] += b;
  h_[2] += c;
  h_[3] += d;
  h_[4] += e;
  h_[5] += f;
  h_[6] += g;
  h_[7] += h;
}

void Sha256::update(const uint8_t* data, size_t len) {
  total_ += len;
  if (buf_len_ > 0) {
    const size_t take = std::min(len, sizeof(buf_) - buf_len_);
    std::memcpy(buf_ + buf_len_, data, take);
    buf_len_ += take;
    data += take;
    len -= take;
    if (buf_len_ == sizeof(buf_)) {
      block_(buf_);
      buf_len_ = 0;
    }
  }
  while (len >= 64) {
    block_(data);
    data += 64;
    len -= 64;
  }
  if (len > 0) {
    std::memcpy(buf_, data, len);
    buf_len_ = len;
  }
}

void Sha256::finish(uint8_t out[32]) {
  const uint64_t bits = total_ * 8;
  const uint8_t pad80 = 0x80;
  const uint8_t zero = 0;
  update(&pad80, 1);
  while (buf_len_ != 56)
    update(&zero, 1);
  uint8_t len_be[8];
  for (int i = 0; i < 8; ++i)
    len_be[i] = static_cast<uint8_t>(bits >> (56 - 8 * i));
  update(len_be, 8);
  for (int i = 0; i < 8; ++i) {
    out[i * 4] = static_cast<uint8_t>(h_[i] >> 24);
    out[i * 4 + 1] = static_cast<uint8_t>(h_[i] >> 16);
    out[i * 4 + 2] = static_cast<uint8_t>(h_[i] >> 8);
    out[i * 4 + 3] = static_cast<uint8_t>(h_[i]);
  }
}

// ---------------------------------------------------------------------------
// FirmwareImageCheck
// ---------------------------------------------------------------------------

static uint32_t rd32(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

static std::string c_string(const uint8_t* p, size_t max) {
  size_t n = 0;
  while (n < max && p[n] != 0)
    ++n;
  std::string s(reinterpret_cast<const char*>(p), n);
  for (char& c : s)
    if (static_cast<unsigned char>(c) < 0x20 || static_cast<unsigned char>(c) > 0x7e)
      c = '?';
  return s;
}

const char* FirmwareImageCheck::describe(Result r) {
  switch (r) {
    case Result::Ok:
      return "OK";
    case Result::NotFirmware:
      return "Not a firmware file";
    case Result::Truncated:
      return "The file is incomplete";
    case Result::BadSegments:
      return "The file is damaged";
    case Result::ChecksumMismatch:
      return "The file is damaged (checksum)";
    case Result::HashMismatch:
      return "The file is damaged (SHA-256)";
    case Result::WrongChip:
      return "Made for a different chip";
    case Result::TooBig:
      return "Too big for the firmware slot";
  }
  return "?";
}

void FirmwareImageCheck::scan_(const uint8_t* p, size_t n) {
  for (size_t i = 0; i < n; ++i) {
    const char c = static_cast<char>(p[i]);

    // "SAMI-BOARD:<name>"
    if (!tag_done_) {
      if (tag_capture_) {
        const bool name_char = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
        if (name_char && sami_board_.size() < kMaxBoardLen) {
          sami_board_ += c;
        } else {
          tag_capture_ = false;
          if (!sami_board_.empty())
            tag_done_ = true;  // first complete tag wins
          tag_match_ = 0;
        }
      } else if (c == kBoardTag[tag_match_]) {
        if (++tag_match_ == kBoardPrefixLen)
          tag_capture_ = true;
      } else {
        tag_match_ = (c == kBoardTag[0]) ? 1 : 0;
      }
    }

    // "X3 panel ready" (older builds)
    if (!has_x3_driver_) {
      if (c == static_cast<char>(kX3NeedleShifted[x3_match_] - 1)) {
        if (++x3_match_ == kX3NeedleLen)
          has_x3_driver_ = true;
      } else {
        x3_match_ = (c == static_cast<char>(kX3NeedleShifted[0] - 1)) ? 1 : 0;
      }
    }
  }
}

void FirmwareImageCheck::capture_desc_(const uint8_t* p, size_t n) {
  if (seg_index_ != 0 || desc_len_ >= sizeof(desc_))
    return;
  const size_t take = std::min(n, sizeof(desc_) - desc_len_);
  std::memcpy(desc_ + desc_len_, p, take);
  desc_len_ += take;
  if (desc_len_ == sizeof(desc_) && rd32(desc_) == 0xABCD5432u) {
    version_ = c_string(desc_ + 16, 32);
    project_name_ = c_string(desc_ + 48, 32);
  }
}

void FirmwareImageCheck::feed(const uint8_t* data, size_t len) {
  scan_(data, len);
  while (len > 0 && !failed_) {
    switch (stage_) {
      case Stage::Header: {
        const size_t take = std::min(len, sizeof(hdr_) - hdr_len_);
        std::memcpy(hdr_ + hdr_len_, data, take);
        sha_.update(data, take);
        hdr_len_ += take;
        total_ += take;
        data += take;
        len -= take;
        if (hdr_len_ == sizeof(hdr_)) {
          if (hdr_[0] != 0xE9) {
            failed_ = true;
            fail_result_ = Result::NotFirmware;
            break;
          }
          seg_count_ = hdr_[1];
          chip_id_ = static_cast<uint16_t>(hdr_[12] | (hdr_[13] << 8));
          hash_appended_ = hdr_[23] == 1;
          if (seg_count_ == 0 || seg_count_ > kMaxSegments) {
            failed_ = true;
            fail_result_ = Result::BadSegments;
            break;
          }
          stage_ = Stage::SegHeader;
        }
        break;
      }
      case Stage::SegHeader: {
        const size_t take = std::min(len, sizeof(seg_hdr_) - seg_hdr_len_);
        std::memcpy(seg_hdr_ + seg_hdr_len_, data, take);
        sha_.update(data, take);
        seg_hdr_len_ += take;
        total_ += take;
        data += take;
        len -= take;
        if (seg_hdr_len_ == sizeof(seg_hdr_)) {
          seg_left_ = rd32(seg_hdr_ + 4);
          // No app segment is anywhere near 16 MB; a bigger length means the
          // table is garbage.
          if (seg_left_ > 16u * 1024 * 1024) {
            failed_ = true;
            fail_result_ = Result::BadSegments;
            break;
          }
          seg_hdr_len_ = 0;
          stage_ = seg_left_ > 0 ? Stage::SegData : Stage::SegHeader;
          if (seg_left_ == 0 && ++seg_index_ == seg_count_)
            stage_ = Stage::Padding;
        }
        break;
      }
      case Stage::SegData: {
        const size_t take = std::min<size_t>(len, seg_left_);
        capture_desc_(data, take);
        uint8_t x = checksum_;
        for (size_t i = 0; i < take; ++i)
          x ^= data[i];
        checksum_ = x;
        sha_.update(data, take);
        seg_left_ -= static_cast<uint32_t>(take);
        total_ += take;
        data += take;
        len -= take;
        if (seg_left_ == 0) {
          if (++seg_index_ == seg_count_)
            stage_ = Stage::Padding;
          else
            stage_ = Stage::SegHeader;
        }
        break;
      }
      case Stage::Padding: {
        // Zero bytes until the checksum lands on the last byte of a 16-byte
        // block, i.e. until (offset + 1) % 16 == 0.
        while (len > 0 && (total_ + 1) % 16 != 0) {
          sha_.update(data, 1);
          ++total_;
          ++data;
          --len;
        }
        if ((total_ + 1) % 16 == 0)
          stage_ = Stage::Checksum;
        break;
      }
      case Stage::Checksum: {
        stored_checksum_ = data[0];
        sha_.update(data, 1);
        ++total_;
        ++data;
        --len;
        image_end_ = total_;
        stage_ = hash_appended_ ? Stage::Hash : Stage::Trailing;
        break;
      }
      case Stage::Hash: {
        const size_t take = std::min(len, sizeof(stored_hash_) - hash_len_);
        std::memcpy(stored_hash_ + hash_len_, data, take);
        hash_len_ += take;
        total_ += take;
        data += take;
        len -= take;
        if (hash_len_ == sizeof(stored_hash_)) {
          image_end_ = total_;
          stage_ = Stage::Trailing;
        }
        break;
      }
      case Stage::Trailing:
        // Data after the image (older Sami builds append their fonts here).
        total_ += len;
        len = 0;
        break;
    }
  }
  if (failed_)
    total_ += len;
}

FirmwareImageCheck::Result FirmwareImageCheck::finish(uint16_t expected_chip, size_t slot_size) {
  if (failed_)
    return fail_result_;
  if (stage_ != Stage::Trailing)
    return stage_ == Stage::Header && total_ < 1 ? Result::NotFirmware : Result::Truncated;
  if (chip_id_ != expected_chip)
    return Result::WrongChip;
  if (stored_checksum_ != checksum_)
    return Result::ChecksumMismatch;
  if (hash_appended_) {
    uint8_t digest[32];
    sha_.finish(digest);
    if (std::memcmp(digest, stored_hash_, sizeof(digest)) != 0)
      return Result::HashMismatch;
  }
  if (slot_size > 0 && total_ > slot_size)
    return Result::TooBig;
  return Result::Ok;
}

std::string FirmwareImageCheck::sami_board() const {
  if (!sami_board_.empty())
    return sami_board_;
  if (is_sami_or_microreader() && chip_id_ == kChipIdEsp32C3)
    return has_x3_driver_ ? "x3" : "x4";
  return {};
}

}  // namespace microreader
