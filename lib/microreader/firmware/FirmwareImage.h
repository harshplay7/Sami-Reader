#pragma once

// Checks a firmware file before Sami installs it into the reader's other
// firmware slot (Settings → Install Firmware).
//
// The file is an ESP-IDF app image: a 24-byte header, up to 16 segments
// (8-byte header + data each), zero padding, a one-byte XOR checksum and,
// usually, a SHA-256 of everything up to the checksum. FirmwareImageCheck
// walks that structure as the bytes stream past, so neither the file nor the
// flash copy ever needs to be held in RAM or memory-mapped (mapping the other
// slot is what hung a real X3 when switching slots from the reader).
//
// It also reads, for display and for refusing the wrong reader's build:
//   - the app description (project name and version) at the start of the
//     first segment;
//   - Sami's board tag ("SAMI-BOARD:x3"), which every Sami build carries;
//   - for older Sami/Microreader builds without the tag, whether the X3
//     display driver is in it.

#include <cstddef>
#include <cstdint>
#include <string>

namespace microreader {

// ESP-IDF chip ids from the image header.
static constexpr uint16_t kChipIdEsp32C3 = 0x0005;
static constexpr uint16_t kChipIdEsp32S3 = 0x0009;

// This build's board name: "x4", "x3", "x4c", "x4pro" or "picco".
const char* this_board_name();
// "X3" for "x3", "Boox Picco" for "picco", and so on; the name itself if unknown.
std::string board_display_name(const std::string& board);
// "ESP32-C3" for kChipIdEsp32C3, and so on.
std::string chip_display_name(uint16_t chip_id);

class Sha256 {
 public:
  Sha256() {
    reset();
  }
  void reset();
  void update(const uint8_t* data, size_t len);
  void finish(uint8_t out[32]);

 private:
  void block_(const uint8_t* p);
  uint32_t h_[8];
  uint8_t buf_[64];
  size_t buf_len_ = 0;
  uint64_t total_ = 0;
};

class FirmwareImageCheck {
 public:
  enum class Result : uint8_t {
    Ok,
    NotFirmware,       // doesn't start like an ESP app image
    Truncated,         // ends before the image does
    BadSegments,       // segment table makes no sense
    ChecksumMismatch,  // damaged
    HashMismatch,      // damaged
    WrongChip,         // built for a different chip
    TooBig,            // larger than the firmware slot
  };

  static constexpr size_t kMaxSegments = 16;
  static constexpr size_t kMaxBoardLen = 15;

  void feed(const uint8_t* data, size_t len);
  // Call after the last feed(). slot_size: size of the slot it would go into
  // (0 = don't check). expected_chip: this reader's chip id.
  Result finish(uint16_t expected_chip, size_t slot_size);

  // Available after finish() (most of it as soon as the bytes went past).
  uint16_t chip_id() const {
    return chip_id_;
  }
  bool hash_appended() const {
    return hash_appended_;
  }
  size_t total_bytes() const {
    return total_;
  }
  // Bytes of the image proper (through the hash); the file may be longer.
  size_t image_bytes() const {
    return image_end_;
  }
  const std::string& project_name() const {
    return project_name_;
  }
  const std::string& version() const {
    return version_;
  }
  // Board from the "SAMI-BOARD:" tag; empty if the image has none.
  const std::string& sami_board_tag() const {
    return sami_board_;
  }
  // Best guess at which reader a Sami/Microreader image is for: the tag, or
  // for older builds ("microreader2" on an ESP32-C3) "x3" if the X3 display
  // driver is in it and "x4" if not. Empty for other firmware.
  std::string sami_board() const;
  bool is_sami_or_microreader() const {
    return project_name_ == "microreader2";
  }

  static const char* describe(Result r);

 private:
  enum class Stage : uint8_t { Header, SegHeader, SegData, Padding, Checksum, Hash, Trailing };

  void scan_(const uint8_t* p, size_t n);
  void capture_desc_(const uint8_t* p, size_t n);

  Stage stage_ = Stage::Header;
  bool failed_ = false;
  Result fail_result_ = Result::Ok;

  uint8_t hdr_[24] = {};
  size_t hdr_len_ = 0;
  uint8_t seg_hdr_[8] = {};
  size_t seg_hdr_len_ = 0;
  uint32_t seg_left_ = 0;
  size_t seg_count_ = 0;
  size_t seg_index_ = 0;
  uint8_t checksum_ = 0xEF;
  uint8_t stored_checksum_ = 0;
  uint8_t stored_hash_[32] = {};
  size_t hash_len_ = 0;
  bool hash_appended_ = false;
  uint16_t chip_id_ = 0;
  size_t total_ = 0;
  size_t image_end_ = 0;
  Sha256 sha_;

  // App description: first 112 bytes of segment 0's data.
  uint8_t desc_[112] = {};
  size_t desc_len_ = 0;
  std::string project_name_;
  std::string version_;

  // Needle matching (streams across feed() calls).
  size_t tag_match_ = 0;
  bool tag_capture_ = false;
  bool tag_done_ = false;
  std::string sami_board_;
  size_t x3_match_ = 0;
  bool has_x3_driver_ = false;
};

}  // namespace microreader
