# ADR 0013: Display and touch drivers: single components instead of the Waveshare BSP

Status: accepted (2026-10-16), amended 2026-11-01 and 2026-11-05

## Context
For the display (CO5300, QSPI, 480 × 480) and touch (CST9220, I²C 0x5A), phase 4 needs drivers and an integration with LVGL 9.5 ([ADR 0012](0012-lvgl-v9.md)). The other board drivers so far (I²C, AXP2101, keys, RTC, IMU) are our own slim implementations after the datasheets in `components/board/`.

Checked on 2026-10-16 (packages downloaded from the ESP Component Registry, licence files read):

| Component | Origin | Version | Licence |
|---|---|---|---|
| `waveshare/esp32_s3_touch_amoled_2_16` (BSP) | Waveshare | 2.0.1 (2026-07-04) | Apache-2.0 |
| `espressif/esp_lcd_co5300` | Espressif, esp-iot-solution | 2.2.0 (2026-09-10) | Apache-2.0 |
| `waveshare/esp_lcd_touch_cst9217` | Waveshare | 2.0.0 (2026-06-18) | Apache-2.0 |
| `espressif/esp_lcd_touch` | Espressif, esp-bsp | 1.2.1 (2025-12-10) | Apache-2.0 |
| `espressif/esp_lvgl_port` | Espressif, esp-bsp | 2.9.0 (2026-08-07); 2.7.2 (2026-02-25) | Apache-2.0 |
| `lvgl/lvgl` | LVGL | 9.5.0 | MIT |

The BSP also brings `espressif/esp_lvgl_adapter ~0.6` (version 0.x, since June 2026), `esp_codec_dev`, SPIFFS/FAT and LEDC. It initialises the I²C bus itself, which collides with our `board_i2c`. The panel-specific knowledge is in an init sequence of 15 commands (`lcd_init_cmds` in `esp32_s3_touch_amoled_2_16.c`) and in the touch flags (`swap_xy = 1`, `mirror_y = 1`).

## Options
1. **The complete Waveshare BSP.** Running fastest. Drawbacks: many dependencies, among them a young 0.x component; duplicate bus and device management next to `board`; code we do not need, also in the children's product.
2. **Single components plus a thin layer of our own.** `esp_lcd_co5300` (Espressif) and `esp_lcd_touch_cst9217` (Waveshare) as pinned drivers, `esp_lvgl_port` for the LVGL integration. The init sequence and the touch orientation are taken over with a source and licence notice; `board_display`/`board_touch` use our shared I²C bus.
3. **Write everything ourselves** (QSPI panel driver, touch protocol). Full control, but a lot of work. There is no public datasheet for the CST9220 (see [hardware.md](../hardware.md)), so we would have to rebuild Waveshare's code anyway.

## Decision
**Option 2.** Pinned:
- `espressif/esp_lcd_co5300` 2.2.0
- `waveshare/esp_lcd_touch_cst9217` 2.0.0, plus `espressif/esp_lcd_touch` 1.2.1
- `espressif/esp_lvgl_port` 2.7.2, because it has been available for eight months; 2.8 and 2.9 only bring RGB, MIPI and USB features the board does not use (later updated to 2.9.0 by Renovate)
- `lvgl/lvgl` 9.5.0 (later 9.6.0)

All versions are exact (`==`) in the manifest, `dependencies.lock` is checked in.

## Consequences
- The init sequence taken over is in `board_display.c` with its origin (Waveshare BSP 2.0.1, Apache-2.0) and the copyright notice. The repository gets a file `THIRD_PARTY_NOTICES.md` listing all included third-party components with their licences. Apache-2.0 requires the licence text and notices of changes when redistributing.
- The network check and the SBOM check cover the new components automatically.
- Updates of the IDF components: Renovate maintains them (the lock file is regenerated in the IDF container, [ADR 0011](0011-toolchain-ci.md)).
- Switching to the BSP later stays possible, because `board_display`/`board_touch` have a narrow interface of their own.

## Amendment 2026-11-01: LVGL draws with two threads
The board self-test (ADR 0019 step 9, part 3) showed: drawing costs 410–740 ns per pixel, LVGL holds the display lock 56–86 % of the time. Measured on the second device, three runs of every sequence:
- **Chosen: `LV_OS_FREERTOS` with two draw units** (`LV_DRAW_SW_DRAW_UNIT_CNT=2`): LVGL draws in two threads, one per core. Time per pixel −23 to −38 %, longest frame 73–86 instead of 87–101 ms, frame rate while falling over 14.6 instead of 11.9/s. LVGL uses the time gained for more frames, the share with the lock held stays about the same. The threads (priority 3, below the LVGL task and the input) need ~1.8 KB of stack; they get 12 KB like the LVGL task. Light sleep with a dark screen unchanged. All locking still goes through `lvgl_port_lock()`; LVGL's own lock sits inside it. Three unused helpers from `freertos/atomic.h` warn in `lv_freertos.c`; switched off only there (`firmware/CMakeLists.txt`).
- Rejected: a 64 KB data cache with 64-byte lines: ~8 % alone, nothing measurable on top of the threads; it costs 32 KB of internal RAM.
- Not possible: the SIMD routines of esp_lvgl_port (only for LVGL 9.1); the shadow cache (Kuboli has no real shadow any more).
- Not chosen: draw buffers as strips in internal RAM; one could then see Kuboli redrawn strip by strip (user, phase 6).

## Amendment 2026-11-05: chunks for semi-transparent parts 16 instead of 24 KB
After a day of everyday use device 1 reached a peak of 80 of 90 KB in the LVGL heap, the 32-bit simulator no more than 62.5 KB in any of its 182 tests. Probable cause (not measured directly): LVGL draws parts with `style_opa` < 255 in chunks through a "simple layer" (`LV_DRAW_LAYER_SIMPLE_BUF_SIZE`, default 24 KB) from its own heap; with two draw units two such buffers can be held at the same time, in the simulator (one unit) only one. 62.5 + 24 KB would leave ~3.5 KB free in the worst case; if the heap is not enough, LVGL leaves parts out (the memory assert is off).
- **Chosen (user):** 16 KB chunks (`CONFIG_LV_DRAW_LAYER_SIMPLE_BUF_SIZE=16384`, the same in the simulator). Board self-test on device 2, two runs: time per pixel not worse (feeding 512 → 485/344 ns, washing 695 → 430/278 ns, the others similar), all checks passed. Simulator images unchanged.
- **Guard:** after every test the 32-bit simulator checks that the peak + a second chunk + 4 KB reserve fit into the heap (`simulator/sim.c`, `LVGL_HEAP_SPARE`); with 24 KB 7 tests failed (the PIN pages), with 16 KB none.
- Not chosen: enlarging the LVGL heap by 16 KB (lowest internal RAM with a TF card 54 → ~38 KB); an additional heap in PSRAM (the biggest change, objects there draw more slowly). Limiting `LV_DRAW_LAYER_MAX_MEMORY` would have made the threads wait for each other and has to be as large as the largest object for rotated parts.
