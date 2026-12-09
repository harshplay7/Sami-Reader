#include "FirmwareScreen.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <memory>
#include <new>

#include "../Application.h"

#ifdef ESP_PLATFORM
#include <dirent.h>
#include <sys/stat.h>

#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_rom_crc.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"
#define FW_LOGI(fmt, ...) ESP_LOGI("firmware", fmt, ##__VA_ARGS__)
#define FW_LOGE(fmt, ...) ESP_LOGE("firmware", fmt, ##__VA_ARGS__)
#else
#include <filesystem>
#define FW_LOGI(fmt, ...) (void)0
#define FW_LOGE(fmt, ...) (void)0
#endif

namespace microreader {

static constexpr size_t kChunk = 4096;

#ifdef ESP_PLATFORM
static constexpr uint16_t kThisChip = CONFIG_IDF_FIRMWARE_CHIP_ID;
#else
static constexpr uint16_t kThisChip = kChipIdEsp32C3;
#endif

static bool ends_with_bin(const std::string& name) {
  if (name.size() <= 4)
    return false;
  std::string ext = name.substr(name.size() - 4);
  for (char& c : ext)
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return ext == ".bin";
}

static std::string size_label(size_t bytes) {
  char b[24];
  std::snprintf(b, sizeof(b), "%.1f MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
  return b;
}

std::string FirmwareScreen::sd_root_() const {
  if (app_ && app_->main_menu() && app_->main_menu()->has_books_dir())
    return app_->main_menu()->books_dir();
  return "/sdcard";
}

void FirmwareScreen::stop() {
  stage_ = Stage::List;
  files_.clear();
  sizes_.clear();
  free_items_storage();
}

void FirmwareScreen::on_back() {
  if (stage_ != Stage::List) {
    stage_ = Stage::List;
    restart();
    return;
  }
  ListMenuScreen::on_back();
}

void FirmwareScreen::show_message_(const std::string& title, const std::string& line1, const std::string& line2,
                                   const std::string& line3) {
  stage_ = Stage::Message;
  msg_title_ = title;
  msg1_ = line1;
  msg2_ = line2;
  msg3_ = line3;
  restart();
}

void FirmwareScreen::list_files_() {
  files_.clear();
  sizes_.clear();
  const std::string root = sd_root_();
#ifdef ESP_PLATFORM
  DIR* d = opendir(root.c_str());
  if (d) {
    struct dirent* ent;
    while ((ent = readdir(d)) != nullptr) {
      if (ent->d_name[0] == '.' || ent->d_type == DT_DIR)
        continue;
      std::string name = ent->d_name;
      if (!ends_with_bin(name))
        continue;
      struct stat st {};
      if (stat((root + "/" + name).c_str(), &st) != 0)
        continue;
      files_.push_back(name);
      sizes_.push_back(static_cast<size_t>(st.st_size));
    }
    closedir(d);
  }
#else
  std::error_code ec;
  for (const auto& e : std::filesystem::directory_iterator(root, ec)) {
    if (!e.is_regular_file())
      continue;
    std::string name = e.path().filename().string();
    if (name.empty() || name[0] == '.' || !ends_with_bin(name))
      continue;
    files_.push_back(name);
    sizes_.push_back(static_cast<size_t>(e.file_size()));
  }
#endif
  // Alphabetical, keeping sizes in step.
  std::vector<size_t> order(files_.size());
  for (size_t i = 0; i < order.size(); ++i)
    order[i] = i;
  std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return files_[a] < files_[b]; });
  std::vector<std::string> f2;
  std::vector<size_t> s2;
  for (size_t i : order) {
    f2.push_back(files_[i]);
    s2.push_back(sizes_[i]);
  }
  files_.swap(f2);
  sizes_.swap(s2);
}

void FirmwareScreen::on_start() {
  clear_items();
  subtitle_.clear();
  subtitle2_.clear();
  subtitle3_.clear();
  idx_first_file_ = idx_install_ = idx_cancel_ = -1;
  set_alignment_left(false);

  switch (stage_) {
    case Stage::List: {
      title_ = "Install Firmware";
      list_files_();
      subtitle_ = "Pick a .bin file from the";
      subtitle2_ = "top folder of the SD card";
      subtitle3_ = "(Wi-Fi Transfer can put it there)";
      if (files_.empty()) {
        add_item("No .bin files found");
      } else {
        idx_first_file_ = count();
        for (size_t i = 0; i < files_.size(); ++i)
          add_item(files_[i] + "  \xc2\xb7  " + size_label(sizes_[i]));
      }
      break;
    }
    case Stage::Confirm:
      title_ = "Install this firmware?";
      subtitle_ = info1_;
      subtitle2_ = info2_;
      subtitle3_ = info3_;
      idx_cancel_ = count();
      add_item("Cancel");
      idx_install_ = count();
      add_item("Install and restart");
      set_selected(idx_cancel_);
      break;
    case Stage::Message:
      title_ = msg_title_.c_str();
      subtitle_ = msg1_;
      subtitle2_ = msg2_;
      subtitle3_ = msg3_;
      add_item("Back");
      break;
  }
}

void FirmwareScreen::on_select(int index) {
  switch (stage_) {
    case Stage::List:
      if (idx_first_file_ >= 0 && index >= idx_first_file_ &&
          index - idx_first_file_ < static_cast<int>(files_.size())) {
        const size_t i = static_cast<size_t>(index - idx_first_file_);
        chosen_name_ = files_[i];
        chosen_size_ = sizes_[i];
        chosen_path_ = sd_root_() + "/" + chosen_name_;
        check_file_(chosen_path_);
      }
      return;
    case Stage::Confirm:
      if (index == idx_install_)
        install_();
      else if (index == idx_cancel_)
        on_back();
      return;
    case Stage::Message:
      on_back();
      return;
  }
}

// Size of the slot the firmware would go into (0 if unknown).
static size_t target_slot_size() {
#ifdef ESP_PLATFORM
  const esp_partition_t* target = esp_ota_get_next_update_partition(nullptr);
  return target ? target->size : 0;
#else
  return 0;
#endif
}

void FirmwareScreen::check_file_(const std::string& path) {
  if (!buf_ || !runtime_)
    return;
  const std::string me = board_display_name(this_board_name());

  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) {
    show_message_("Can't install", "Couldn't open the file");
    return;
  }
  std::unique_ptr<uint8_t[]> chunk(new (std::nothrow) uint8_t[kChunk]);
  if (!chunk) {
    std::fclose(f);
    show_message_("Can't install", "Not enough memory");
    return;
  }

  buf_->sync_bw_ram();
  FirmwareImageCheck check;
  size_t done = 0;
  int last_pct = -1;
  bool read_error = false;
  for (;;) {
    const size_t n = std::fread(chunk.get(), 1, kChunk, f);
    if (n == 0) {
      read_error = std::ferror(f) != 0;
      break;
    }
    check.feed(chunk.get(), n);
    done += n;
    const int pct = chosen_size_ ? static_cast<int>(done * 100 / chosen_size_) : 0;
    if (pct / 5 != last_pct / 5) {
      buf_->show_loading("Checking...", pct);
      last_pct = pct;
    }
    runtime_->yield();
  }
  std::fclose(f);
  buf_->reset_after_scratch(true);

  if (read_error) {
    show_message_("Can't install", "Couldn't read the file");
    return;
  }

  const size_t slot = target_slot_size();
  const auto result = check.finish(kThisChip, slot);
  if (result != FirmwareImageCheck::Result::Ok) {
    std::string why = FirmwareImageCheck::describe(result);
    std::string detail;
    if (result == FirmwareImageCheck::Result::WrongChip)
      detail = "It's for an " + chip_display_name(check.chip_id()) + " chip";
    else if (result == FirmwareImageCheck::Result::TooBig)
      detail = size_label(check.total_bytes()) + ", the slot holds " + size_label(slot);
    else if (result != FirmwareImageCheck::Result::NotFirmware)
      detail = "Download it again";
    show_message_("Can't install", why, detail);
    return;
  }

  // Sami builds say which reader they're for: refuse another reader's build
  // (it would start with a scrambled or blank screen).
  const std::string board = check.sami_board();
  if (!board.empty() && board != this_board_name()) {
    show_message_("Wrong reader", "This is Sami for the " + board_display_name(board),
                  "This reader is an " + me, "Get the " + me + " file instead");
    return;
  }

  const std::string ver = check.version().empty() ? std::string("unknown version") : check.version();
  info1_ = chosen_name_;
  if (!board.empty()) {
    info2_ = "Sami for the " + board_display_name(board);
    info3_ = ver;
  } else {
    const std::string proj = check.project_name().empty() ? std::string("Unknown") : check.project_name();
    info2_ = proj + " " + ver;
    info3_ = "Not Sami: is it for the " + me + "?";
  }
  stage_ = Stage::Confirm;
  restart();
}

#ifdef ESP_PLATFORM
// Point the boot record (otadata) at `target`, the way ESP-IDF's
// esp_ota_set_boot_partition() does, minus its image check (which maps the
// image into memory; we've already checked the slot by reading it back).
//
// otadata holds two 32-byte entries, one per 4 KB sector. The bootloader
// starts the slot of the valid entry with the higher sequence number:
// slot = (seq - 1) % number_of_slots. We write a higher sequence number for
// `target` into the sector that does NOT hold the entry in use, so if power
// fails part-way the old entry still stands and the reader starts as before.
namespace {
struct OtaEntry {
  uint32_t seq;
  uint8_t label[20];
  uint32_t state;
  uint32_t crc;
};
static_assert(sizeof(OtaEntry) == 32, "otadata entry is 32 bytes");

bool ota_entry_valid(const OtaEntry& e) {
  return e.seq != UINT32_MAX && e.crc == esp_rom_crc32_le(UINT32_MAX, reinterpret_cast<const uint8_t*>(&e.seq), 4);
}

int count_ota_slots() {
  int n = 0;
  esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_ANY, nullptr);
  for (; it; it = esp_partition_next(it)) {
    const esp_partition_t* p = esp_partition_get(it);
    if (p->subtype >= ESP_PARTITION_SUBTYPE_APP_OTA_MIN && p->subtype < ESP_PARTITION_SUBTYPE_APP_OTA_MAX)
      ++n;
  }
  esp_partition_iterator_release(it);
  return n;
}
}  // namespace

static esp_err_t write_boot_record(const esp_partition_t* target) {
  const esp_partition_t* otadata =
      esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_OTA, nullptr);
  if (!otadata || otadata->size < 2 * 0x1000)
    return ESP_ERR_NOT_FOUND;
  const int slots = count_ota_slots();
  const int index = static_cast<int>(target->subtype) - static_cast<int>(ESP_PARTITION_SUBTYPE_APP_OTA_MIN);
  if (slots < 2 || index < 0 || index >= slots)
    return ESP_ERR_INVALID_ARG;

  OtaEntry e[2];
  for (int s = 0; s < 2; ++s) {
    esp_err_t err = esp_partition_read(otadata, s * 0x1000, &e[s], sizeof(OtaEntry));
    if (err != ESP_OK)
      return err;
  }
  const bool v0 = ota_entry_valid(e[0]), v1 = ota_entry_valid(e[1]);
  int active = -1;
  if (v0 && v1)
    active = e[0].seq >= e[1].seq ? 0 : 1;
  else if (v0)
    active = 0;
  else if (v1)
    active = 1;
  const uint32_t max_seq = active >= 0 ? e[active].seq : 0;

  uint32_t seq = max_seq + 1;
  while (static_cast<int>((seq - 1) % static_cast<uint32_t>(slots)) != index)
    ++seq;
  const int sector = active == 0 ? 1 : 0;

  OtaEntry ne;
  std::memset(&ne, 0xFF, sizeof(ne));
  ne.seq = seq;
  ne.state = UINT32_MAX;  // ESP_OTA_IMG_UNDEFINED, as IDF writes without rollback
  ne.crc = esp_rom_crc32_le(UINT32_MAX, reinterpret_cast<const uint8_t*>(&ne.seq), 4);

  FW_LOGI("boot record: active sector %d seq %lu -> sector %d seq %lu (%s)", active, (unsigned long)max_seq, sector,
          (unsigned long)seq, target->label);
  esp_err_t err = esp_partition_erase_range(otadata, sector * 0x1000, 0x1000);
  if (err != ESP_OK)
    return err;
  err = esp_partition_write(otadata, sector * 0x1000, &ne, sizeof(ne));
  if (err != ESP_OK)
    return err;
  OtaEntry back;
  err = esp_partition_read(otadata, sector * 0x1000, &back, sizeof(back));
  if (err != ESP_OK)
    return err;
  if (std::memcmp(&back, &ne, sizeof(ne)) != 0)
    return ESP_FAIL;
  return ESP_OK;
}
#endif

void FirmwareScreen::install_() {
  if (!buf_ || !runtime_)
    return;
  const auto batt = runtime_->battery_percentage();
  if (batt && *batt < kMinBatteryPct) {
    char b[48];
    std::snprintf(b, sizeof(b), "The battery is at %u%%", static_cast<unsigned>(*batt));
    show_message_("Charge first", b, "Charge to 20% and try again");
    return;
  }

#ifndef ESP_PLATFORM
  show_message_("Not here", "Only works on the reader");
#else
  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* target = esp_ota_get_next_update_partition(nullptr);
  if (!running || !target || target->address == running->address) {
    show_message_("Can't install", "No second firmware slot");
    return;
  }
  if (chosen_size_ == 0 || chosen_size_ > target->size) {
    show_message_("Can't install", "Too big for the firmware slot");
    return;
  }
  FW_LOGI("installing %s (%u bytes) into %s @0x%lx (running %s)", chosen_path_.c_str(),
          (unsigned)chosen_size_, target->label, (unsigned long)target->address, running->label);

  std::unique_ptr<uint8_t[]> chunk(new (std::nothrow) uint8_t[kChunk]);
  FILE* f = chunk ? std::fopen(chosen_path_.c_str(), "rb") : nullptr;
  if (!f) {
    show_message_("Can't install", chunk ? "Couldn't open the file" : "Not enough memory");
    return;
  }

  buf_->sync_bw_ram();
  buf_->show_loading("Installing...", 0);

  // 1. Copy the file into the other slot. Erase in 64 KB blocks as we go.
  //    The file is checked again as it's copied (in case the card returns
  //    something different this time), and hashed whole.
  static constexpr size_t kEraseBlock = 64 * 1024;
  FirmwareImageCheck write_check;
  Sha256 file_sha;
  size_t off = 0;
  int last_pct = -1;
  esp_err_t err = ESP_OK;
  const char* fail = nullptr;
  while (off < chosen_size_) {
    if (off % kEraseBlock == 0) {
      size_t len = std::min(kEraseBlock, chosen_size_ - off);
      len = (len + 0xFFF) & ~static_cast<size_t>(0xFFF);
      err = esp_partition_erase_range(target, off, len);
      if (err != ESP_OK) {
        fail = "Erasing the slot failed";
        break;
      }
    }
    const size_t want = std::min(kChunk, chosen_size_ - off);
    const size_t n = std::fread(chunk.get(), 1, want, f);
    if (n != want) {
      fail = "Reading the file failed";
      break;
    }
    write_check.feed(chunk.get(), n);
    file_sha.update(chunk.get(), n);
    err = esp_partition_write(target, off, chunk.get(), n);
    if (err != ESP_OK) {
      fail = "Writing the slot failed";
      break;
    }
    off += n;
    const int pct = static_cast<int>(off * 70 / chosen_size_);
    if (pct / 2 != last_pct / 2) {
      buf_->show_loading("Installing...", pct);
      last_pct = pct;
    }
    runtime_->yield();
  }
  std::fclose(f);
  if (!fail && write_check.finish(kThisChip, target->size) != FirmwareImageCheck::Result::Ok)
    fail = "The file changed while copying";

  // 2. Read the slot back and check it again, independently of the file.
  if (!fail) {
    FirmwareImageCheck flash_check;
    Sha256 flash_sha;
    size_t pos = 0;
    while (pos < chosen_size_) {
      const size_t n = std::min(kChunk, chosen_size_ - pos);
      err = esp_partition_read(target, pos, chunk.get(), n);
      if (err != ESP_OK) {
        fail = "Reading the slot back failed";
        break;
      }
      flash_check.feed(chunk.get(), n);
      flash_sha.update(chunk.get(), n);
      pos += n;
      const int pct = 70 + static_cast<int>(pos * 28 / chosen_size_);
      if (pct / 2 != last_pct / 2) {
        buf_->show_loading("Verifying...", pct);
        last_pct = pct;
      }
      runtime_->yield();
    }
    if (!fail) {
      uint8_t a[32], b[32];
      file_sha.finish(a);
      flash_sha.finish(b);
      if (flash_check.finish(kThisChip, target->size) != FirmwareImageCheck::Result::Ok ||
          std::memcmp(a, b, sizeof(a)) != 0)
        fail = "The copy doesn't match the file";
    }
  }

  // 3. Only now switch the boot record to it, and restart.
  if (!fail) {
    err = write_boot_record(target);
    if (err != ESP_OK)
      fail = "Couldn't write the boot record";
  }

  if (fail) {
    FW_LOGE("install failed: %s (%s)", fail, esp_err_to_name(err));
    buf_->reset_after_scratch(true);
    show_message_("Install failed", fail, "Nothing changed: Sami still", "starts as before");
    return;
  }

  FW_LOGI("installed into %s, restarting", target->label);
  buf_->show_loading("Restarting...", 100);
  vTaskDelay(pdMS_TO_TICKS(1500));
  esp_restart();
#endif
}

}  // namespace microreader
