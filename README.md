# Harry Potter and the Chamber of Secrets (Nintendo Switch Port)

A native Nintendo Switch port of **Harry Potter and the Chamber of Secrets (PC, 2002)** running on Unreal Engine 1 with modern OpenGL / EGL and Nintendo Horizon OS (`libnx`).

> [!IMPORTANT]
> **Game Assets Required**: This repository contains only open-source engine and launcher code. It does **not** include copyrighted game data (maps, textures, sounds, music, dialog). You must provide your own legally owned copy of the PC game.

> [!NOTE]
> **This fork** builds on [the-deshpande/hp2_switch](https://github.com/the-deshpande/hp2_switch) and includes bvuillemin's unreleased Switch 1.3.0 work ([#1](https://github.com/the-deshpande/hp2_switch/pull/1), [#2](https://github.com/the-deshpande/hp2_switch/pull/2), [#3](https://github.com/the-deshpande/hp2_switch/pull/3): faster boot, shader cache, safer saves, rendering and control fixes). On top of that it adds: text in any language of the game (Russian included), working music, clean dialogue audio, correct lighting colours, three save slots, saves that persist, much faster subtitles, and no error when quitting from the game's menu. Инструкция на русском: [README.ru.md](README.ru.md).

---

## Formats Supported

The port supports two completely independent execution formats:

- **Standalone NSP (Recommended)**: Installed directly to the Nintendo Switch HOME Menu. Game data is packed inside the NSP's RomFS, and the game runs in full Application mode with maximum OS memory priority and a dedicated 16 MB game thread stack. You build the NSP yourself from your own copy of the game (see below).
- **Homebrew NRO**: Runs via the Homebrew Launcher (`sdmc:/switch/hp2/HarryPotter2.nro`) with the game data copied to the SD card.

Both formats keep saves, settings and logs on the SD card in `sdmc:/switch/hp2/`, and share them.

---

## Features & Performance

- **Resolution**: 1280x720 in handheld mode and 1920x1080 in docked mode, following the console mode live, with a 60 FPS frame limit. Set `SwitchDockedFullHD=False` under `[SDLDrv.SDLClient]` in `System.ini` to stay at 720p when docked.
- **Hardware Tuning**: Raises the CPU (1224 MHz) and GPU (384 MHz) clocks while the game runs, re-applies them after sleep, and restores the original clocks on exit.
- **Faster Boot**: Files are read through a block cache and packages load lazily. Compiled shaders are cached on the SD card (`sdmc:/switch/hp2/cache/XOpenGLShaderCache.dat`), which needs the patched Mesa that `build_switch.sh` builds into its Docker image.
- **Text in any language**: Text is drawn with FreeType and bundled fonts (Liberation Sans, Noto Sans SC), so Russian and other non-Latin versions of the game show their text instead of empty boxes. The game's own bitmap fonts have no Cyrillic.
- **Save Slots & Quick Load**:
  - Before the game starts, a screen shows three save slots with the time of their last save. **A** continues the selected slot, **X** starts a new game in it (after a confirmation; the old slot is kept as `Slot<N>.bak`). Touch works too.
  - Saves are stored on the SD card (`sdmc:/switch/hp2/User/Save/Slot0` … `Slot2`), so they survive reinstalling the game and are easy to back up.
  - **Quick Load Combo**: Press **L + R + Plus + Minus** during gameplay to reload the latest save of the current slot.
  - A failed save never replaces the previous one, and a save that crashes the game while loading twice in a row is set aside as `Save0.usa.failed`, so the game can start again.
- **Logs**: Crash dumps go to `sdmc:/switch/hp2/crash.log`. The NRO always writes `sdmc:/switch/hp2/boot.log`; the NSP writes it only if an empty file `sdmc:/switch/hp2/debug_log` exists. The previous run's log is kept as `boot.prev.log`.
- **Full Controller Integration**: Native Joy-Con and Pro Controller mapping with analog sticks, face buttons, triggers, and jump/spell actions.

---

## Controls

| Button / Stick | Action |
|---|---|
| **Left Stick** | Move Harry |
| **Right Stick** | Camera Look |
| **A** | Primary Cast / Interact / Accept |
| **B** | Jump / Cancel |
| **X** | Sneak / Action |
| **Y** | First Person Look |
| **ZR** | Cast Spell / Use Wand (same as A) |
| **ZL** | Jump (same as B) |
| **Plus (`+`)** | Pause / Spell Book Menu |
| **Minus (`-`)** | Folio Magi (Card Album) / Map |
| **L + R + Plus + Minus** | **Quick Load** latest save |

---

## Installation & Playing

### Method A: Standalone NSP (Recommended)

1. Build your `Harry Potter and the Chamber of Secrets [0100485032000000][v0].nsp` from your own copy of the game (see [How to Build Your Own Standalone NSP](#how-to-build-your-own-standalone-nsp)). An NSP contains the game's files, so it can't be downloaded from this repository.
2. Connect your Switch to your PC and launch **DBI** (or use **Tinfoil** / **Goldleaf**).
3. Start **Run MTP Responder**, open the **MicroSD install** or **NAND install** folder on your PC, and copy the `.nsp` file over.
4. Launch the game directly from the **Switch HOME Menu** and pick a save slot.

### Method B: Homebrew NRO

1. Download `HP2-Switch-<version>-NRO.zip` from the [Releases](../../releases) page and unzip it to the **root** of the SD card. It contains `switch/hp2/HarryPotter2.nro`, `switch/hp2/alsoft.conf` and the `switch/hp2/fonts/` folder.
2. Copy the game folders from your installed PC copy into `sdmc:/switch/hp2/`:
   ```
   sdmc:/
   └── switch/
       └── hp2/
           ├── HarryPotter2.nro
           ├── alsoft.conf
           ├── fonts/
           ├── Maps/
           ├── Music/
           ├── Sounds/
           ├── System/ (or system/)
           └── Textures/
   ```
3. Launch `HarryPotter2` from the Homebrew Launcher in **Title Override** mode: hold `R` while launching any installed game from the HOME menu. The album (applet) mode does not have enough memory for the game.

---

## How to Build Your Own Standalone NSP

You can build and package your legally owned PC copy into a standalone, installable NSP directly for the Nintendo Switch.

### Step 1: Prerequisites & Setup

1. **Python 3.8+** installed on your system.
2. **Original PC Game Data**: A folder containing your installed PC copy with `Maps/`, `Music/`, `Sounds/`, `system/`, and `Textures/`.
3. **Switch Keyset (`prod.keys`)**: Dumped from your Switch console (e.g. using Lockpick_RCM or Picofly).
4. **hacbrewpack** (v3.05+):
   - **Download**: Grab the latest release from [hacBrewPack Releases](https://github.com/The-4n/hacBrewPack/releases).
   - **Windows**: Place `hacbrewpack.exe` in `tools/hacbrewpack.exe` inside this repo, or add it to your `PATH`.
   - **Linux / macOS**: Compile or install to your `PATH` (`make && sudo make install`).

---

### Step 2: Compile the Nintendo Switch Binary

The project uses the devkitA64 toolchain. The easiest way to build without configuring a local devkitPro installation is with **Docker** or **WSL**:

- **Linux / macOS / WSL**:
  ```bash
  ./build_switch.sh
  ```
- **Windows (PowerShell with Docker Desktop)**:
  ```powershell
  docker run --rm -v "${PWD}:/work" -w /work devkitpro/devkita64 bash build_switch.sh
  ```
- **Local devkitPro (if installed)**:
  ```bash
  cmake --preset switch-arm64
  cmake --build --preset switch-arm64 --target HarryPotter2
  elf2nso out/switch-arm64/hp2_game.elf out/switch-arm64/main
  ```

This generates:
- `out/switch-arm64/main`: The Switch executable (NSO) for standalone NSP packaging.
- `out/switch-arm64/HarryPotter2.nro`: The homebrew executable.

---

### Step 3: Package the NSP

Run the cross-platform Python builder:

```bash
python scripts/build_nsp.py --game-dir "/path/to/pc/game/files" --keys "/path/to/prod.keys"
```

**Parameters & Options**:
- `--game-dir`: Path to the PC game directory containing `system/`, `Maps/`, `Textures/`, `Sounds/`, etc.
- `--keys`: Path to your dumped `prod.keys`.
- `--hacbrewpack`: (Optional) Explicit path to `hacbrewpack` executable if not in `tools/` or `PATH`.
- `--out-dir`: (Optional) Output directory for the `.nsp` file (defaults to `dist/`).
- `--titleid`: (Optional) Custom Title ID (defaults to `0100485032000000`).

The builder script automatically:
1. Stages the ExeFS (`main`, `main.npdm`) with the required Application permissions and 16 MB stack allocation.
2. Stages RomFS assets using **zero-copy directory junctions** on Windows (or symlinks on Linux) to prevent duplicating large asset files on disk, plus the fonts from `ThirdParty/fonts` and `alsoft.conf`.
3. Generates the Control NCA (with title metadata and 256x256 HOME menu icon).
4. Invokes `hacbrewpack` to create the final signed NSP in `dist/`:
   ```
   dist/Harry Potter and the Chamber of Secrets [0100485032000000][v0].nsp
   ```

*(Alternative)*: On Linux or WSL with Docker, you can run the all-in-one script to build and package in a single command:
```bash
./build_switch_nsp.sh --game-dir "/path/to/pc/game/files" --keys "/path/to/prod.keys"
```

To make the NRO release archive instead (NRO, fonts and `alsoft.conf`, no game data):
```bash
python3 scripts/package_nro_release.py --version 1.3.0-ru.1
```

---

### Step 4: Install to Nintendo Switch

1. Connect your Switch to your PC via USB and launch **DBI** on the console.
2. Select **Run MTP Responder**.
3. Open the **MicroSD install** or **NAND install** drive on your PC and drag & drop the generated `.nsp` file.
4. Launch the game from your Switch HOME menu!

---

## Troubleshooting

- **Game crashes at boot or reports missing files**:
  - For **NSP**: Ensure your PC game directory contained valid `system/Default.ini` and all required packages before packaging.
  - For **NRO**: Make sure you launched the Homebrew Launcher in **Title Override** mode (hold `R` while opening any installed game). Applet mode limits available RAM and will cause out-of-memory crashes.
- **Text shows as empty boxes or is missing**:
  - For **NRO**: check that `sdmc:/switch/hp2/fonts/` contains the `.ttf` and `.otf` files from the release archive.
- **Saves not showing up**:
  - Saves are in `sdmc:/switch/hp2/User/Save/Slot0` … `Slot2` for both the NSP and the NRO. Each slot picks up where its `Save0.usa` left off.
- **Screen freezes or black screen**:
  - Ensure your Switch firmware and Atmosphere are up to date.
- **Reporting a problem**: for the NSP, first create an empty file `sdmc:/switch/hp2/debug_log` and reproduce the problem. Then attach `sdmc:/switch/hp2/boot.log` and, after a crash, `sdmc:/switch/hp2/crash.log`.

---

## Credits & Acknowledgments

- **Unreal Engine 1** by Epic Games.
- Original game developed by **KnowWonder** / **Electronic Arts** (2002).
- **devkitPro** / **libnx** teams for the Nintendo Switch homebrew toolchain.
- **The-4n** for [hacBrewPack](https://github.com/The-4n/hacBrewPack).
- **Mesa** & **deko3d** contributors for OpenGL on Horizon OS.
- Developed with the assistance of **Google DeepMind's Antigravity** AI assistant.
- **bvuillemin** for the Switch 1.3.0 work included here: EA-XA and music fixes, faster boot, shader cache, safer saves, rendering and control fixes ([#1](https://github.com/the-deshpande/hp2_switch/pull/1), [#2](https://github.com/the-deshpande/hp2_switch/pull/2), [#3](https://github.com/the-deshpande/hp2_switch/pull/3)).
- **Liberation** and **Noto Sans CJK** font authors (SIL Open Font License, see `ThirdParty/fonts`).
- This fork's changes were developed with the assistance of **Claude Code** (Anthropic).

---

## License

The code modifications and launcher layers are [MIT licensed](LICENSE). Third-party software credits are in [NOTICE.md](NOTICE.md). Original game content and assets are not included; you must supply your own copy.
