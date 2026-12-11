# Agent notes

Matter-over-Thread firmware for a Seeed XIAO ESP32-C6, built on esp-matter + ESP-IDF.

## Building

- Build **only** with `tools/idf build` from the project root. It loads ESP-IDF and esp-matter
  from `.idf-env` in a fresh shell; never source EIM scripts or call `idf.py` directly.
- `tools/idf -V debug build` builds the debug variant (`sdkconfig.defaults.debug` on top: CHIP
  shell on the USB-C console) in `build-debug/`. Code for it sits under `#if CONFIG_ENABLE_CHIP_SHELL`.
- No `set-target` needed: the target comes from `CONFIG_IDF_TARGET` in `sdkconfig.defaults`.
- Builds fail at CMake configure in a git repo with **no commits** (esp_insights runs
  `git describe`). If you see `head-ref ... No such file`, tell the user to make a first commit.
- After changing `sdkconfig.defaults*`, delete `sdkconfig` before building: the defaults only
  apply when `sdkconfig` is regenerated.
- Every build (or `tools/idf reconfigure`) refreshes `build/compile_commands.json` for clangd.

## The device is off-limits

**Never flash, monitor, erase, run esptool / esp-matter-mfg-tool, or open `/dev/cu.*`.**
The user flashes and watches logs. `tools/idf` refuses those commands in agent shells and
`.claude/settings.json` denies them. When you need runtime behaviour, ask the user to flash and
paste the relevant part of the monitor log.

Why: the board is often commissioned into the user's home. Writing factory data or erasing nvs
(0x10000) wipes the Thread credentials and every fabric, and a bad flash can take a device
offline that the user then has to re-pair by hand.

## Git

**Never commit, stage or push.** The user reviews and commits everything that goes into git.

## Reference sources (read-only)

- esp-matter: `$ESP_MATTER_PATH` (default `~/esp-matter`); data model in
  `components/esp_matter/data_model/generated/`, examples in `examples/`.
- connectedhomeip: `$ESP_MATTER_PATH/connectedhomeip/connectedhomeip/src/app/clusters/`.
- ESP-IDF: `~/.espressif/<IDF_VERSION>/esp-idf`.

## XIAO ESP32-C6 pins

| GPIO | Use | Notes |
|---|---|---|
| 3 | RF switch enable | reserved, drive LOW, never repurpose |
| 14 | antenna select | reserved, 0 = onboard ceramic, 1 = U.FL |
| 9 | BOOT button | short press toggles the light, hold 5 s = factory reset |
| 15 | built-in user LED | active low |

## esp-matter gotchas worth knowing

- Attribute changes reach hardware through `app_attribute_update_cb` (PRE_UPDATE) →
  `app_driver_attribute_update()`. Change state from code with `attribute::update()`, not by
  touching the GPIO, so controllers see it.
- esp-matter's `device_hal/led_driver` assumes a single WS2812 on GPIO8 (DevKit). Don't use it
  on the XIAO.
