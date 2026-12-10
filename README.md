# Sami

**Free, open-source firmware for the Xteink X4 and Xteink X3 e-readers (and, experimentally, the X4 Classic, X4 Pro and Boox Picco), built on [Microreader](https://github.com/CidVonHighwind/microreader)** — so it's super fast — with a cover home page of your last nine books, reading statistics and a daily goal, sleep screens that change every night, four built-in reading fonts and Wi-Fi book transfer from any phone or computer.

![Sami on the Xteink X4: cover home page with nine books, Reading Stats, book-cover sleep screen and a page in Literata](images/sami/hero.png)

<p align="center">
  <a href="../../releases/latest/download/sami-firmware.bin"><b>⬇ Download for Xteink X4</b></a>
  &nbsp;·&nbsp;
  <a href="../../releases/latest/download/sami-firmware-x3.bin"><b>⬇ Download for Xteink X3</b></a>
  &nbsp;·&nbsp;
  <a href="../../releases/latest/download/sami-firmware-x4c.bin"><b>⬇ X4 Classic (experimental)</b></a>
  &nbsp;·&nbsp;
  <a href="../../releases/latest/download/sami-firmware-x4pro.bin"><b>⬇ X4 Pro (experimental)</b></a>
  &nbsp;·&nbsp;
  <a href="../../releases/latest/download/sami-firmware-picco.bin"><b>⬇ Boox Picco (experimental)</b></a>
  &nbsp;·&nbsp;
  <a href="../../releases">All releases</a>
  &nbsp;·&nbsp;
  <a href="#installing">How to install</a>
</p>

> [!NOTE]
> **New in Build 14:** an experimental version for the **Boox Picco**, with touch — not yet tried on a real one, so testers are very welcome. It replaces the Boox firmware, so read [Installing on the Boox Picco](#installing-on-the-boox-picco) first. Build 13 added the **Xteink X4 Pro**. Nothing changes on the X4, X3, X4 Classic or X4 Pro.

---

## About

Sami is custom firmware for the Xteink e-readers, built on top of [Microreader](https://github.com/CidVonHighwind/microreader) by CidVonHighwind. Microreader set out to do one thing very well — render EPUBs beautifully on a small e-ink screen, quickly, and stay out of the way — and Sami keeps that core exactly as it is. That's why it's so fast: a book is converted once, the first time you open it, and from then on opening it and turning pages are near-instant (see [Speed](#-speed)).

What Sami adds is everything around the reading: a home page that opens on the books you're actually reading, a calendar that shows how much you read each day, a daily goal to keep a habit going, a shelf for the books you've finished, a sleep screen that shows something different every time you put the reader down, two extra fonts chosen for small screens, and a way to send books over Wi-Fi without a cable or an app.

It's a personal project, made for daily reading on a pocket-sized device. Every change is built automatically and published on the [Releases](../../releases) page, so installing or updating is a download and a few clicks in the browser.

## Available for X4, X3, X4 Classic, X4 Pro and Boox Picco

| Device | Firmware file | Status |
|---|---|---|
| **Xteink X4** | [`sami-firmware.bin`](../../releases/latest/download/sami-firmware.bin) | Main device, used daily |
| **Xteink X3** | [`sami-firmware-x3.bin`](../../releases/latest/download/sami-firmware-x3.bin) | **Experimental** — runs on a real X3 (screen, buttons and reading confirmed), still collecting feedback |
| **Xteink X4 Classic** (X4 V2) | [`sami-firmware-x4c.bin`](../../releases/latest/download/sami-firmware-x4c.bin) | **Experimental, untested** — builds, but hasn't run on a real X4 Classic yet. Testers welcome |
| **Xteink X4 Pro** | [`sami-firmware-x4pro.bin`](../../releases/latest/download/sami-firmware-x4pro.bin) | **Experimental, untested** — builds, but hasn't run on a real X4 Pro yet. Testers welcome |
| **Boox Picco** (BOOX Tiles) | [`sami-firmware-picco.bin`](../../releases/latest/download/sami-firmware-picco.bin) | **Experimental, untested** — builds, but hasn't run on a real Picco yet. Replaces the Boox firmware. Testers welcome |

All versions are built from the same code and have the same features. The X3 build drives the X3's 792×528 screen (either of its two display controllers, detected at start-up), its battery gauge and SD card power switch, and stores all four fonts ready to use inside the firmware.

The X4 Classic has the X4's screen size but a different chip (ESP32-S3) and different wiring. Its build finds out at start-up which of the three display controllers the unit has (SSD1677, UC8179 or UC8279), reads the SD card over the S3's own SD interface, the battery from its fuel gauge, and its buttons directly, and stores the fonts inside the firmware like the X3. Text is black & white (no smoothed text yet), and on units with a UC8179 or UC8279 display, sleep pictures are black & white too. Each reader's pins and hardware choices are listed in [`platforms/esp32/board.h`](platforms/esp32/board.h).

The X4 Pro is an X4 Classic with a touchscreen and a front light, and only two page buttons. Touch stands in for the rest: tap a cover, a list row or a setting to open or change it; on a book page, tap the left or right side to turn the page and the middle for the book menu; swipe left or right to turn pages, up or down to move through a list, and right to go back. The bottom edge of the screen, where ◀ ▶ ▼ ▲ are shown, works as those four buttons, and the touch Home key is ◀. The front light stays off for now.

The Boox Picco is a 3.97" reader with the same 800×480 resolution, an ESP32-S3, a touchscreen, a front light and three keys (power and two page keys on the side). It works like the X4 Pro: touch stands in for the four front buttons, the same way. Its build finds out at start-up which of the Picco's four screens the unit has (three with an SSD1677 controller, one with an SSD2677) and drives each with the waveforms from the Boox firmware; it reads the SD card over the S3's 4-bit SD interface, and the battery from its voltage, with the Boox firmware's tables for the Picco's high-voltage cell. Text and pictures are black & white, and the front light stays off for now. Sami goes into the Picco's app slot and leaves the Boox start-up code, settings area and recovery app alone.

> [!IMPORTANT]
> The files are **not interchangeable**. The X4 file on an X3 (or the other way round) gives a scrambled screen, the X4 and X3 files don't run on the ESP32-S3 readers at all, and the S3 files (X4 Classic, X4 Pro, Picco) each expect their own reader's wiring. If that happens, just flash the right file — see [Installing](#installing).

## Features

**New in Sami**

- 🏠 **Cover home page** — the covers of your nine most recent books in three rows of three, with how far through each you are, plus Finished Books and the Library. Prefer a plain list? One setting switches back.
- 📊 **Reading Stats** — a month calendar of how long you read each day, which books, pages, totals, daily average and streaks.
- 🎯 **Daily Goal** — pick a target from 10 minutes to 2 hours; days that reach it get a flag and streaks count goal days.
- ✅ **Finished Books** — mark a book finished and it moves to its own shelf, dated, newest first.
- 📈 **Percent read in the Library** — e.g. *Pride and Prejudice · 30%*.
- ▬ **Chapter Bar** — a thin bar along the bottom of the page that fills as you get through the chapter, alongside the usual book progress.
- 🌙 **Sleep screen randomiser** — a random picture from your own folder every time (never the same twice in a row), or the cover of the book you're reading with its progress, or today's Reading Stats. JPEG, PNG and BMP.
- 📶 **Wi-Fi Transfer** — add, download, rename and delete books from a phone or computer browser, on your home Wi-Fi or the reader's own hotspot. Remembers your networks.
- 🔤 **Four built-in fonts** — Bookerly, Alegreya, **Literata** and **Atkinson Hyperlegible**, plus a **Font Size** setting right in Settings.
- 🕒 **Date & time** — set on the reader, kept through sleep, used to date your reading.

**From Microreader**

- Beautiful EPUB rendering: proportional fonts, bold and italic, inline images, justified text
- Hyphenation in English, German, French, Spanish, Italian, Dutch, Portuguese, Polish and Russian, picked automatically from the book's language
- Font, size, line spacing, margins, alignment — all adjustable per reader
- Table of contents, in-book links, and your place saved for every book
- Extra fonts from the SD card, swappable without reflashing
- Portrait or landscape
- FAT32 and exFAT SD cards
- USB file manager in the browser, a Calibre plugin, and a command-line tool

---

## A closer look

### ⚡ Speed

Sami is built to feel instant on a small, slow-refreshing screen:

- **Convert once, then everything is immediate.** The first time you open a book it's converted in a single pass into a compact binary format stored on the SD card. After that, opening the book, turning pages, jumping chapters and changing font size don't wait on the EPUB again.
- **Fast page flipping.** Text is drawn in crisp black and white while you turn pages; the smooth grey edges (anti-aliasing) are added only once you stop, so holding the button flips through pages quickly.
- **Covers and sleep images are prepared once.** Each book cover is decoded the first time it's shown and kept as a small ready-to-draw picture, so the home page appears straight away. Sleep images and book-cover sleep screens are converted once and cached the same way.
- **Light on memory.** Hyphenation patterns live in flash, not RAM, and Wi-Fi only turns on when you open Wi-Fi Transfer — it's off the rest of the time and never left running while the reader sleeps.

### 🏠 Home page, Library and Finished Books

The reader starts on your **cover home page**: the nine books you opened most recently (three rows of three, newest first), how far through each you are, and the selected book's title. **▲/▼** step through Finished Books, the covers and Library, **▶** opens, **◀** goes to Settings. Books without a cover get a plain title card.

The **Library** lists everything on the card, and **Settings → Book List** can show *Title*, *Title & Percent Read*, *Filename* or *Title & Author*. Finished books move off the list onto their own **Finished Books** shelf.

**Settings → Home Screen** switches between **Covers** and **Book List** if you'd rather start on the plain list.

![Cover home page, Library with percent read, and the Finished Books shelf](images/sami/home-library.png)

### 📊 Reading Stats and Daily Goal

**Settings → Reading Stats** opens a calendar of the month. Each day shows how long you read with a small bar; select a day to see which books you read. Below: the month's total time, days read (or goals met), pages, daily average, and your current and longest streaks.

Turn on **Settings → Daily Goal** and choose a target (10, 15, 20, 25, 30, 45 minutes, 1, 1½ or 2 hours). Each day's bar then fills at your goal, days that reach it get a flag in the corner, and the day summary says *Goal met*, *18m to go* or *Goal missed*.

Only real reading counts: time on a page is credited when you turn it, capped at 3 minutes, so leaving the reader on doesn't inflate anything, and menus don't count. Stats are kept in small text files on the SD card (`.microreader/stats/`), and **Clear Cache** never touches them.

![Reading Stats calendar with Daily Goal on, and the Settings screen](images/sami/stats-settings.png)

### 🌙 Sleep screen randomiser

**Settings → Sleep Screen** chooses what the reader shows while it sleeps:

| Option | What you see |
|---|---|
| **Random image** *(default)* | A random picture from your `sleep` folder every time — never the same one twice in a row |
| **Book cover** | The cover of the book you're reading, with its title and percent read |
| **Reading stats** | This month's Reading Stats with today selected |

Drop `.jpg`, `.jpeg`, `.png` or `.bmp` files into a folder called `sleep` on the SD card — or upload them over Wi-Fi. Pictures around **480×800** look best; landscape images are turned sideways to fill the screen. Each image is converted once, the first time it's shown, so later sleeps are quick. Sleep screens show just the picture — no "sleeping…" text on top.

![Sleep screens: book cover with progress, reading stats, and four random images](images/sami/sleep-screens.png)

### 🔤 New fonts

Sami adds two fonts made for reading on small screens, next to Microreader's Bookerly and Alegreya:

- **Literata** — a book serif, in its version cut for small text
- **Atkinson Hyperlegible** — a clear sans-serif designed for maximum legibility

Choose one in **Settings → Font**, and set the size (20–32) in **Settings → Font Size** — the same setting as *Font Size* in the book menu. Any `.mfb` fonts in the SD card's `fonts` folder show up in the same list.

On the X4 the reader font is read straight from flash, next to the firmware, and there isn't room for all seven sizes of a big font at once. Sami loads your Font Size first, then the sizes chapter headings use, as many as fit (Atkinson Hyperlegible fits all of them). With the bigger fonts a very large heading may come out a size or two smaller than the book asks for.

![The same page in Bookerly, Alegreya, Literata and Atkinson Hyperlegible](images/sami/fonts.png)

### 📶 Wi-Fi Transfer

Send books to the reader from any phone, tablet or computer — no cable, no app.

1. **Settings → Wi-Fi Transfer** (the first item).
2. Pick your network and type its password once with the on-screen keyboard — Sami remembers it. Or choose **Create a hotspot** and join the network called **Sami Reader** from your phone (handy away from home).
3. Open **http://sami.local** in a browser — or the number address the reader shows, like `http://192.168.1.42` (on the hotspot it's always `http://192.168.4.1`).

![Wi-Fi Transfer on the reader: network list, password keyboard, connected screen and hotspot](images/sami/wifi-device.png)

Press **◀** when you're done; new books are already in your Library. Wi-Fi also switches itself off after 10 minutes without activity.

> The reader's Wi-Fi works on **2.4 GHz** networks. The page has no password, so use Wi-Fi Transfer at home or on the reader's own hotspot rather than on public Wi-Fi.

### 🖥 Sami Reader Manager (in your browser)

The page you open at **sami.local** is the **Sami Reader** manager: it lists the SD card's folders and files and lets you **upload** (button or drag and drop, several files at once, with progress), **download**, **rename**, **delete** and create **new folders**. It shows free space, hides system files unless you tick *Show hidden*, follows your device's light or dark mode, and fits phone screens.

![Sami Reader manager in a desktop browser](images/sami/web-desktop.png)

![Sami Reader manager in dark mode, and on a phone](images/sami/web-dark-phone.png)

### ▬ Chapter Bar

While reading, press **▶** for the book menu and turn on **Chapter Bar**. An outlined bar along the very bottom of the page fills as you read through the chapter, and your usual progress indicator moves just above it — so you can see both at a glance.

<p align="center"><img src="images/sami/chapter-bar.png" width="420" alt="Chapter bar at the bottom of a page, with book percentage above it"></p>

---

## Installing

> [!WARNING]
> Sami needs an **unlocked** reader — one that already runs Microreader, Sami or CrossPoint. If yours still runs the original Xteink firmware, install CrossPoint first from the same flasher page (step 3), which unlocks it.

You need the reader charged above ~30%, a **USB-C data cable**, and a computer with **Chrome** or **Edge** (Safari and Firefox can't talk to the reader).

1. **Download** the file for your device: [X4](../../releases/latest/download/sami-firmware.bin), [X3](../../releases/latest/download/sami-firmware-x3.bin), [X4 Classic](../../releases/latest/download/sami-firmware-x4c.bin) or [X4 Pro](../../releases/latest/download/sami-firmware-x4pro.bin) (both experimental).
2. Turn the reader on and plug it straight into the computer (the X4 Classic and X4 Pro through their magnetic charging adapter). Close any other page that's connected to it.
3. Open the **[CrossPoint web flasher](https://crosspointreader.com/#flash-tools)** and choose your model (**Xteink X4**, **Xteink X3**, **Xteink X4 Classic** or **Xteink X4 Pro**).
4. Choose **Custom .bin**, pick the file you downloaded, click **Flash**, select the reader in the pop-up and **Connect**.
5. Wait until it's done, then restart the reader if it doesn't restart by itself: unplug, press the small **reset** button, then hold **power** for 3–5 seconds. The home page now says **Sami**.
6. First time only: set the date — on the home page press **◀** for Settings and select **Date**.

Your books, reading positions and settings live on the SD card and are kept.

**Updating:** download the latest file and repeat steps 2–5. Your stats, finished shelf, Wi-Fi networks and settings stay.

**Going back (X4):** the flasher installs Sami next to your previous firmware. **Settings → Switch to app0 / app1** (at the very bottom) restarts into the other one. On the X3, X4 Classic and X4 Pro, flash the old firmware again with the web flasher.

**Installing firmware without a cable (X4 and X3):** **Settings → Install Firmware** installs a `.bin` file from the top folder of the SD card into the reader's other firmware slot. It's for readers whose USB port can't be used for flashing, and for updating Sami (or switching to another firmware) from a phone. Copy the file onto the card, or upload it with Wi-Fi Transfer, then pick it from the list. Before it changes anything, Sami reads the whole file and checks it: the chip it's for, its checksum and SHA-256, and that it fits in the slot. Sami refuses its own build for another reader, such as the X4 file on an X3. Then it copies the file into the other slot (about a minute), reads it back, checks the copy again, and only then restarts into it. If anything fails part-way, the reader still starts Sami. The new firmware replaces whatever was in the other slot. Check that a firmware that isn't Sami is made for your reader: on a reader that can't be flashed over USB, a firmware that doesn't work may leave no way back except the bootloader's own SD-card recovery.

**Which version do I have?** It's under the title in Settings, e.g. *Build 11 (2.0-dev…)*.

### Installing on the Boox Picco

The Picco is installed differently: Sami **replaces the Boox firmware** (the Picco has one app slot), and goes in with [esptool](https://docs.espressif.com/projects/esptool/en/latest/) from the command line (`pip install esptool`). It's experimental and hasn't run on a real Picco yet, so **make a full backup first** — with it you can always put the Boox firmware back.

1. Download [`sami-firmware-picco.bin`](../../releases/latest/download/sami-firmware-picco.bin).
2. Turn the Picco on and plug it into the computer with a USB-C data cable. Find its port (Windows: `COM3` or similar in Device Manager; Mac: `/dev/cu.usbmodem…`; Linux: `/dev/ttyACM0`).
3. **Back up** the whole 16 MB flash (a few minutes) and keep the file somewhere safe:
   ```bash
   python -m esptool --chip esp32s3 --port PORT read_flash 0 0x1000000 picco-backup.bin
   ```
4. **Flash Sami into the app slot at 0xE0000** — that address only, never `0x0`:
   ```bash
   python -m esptool --chip esp32s3 --port PORT write_flash 0xE0000 sami-firmware-picco.bin
   ```
5. Unplug and hold **power** for a few seconds. First time only: set the date in Settings.

**Going back:** write the backup over the whole flash: `python -m esptool --chip esp32s3 --port PORT write_flash 0 picco-backup.bin`.

On the Picco, tap the bottom edge of the screen (where ◀ ▶ ▼ ▲ are shown) for those buttons; the side keys turn pages. If something looks wrong — the picture upside down or mirrored, taps landing in the wrong place, a key doing the wrong thing, a blank screen — please open an issue with what you saw and, if you can, the serial log (`pio device monitor -b 115200`), which names the screen your unit has.

<details>
<summary>Flashing from the command line instead (esptool)</summary>

Sami's release files are app images for the reader's spare firmware slot. With [esptool](https://docs.espressif.com/projects/esptool/en/latest/), write the file to the slot you want and point the boot record at it:

```bash
# X4: app0 starts at 0x10000, app1 at 0x650000
python -m esptool --chip esp32c3 --port /dev/ttyACM0 --baud 921600 write_flash 0x10000 sami-firmware.bin
python tools/switch_partition.py app0 --port /dev/ttyACM0 --flash
```

Replace the port with yours (`COM5` on Windows, `/dev/cu.usbmodem*` on macOS).
</details>

## Getting books onto the reader

| Way | How |
|---|---|
| **Wi-Fi Transfer** | Settings → Wi-Fi Transfer, then open **sami.local** in any browser. [Details](#-wi-fi-transfer) |
| **SD card** | Copy `.epub` files anywhere on the card — Sami finds them in every folder. Fonts go in `fonts/`, sleep images in `sleep/`. |
| **USB browser manager** | Open the [Microreader Manager](https://cidvonhighwind.github.io/microreader/) in Chrome or Edge with the reader plugged in: upload books, fonts and sleep images over the cable. Connecting it also sets the reader's clock. |
| **Calibre** | Send books straight from your Calibre library — see below. |

<p align="center"><img src="images/Microreader%20Manager.png" width="720" alt="USB browser manager"></p>

### Calibre plugin

Send and delete books on the reader from [Calibre](https://calibre-ebook.com), over USB.

1. In Calibre: **Preferences → Plugins → Load plugin from file** and choose [`tools/calibre-plugin/microreader.zip`](tools/calibre-plugin/microreader.zip).
2. Restart Calibre and plug in the reader.

The reader is detected automatically (it appears as *Microreader*, since Sami speaks the same USB protocol). Books already on it get a checkmark in your library; use **Send to device** and the Device view as with any e-reader. Requires Calibre 5 or newer, on Windows, macOS or Linux.

### Custom fonts

Make your own `.mfb` reader fonts from any TTF/OTF with the **Font Generator** in the [browser manager](https://cidvonhighwind.github.io/microreader/) — live preview, size presets and character-range presets — and put them in the SD card's `fonts/` folder. A font file can be up to 3.375 MB on the X4; the X3 has less room for SD fonts and says *Font too large!* if one doesn't fit.

<p align="center"><img src="images/Font%20Generator.png" width="720" alt="Font Generator"></p>

## Buttons

| Where | ◀ | ▶ | ▲ / ▼ (front) | Side buttons |
|---|---|---|---|---|
| **Home page** | Settings | Open | Move | Move |
| **Lists & Settings** | Back | Select / change | Move | Move |
| **Reading** | Back | Book menu | Turn page | Turn page |
| **Reading Stats** | Back | Set date & time | Previous / next day | Previous / next month |
| **Wi-Fi keyboard** | Delete | Type key | Move along keys | Row up / down |

Page-turn and menu directions can be flipped in **Settings → Side Paging / Bottom Paging / Menu Nav**. The power button puts the reader to sleep; it also sleeps by itself after 10 minutes.

---

## Building from source

### The easy way: GitHub builds it for you

Every push to this repository runs [`.github/workflows/build-firmware.yml`](.github/workflows/build-firmware.yml), which:

1. builds the five firmware files (`esp32c3` for the X4, `esp32c3-x3` for the X3, `esp32s3-x4c` for the X4 Classic, `esp32s3-x4pro` for the X4 Pro, `esp32s3-picco` for the Boox Picco) with exFAT support,
2. checks each file is a valid app image, that the files for different readers differ, that the X4 Classic, X4 Pro and Picco files are for the ESP32-S3, and that each fits its device's firmware slot (X4: 6.25 MB, X3: 7.4 MB, X4 Classic and X4 Pro: 7.9 MB, Picco: 14.4 MB),
3. checks the X4's reader fonts still fit next to the firmware in the chip's 8 MB flash window ([`tools/check_font_space.py`](tools/check_font_space.py)) and prints how many text sizes of each font load at once,
4. publishes them as a release — for pushes to `main` only; other branches keep their files with the run, under *Artifacts*.

Releases are named from the first line of [`release.txt`](release.txt) — `Build 11 - font fix and 9 recent books` becomes tag `build-11` — and the lines after it become the release's *What's new*. Pushing again with the same name replaces that release. Nothing needs to be installed on your computer.

### Building locally

| Tool | For |
|---|---|
| [PlatformIO](https://platformio.org/) | Firmware for the reader (installs the ESP-IDF toolchain itself) |
| CMake 3.16+ and a C++ compiler (GCC, Clang or MSVC) | Desktop emulator and tests |
| Python 3 | Build scripts and tools (`pip install -r tools/requirements.txt`) |

**Firmware:**

```bash
pio run -e esp32c3            # Xteink X4  → .pio/build/esp32c3/firmware.bin
pio run -e esp32c3-x3         # Xteink X3  → .pio/build/esp32c3-x3/firmware.bin
pio run -e esp32s3-x4c        # Xteink X4 Classic → .pio/build/esp32s3-x4c/firmware.bin
pio run -e esp32s3-x4pro      # Xteink X4 Pro → .pio/build/esp32s3-x4pro/firmware.bin
pio run -e esp32s3-picco      # Boox Picco → .pio/build/esp32s3-picco/firmware.bin (flash with esptool at 0xE0000;
                              #   `-t upload` refuses, as it would overwrite the Picco's recovery app)
pio run -e esp32c3 -t upload  # build and flash over USB
pio device monitor -b 115200  # serial log
```

**Desktop emulator** — the whole reader in a window, no hardware needed (SDL2 is downloaded automatically):

```bash
cmake -S platforms/desktop -B build/desktop -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build/desktop
./build/desktop/microreader_desktop        # Windows: build\desktop\Release\microreader_desktop.exe
```

It uses the repository's `sd/` folder as its SD card: put `.epub` files there, fonts in `sd/fonts/`, sleep images in `sd/sleep/`. Keys: **← →** are ◀ ▶, **↑ ↓** the front buttons, **Q / A** the side buttons, **Enter** is power. The screenshots in this README were rendered from Sami's own screen code on a computer, using public-domain books with simple covers made for them.

**Tests** (Google Test, downloaded automatically):

```bash
cmake -S test -B test/build -DCMAKE_BUILD_TYPE=Debug -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build test/build
./test/build/unit_tests            # fast unit tests
./test/build/microreader_tests     # also runs real EPUB integration tests
```

<details>
<summary>QEMU — run the real firmware without a device</summary>

```bash
python tools/run_qemu.py --with-books                                          # terminal 1
python tools/test_books.py --port socket://localhost:4444 --pages 20 --delay 0.1  # terminal 2
```
</details>

<details>
<summary>Serial command line</summary>

`tools/serial_cmd.py` talks to the reader over USB using the same protocol as the browser manager.

```bash
python tools/serial_cmd.py --port COM5 --upload "book.epub"          # upload a book
python tools/serial_cmd.py --port COM5 --upload-dir "path/to/books"  # upload a folder (skips duplicates)
python tools/serial_cmd.py --port COM5 --upload-sleep "image.png"    # upload a sleep image
python tools/serial_cmd.py --port COM5 --upload-sd-font "font.mfb"   # upload a font
python tools/serial_cmd.py --port COM5 --list                        # list books
python tools/serial_cmd.py --port COM5 --sync-time                   # set the reader's clock from this computer
python tools/serial_cmd.py --port COM5                               # interactive mode — type `help`
```
</details>

<details>
<summary>Backing up and restoring the X4's flash</summary>

The X4 has two firmware slots — `app0` at `0x10000` and `app1` at `0x650000` — and a boot record at `0xE000` that says which one starts.

```bash
# Back up everything (16 MB) / one slot
python -m esptool --chip esp32c3 --port COM5 read_flash 0x0 0x1000000 full_backup.bin
python -m esptool --chip esp32c3 --port COM5 read_flash 0x10000 0x640000 app0_backup.bin

# Restore
python -m esptool --chip esp32c3 --port COM5 write_flash 0x0 full_backup.bin

# Choose which slot boots
python tools/switch_partition.py app0 --port COM5 --flash
```
</details>

<details>
<summary>Calibre plugin development</summary>

The plugin lives in `tools/calibre-plugin/` and bundles `pyserial`, which Calibre's Python doesn't include.

```bash
cd tools/calibre-plugin
python build.py             # → microreader.zip
python build.py --install   # …and copy it into Calibre's plugins folder
calibre-debug -g            # run Calibre with the plugin's log in the terminal
calibre-debug -e test.py    # check device detection and the protocol without the Calibre window
```
</details>

<details>
<summary>Adding a hyphenation language</summary>

Hyphenation uses the [Liang/TeX algorithm](https://tug.org/docs/liang/) with patterns compiled by [Typst hypher](https://github.com/typst/hypher), stored as constant tables in `lib/microreader/content/hyphenation/Liang/`.

1. Download the language's `.bin` from [typst/hypher/tries](https://github.com/typst/hypher/tree/main/tries) into `tools/hyphenation/`.
2. `python tools/generate_trie_header.py tools/hyphenation/<lang>.bin lib/microreader/content/hyphenation/Liang/hyph-<lang>.trie.h <lang>`
3. Add the language to `HyphenationLang` in `Hyphenation.h`, and to `hyphenate_word` and `detect_language` in `Hyphenation.cpp`.
</details>

### Project layout

```
lib/microreader/        the reader itself — platform-independent C++
  content/              EPUB parsing, layout, hyphenation, the .mrb book format
  screens/              every screen: home, library, reader, settings, stats, Wi-Fi…
  stats/  library/      reading statistics, finished shelf, percent read
  net/                  Wi-Fi Transfer: file server API and the Sami Reader web page
platforms/esp32/        firmware for the X4 and X3 (displays, buttons, SD card, Wi-Fi)
platforms/desktop/      SDL2 desktop emulator
test/                   unit and integration tests
tools/                  build scripts, serial tool, Calibre plugin, font tools
docs/                   USB browser manager and Font Generator (GitHub Pages)
resources/              fonts and built-in sleep images
```

---

## Where Sami keeps things on the SD card

| Path | What |
|---|---|
| `*.epub` (any folder) | Your books |
| `fonts/` | Extra `.mfb` fonts |
| `sleep/` | Your sleep screen pictures |
| `.microreader/stats/` | Reading Stats, one file per month |
| `.microreader/finished.txt` | The Finished Books shelf |
| `.microreader/wifi.txt` | Remembered Wi-Fi networks |
| `.microreader/cache/` | Converted books and cover thumbnails — safe to clear with **Settings → Clear Cache** |

## Troubleshooting

- **The flasher can't find the reader** — try another USB-C cable (many are charge-only), another port, and make sure the reader is awake and no other tab is connected to it.
- **Blank screen after flashing** — press reset, then hold power for 3–5 seconds.
- **Scrambled or mirrored screen** — the wrong file for the device; flash the other one.
- **My Wi-Fi isn't listed** — it may be 5 GHz only. Choose the 2.4 GHz network, move closer and *Search again*, or use the hotspot.
- **sami.local doesn't open** (common on Android) — type the number address shown on the reader instead.
- **A cover or sleep image looks wrong** — **Settings → Clear Cache** prepares it again. Very large photos may not decode; resize them to about 480×800 and save as a regular (not progressive) JPEG or PNG.

## Credits

- **[Microreader](https://github.com/CidVonHighwind/microreader)** by CidVonHighwind — the reader engine, rendering, browser manager, font generator and Calibre plugin that Sami is built on.
- **X3 display driver** ported from [PapyriX](https://github.com/bigbag/papyrix-reader) and the FreeInk SDK (MIT) — see [THIRD_PARTY.md](THIRD_PARTY.md).
- **Fonts:** [Literata](https://github.com/googlefonts/literata) and [Atkinson Hyperlegible](https://github.com/googlefonts/atkinson-hyperlegible) under the SIL Open Font License.
- **Flashing:** the [CrossPoint](https://crosspointreader.com/#flash-tools) web flasher.
- Hyphenation patterns via [Typst hypher](https://github.com/typst/hypher).

## Support

Sami is free. If it makes your reading better and you'd like to say thanks, you can [buy me a coffee on Ko-fi](https://ko-fi.com/harshadp). Bug reports and ideas are just as welcome — open an [issue](../../issues).

## License

GPL v2 — see [LICENSE](LICENSE). Third-party components keep their own licenses; see [THIRD_PARTY.md](THIRD_PARTY.md).
