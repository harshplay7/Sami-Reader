#pragma once

#include <string>
#include <vector>

#include "../firmware/FirmwareImage.h"
#include "ListMenuScreen.h"

namespace microreader {

// Settings → Install Firmware: install a firmware file from the SD card into
// the reader's other firmware slot, without a USB cable. For readers whose
// USB port can't be used for flashing, and for switching to another firmware
// (or updating Sami) from a phone via Wi-Fi Transfer.
//
//   1. Lists the .bin files in the top folder of the SD card.
//   2. Picking one reads the whole file and checks it (FirmwareImageCheck):
//      chip, segment table, checksum, SHA-256, slot size, and for Sami builds
//      which reader they're for. Another reader's Sami build is refused.
//   3. Asks to confirm, then copies it into the other slot, reads the slot
//      back and checks it again, and only then points the boot record at it
//      and restarts. Until that last step the reader still starts Sami, so a
//      failure or a flat battery part-way through changes nothing.
//
// The running firmware and the bootloader are never written. The other slot
// is never memory-mapped (that hung a real X3), and the boot record is
// written the way ESP-IDF's esp_ota_set_boot_partition() writes it, without
// its image verification step, which needs that mapping; the read-back check
// above replaces it.
class FirmwareScreen final : public ListMenuScreen {
 public:
  const char* name() const override {
    return "Install Firmware";
  }
  void stop() override;
  void update(const ButtonState& buttons, DrawBuffer& buf, IRuntime& runtime) override {
    buf_ = &buf;
    runtime_ = &runtime;
    ListMenuScreen::update(buttons, buf, runtime);
  }

  // Minimum battery to start an install.
  static constexpr int kMinBatteryPct = 20;

 protected:
  void on_start() override;
  void on_select(int index) override;
  void on_back() override;

 private:
  enum class Stage : uint8_t { List, Confirm, Message };

  void list_files_();
  void check_file_(const std::string& path);
  void install_();
  void show_message_(const std::string& title, const std::string& line1, const std::string& line2 = {},
                     const std::string& line3 = {});
  std::string sd_root_() const;

  Stage stage_ = Stage::List;
  std::vector<std::string> files_;  // names in the SD root
  std::vector<size_t> sizes_;
  int idx_first_file_ = -1;

  // Confirm stage.
  std::string chosen_path_;
  std::string chosen_name_;
  size_t chosen_size_ = 0;
  std::string info1_, info2_, info3_;
  int idx_install_ = -1;
  int idx_cancel_ = -1;

  // Message stage.
  std::string msg_title_;
  std::string msg1_, msg2_, msg3_;

  DrawBuffer* buf_ = nullptr;
  IRuntime* runtime_ = nullptr;
};

}  // namespace microreader
