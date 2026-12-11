<img alt="Matter logo" src="https://upload.wikimedia.org/wikipedia/commons/9/99/Logo_of_Matter_connectivity_standard.svg" width="250">

# Matter-over-Thread template — XIAO ESP32-C6

A starting point for Matter-over-Thread devices on a **Seeed XIAO ESP32-C6**, built on
[esp-matter](https://github.com/espressif/esp-matter). As shipped it is an **On/Off Light**
driving the board's built-in LED, so a fresh copy builds, commissions and works before you
write a line.

The repo carries the whole workflow, not just firmware:

- builds from **any shell or folder**, with no EIM terminal and no copying into `esp-matter/`
- ESP-IDF and esp-matter versions are **pinned per project** in `.idf-env`
- **VS Code** tasks for build / flash / monitor / menuconfig, and **clangd** code completion
- **Coding-agent guardrails**: the agent may build, but can never flash or touch the device

---

## What Matter sees

Endpoint 1, device type **On/Off Light (0x0100)**: On/Off (Lighting feature, last state
restored on power-up), Identify, Groups, Scenes.

| Input | Effect |
|---|---|
| `OnOff::OnOff` from a controller | LED on GPIO15 on/off |
| BOOT button, short press | toggles the light (and reports it to controllers) |
| BOOT button, hold ≥ 5 s | factory reset: Thread credentials and all fabrics erased |

No Wi-Fi: the radio runs OpenThread only, BLE is used for commissioning.

### Pins

| GPIO | Use | Notes |
|---|---|---|
| 15 | built-in user LED | active low (`TEMPLATE_LED_GPIO`, `TEMPLATE_LED_ACTIVE_LOW`) |
| 9 | BOOT button | |
| 3 | RF switch enable | reserved, never repurpose |
| 14 | antenna select | reserved; onboard ceramic by default, `TEMPLATE_USE_EXTERNAL_ANTENNA` for U.FL |

---

## One-time machine setup

1. **ESP-IDF via EIM.** Install the version named in `.idf-env` (`v5.5.2`). EIM puts it in
   `~/.espressif/<version>` with an `activate_idf_<version>.sh` script; that's all `tools/idf` needs.
2. **esp-matter**, cloned **outside** your projects (default `~/esp-matter`):
   ```bash
   git clone --recursive --depth 1 -b main https://github.com/espressif/esp-matter.git ~/esp-matter   # or a release/vX.Y branch
   cd ~/esp-matter
   source ~/.espressif/tools/activate_idf_v5.5.2.sh   # the IDF this esp-matter will build with
   ./install.sh
   ```
   `install.sh` installs Matter's Python requirements into **that IDF's** venv, so rerun it
   whenever you pair this esp-matter with a different IDF version.
   On macOS, if pip fails building a native wheel because of Homebrew compiler variables, run
   it as `env -u CC -u CXX -u CFLAGS -u LDFLAGS CC=/usr/bin/clang ./install.sh`.
3. **VS Code** with the recommended extensions (VS Code offers them on first open):
   **clangd** (`llvm-vs-code-extensions.vscode-clangd`). Microsoft's C/C++
   extension can stay installed; its IntelliSense is switched off for this workspace.
   Espressif's ESP-IDF extension is **not** needed.

## Starting a new device from this template

1. GitHub → **Use this template** → clone the new repo anywhere (e.g. `~/git/my-device`).
   Starting locally instead? Make a **first commit before the first build**: esp_insights runs
   `git describe` during CMake configure and fails in a repo with no commits.
2. Rename / re-identify:
   - `CMakeLists.txt` → `project(...)`, and `PROJECT_VER` / `PROJECT_VER_NUMBER` (firmware version, used by OTA)
   - `main/CMakeLists.txt` → vendor and product **name**
   - `sdkconfig.defaults.esp32c6` → `CONFIG_DEVICE_PRODUCT_ID` (unique per device type, e.g. `0x8004`)
   - `README.md`, `CLAUDE.md`
3. Replace `main/app_driver.cpp` with your hardware, and swap `on_off_light` in
   `main/app_main.cpp` for the device type you need.

## Daily workflow

Open the folder in VS Code.

| Do | How |
|---|---|
| Build | **⇧⌘B** (task *Build*) — errors are clickable |
| Flash + watch logs | *Tasks: Run Task* → **Flash + Monitor** (`Ctrl+]` quits the monitor) |
| Logs only | **Monitor** |
| Configure | **Menuconfig** → *Template Device* |
| Code completion | automatic after the first build (clangd reads `build/compile_commands.json`) |

The same from any terminal:

```bash
tools/idf build                # target (esp32c6) comes from sdkconfig.defaults
tools/idf flash monitor        # port auto-detected; pin it with ESPPORT in .idf-env
tools/idf env                  # which IDF / esp-matter / compiler is in use
tools/idf shell                # sub-shell with idf.py on PATH, for anything else
```

### Configuration files

| File | Role |
|---|---|
| `main/Kconfig.projbuild` | declares this project's options (*Template Device* in menuconfig) |
| `sdkconfig.defaults` | common Matter settings, and the target (`CONFIG_IDF_TARGET`) |
| `sdkconfig.defaults.esp32c6` | chip, radio and device settings: product ID, Thread, Wi-Fi off; wins on conflicts |
| `sdkconfig.defaults.debug` | debug overlay, only with `tools/idf -V debug` (see below) |
| `sdkconfig` | generated, every option resolved; what the build uses; not in git |

The defaults files only apply when `sdkconfig` is generated: after editing one, delete
`sdkconfig` (for the debug build: `build-debug/sdkconfig`) and build. Menuconfig edits
`sdkconfig` only, so copy any change you want to keep into a defaults file.

### Debug build: Matter shell on USB-C

`tools/idf -V debug <command>` builds a second firmware from the same sources, with
`sdkconfig.defaults.debug` applied last. It lives in `build-debug/` with its own
`build-debug/sdkconfig`, so the release `build/` and `sdkconfig` are never touched. The debug
build moves the primary console to the USB-C port (logs **and** input; UART0 on D6/D7 goes quiet)
and turns on the CHIP shell with the OpenThread CLI.

```bash
tools/idf -V debug build            # VS Code: task "Build (debug)"
tools/idf -V debug flash monitor    # VS Code: task "Flash + Monitor (debug)"
tools/idf flash monitor             # back to the release firmware
```

What gets flashed is decided by `-V`, nothing else. In the monitor press Enter for the prompt:
`matter help`, `matter esp attribute get 0x1 0x6 0x0`, `matter esp ot_cli state`,
`matter onboardingcodes ble`, `matter esp factoryreset`.

Another variant is just another file: `sdkconfig.defaults.<name>` → `tools/idf -V <name> build`.
clangd keeps reading the release `build/`, so code under `#if CONFIG_ENABLE_CHIP_SHELL` shows
as inactive in the editor.

### Environment variables

`tools/idf` sets up everything below. You only need this table when something fails, or when
you build without `tools/idf` (plain `idf.py`, the ESP-IDF extension, CI).

**Inputs** — what you choose, normally in `.idf-env`:

| Variable | Required | Default | Meaning |
|---|---|---|---|
| `IDF_VERSION` | yes | `v5.5.2` (`.idf-env`) | ESP-IDF installed by EIM; needs `$IDF_TOOLS_PATH/activate_idf_<IDF_VERSION>.sh` |
| `ESP_MATTER_PATH` | yes | `~/esp-matter` (`.idf-env`) | esp-matter checkout; `CMakeLists.txt` stops with an error without it. A value already set in your shell wins |
| `IDF_TOOLS_PATH` | no | `~/.espressif/tools` | where EIM put the tools; set it only if EIM installed elsewhere (also used by `tools/clangd`) |
| `ESPPORT` | no | auto-detect | serial port for flash/monitor; pin it when several boards are plugged in |
| `ESP_MATTER_DEVICE_PATH` | no | `$ESP_MATTER_PATH/device_hal/device/esp32c6_devkit_c` | esp-matter device layer; overriding it is rarely useful |

**Derived** — set by `tools/idf`; set them yourself only when not using it:

| Variable | Set from | Needed for |
|---|---|---|
| `IDF_PATH` | EIM activate script | ESP-IDF itself (`CMakeLists.txt` includes `$IDF_PATH/tools/cmake/project.cmake`) |
| `IDF_PYTHON_ENV_PATH`, `VIRTUAL_ENV` | EIM activate script | the Python venv with `idf.py`, `esptool.py`, `esp-matter-mfg-tool` |
| `PATH` += compilers, venv | EIM activate script | `riscv32-esp-elf-gcc`, `ninja`, `cmake` |
| `ESP_ROM_ELF_DIR`, `OPENOCD_SCRIPTS`, `ESP_IDF_VERSION` | EIM activate script | monitor backtrace decoding, OpenOCD |
| `PATH` += `gn`, Matter host tools | `$ESP_MATTER_PATH/export.sh` | building connectedhomeip (`gn`), `chip-cert`, `chip-tool` |
| `ZAP_INSTALL_PATH`, `_PW_ACTUAL_ENVIRONMENT_ROOT` | `$ESP_MATTER_PATH/export.sh` | Matter code generation (ZAP) and Pigweed |

`tools/idf env` prints what was resolved. The manual equivalent of `tools/idf` in an
interactive shell is:

```bash
source ~/.espressif/tools/activate_idf_v5.5.2.sh
export ESP_MATTER_PATH=~/esp-matter && source $ESP_MATTER_PATH/export.sh
```

## Working with a coding agent

The agent writes code and runs `tools/idf build` to check it compiles. **You** flash and watch
logs, then paste what matters back. That boundary is enforced twice:

- `.claude/settings.json` allows `tools/idf build|size|env|reconfigure` without prompting and **denies**
  device commands: `idf.py`/`tools/idf` flash, monitor and erase, `esptool`, `esp-matter-mfg-tool`,
  serial terminals and `/dev/cu.*`. Reading or searching code that mentions "flash" stays allowed.
- `tools/idf` itself refuses flash / monitor / erase / port arguments when it detects an agent
  shell (`CLAUDECODE` is set), which covers commands that slip past a pattern.

`CLAUDE.md` gives the agent the build commands, the no-device rule, the pin map and the
esp-matter source locations.

## Factory data and commissioning

Generate factory data **before the first commissioning** — writing it to `0x10000` (the `nvs`
partition, which also holds the Thread credentials) wipes every fabric.

```bash
tools/idf shell
esp-matter-mfg-tool -n 1 -v 0xFFF1 -p 0x8000 \
  --vendor-name "ChaikaMatter" --product-name "Template_Light" \
  --hw-ver 1 --hw-ver-str "1.0"
esptool.py --chip esp32c6 write_flash 0x10000 out/fff1_8000/<uuid>/<uuid>-partition.bin
```

`out/` holds real credentials and is git-ignored. Pairing codes are in `*-onb_codes.csv` and
`*-qrcode.png`.

Pair over BLE → Thread (a Thread Border Router must be on the network) from Apple Home, Google
Home, Home Assistant, or:

```bash
chip-tool pairing ble-thread <node> hex:<dataset> <passcode> <discriminator>
chip-tool onoff toggle <node> 1
chip-tool onoff read on-off <node> 1
```

## Battery-powered devices

The template is a mains-powered Thread router (FTD). For a battery device (example:
[esp32-c6-thread-button, branch `battery_button`](https://github.com/kochaika/esp32-c6-thread-button/tree/battery_button)):

- **Sleepy Thread child + Matter ICD:** `CONFIG_OPENTHREAD_MTD=y`, `CONFIG_ENABLE_ICD_SERVER=y`
  (LIT profile), `CONFIG_PM_ENABLE=y`, `CONFIG_IEEE802154_SLEEP_ENABLE=y`.
- **No CHIP shell** (`CONFIG_ENABLE_CHIP_SHELL=n`): its console task keeps the CPU awake.
- **Keep USB as the secondary, output-only console** (the default). The C6 powers USB down in
  light sleep, so a USB monitor disconnects or goes quiet while the device sleeps; that is not
  a hang.
- **Measure current with USB unplugged.** A connected USB port distorts the numbers.
- **Log less:** `CONFIG_LOG_DEFAULT_LEVEL_WARN` (or `_ERROR`). Every log line is time awake.
- **Debug over Matter, not the cable:** read Power Source and the diagnostics clusters with
  `chip-tool`.

---

## Updating ESP-IDF or esp-matter

Versions live side by side; each project picks its own in `.idf-env`.

1. New IDF: install it with EIM. The old one stays.
2. New esp-matter: clone it next to the old one, e.g. `~/esp-matter-v1.5`, and run its
   `install.sh` with the matching IDF activated (see setup step 2).
3. In the project, edit `.idf-env` (`IDF_VERSION`, `ESP_MATTER_PATH`), delete `build/`,
   `sdkconfig` and `managed_components/`, and build.

Other projects keep building on the old versions until you move them.

## Why not Docker?

Docker on macOS (Docker Desktop, OrbStack) cannot pass USB serial devices into a container, so
you'd build inside and flash from the host anyway, and bind-mounted Matter builds are slower.
The native toolchain from EIM plus `tools/idf` gives the same reproducibility per project.
A container is still a good fit for CI (`espressif/esp-matter` image).
