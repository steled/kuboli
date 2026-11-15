# Hardware: Waveshare ESP32-S3-Touch-AMOLED-2.16

As of 2026-10-16 (phase 3), extended since. Every statement has a source. "Measured" means read on our own board.

The board facts without Kuboli specifics, for other projects, are also in [steled/esp32-s3-touch-amoled-2.16-notes](https://github.com/steled/esp32-s3-touch-amoled-2.16-notes) (user, 2026-11-06). New board findings go into both.

## Sources
- **[S]** Schematic `schematic/ESP32-S3-Touch-AMOLED-2.16-Schematic.pdf`, page 1 (block titles in brackets), repository [waveshareteam/ESP32-S3-Touch-AMOLED-2.16](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16) @ `225a62bff11b5d0a0b607873860d39485a9a9685`
- **[BSP]** ESP component `waveshare/esp32_s3_touch_amoled_2_16` v2.0.1 (the version the ESP-IDF examples request with `^2.0.1`), `include/bsp/esp32_s3_touch_amoled_2_16.h`
- **[AXP]** AXP2101 datasheet V1.0 (in the Waveshare repository under `examples/arduino/libraries/XPowersLib/datasheet/`)
- **[ESP]** [ESP32-S3 datasheet v2.2](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **[WS]** [docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16)
- **[LIB]** Libraries in the Waveshare repository (XPowersLib, SensorLib, example drivers)
- **[QMI]** QST QMI8658A datasheet rev A (in the Waveshare repository under `examples/arduino/libraries/SensorLib/datasheet/`)
- **[PCF]** NXP PCF85063A data sheet rev. 7, 2018-03-30 (same place; the NXP URL returned HTTP 404 on 2026-10-16)
- **[M]** Measured on the board: `esptool` v5.4.0 (`flash-id`, `get-security-info`) and the Kuboli firmware (from phase 4)

## SoC and memory
| Property | Value | Source |
|---|---|---|
| SoC | ESP32-S3R8 (QFN56), revision v0.2, 240 MHz, 40 MHz crystal | [S] ESP32-S3; [M] |
| PSRAM | 8 MB in the package, **octal**, 3.3 V (`CONFIG_SPIRAM_MODE_OCT=y`) | [ESP] p. 13 table 1-1; [M] "Embedded PSRAM 8MB (AP_3v3)"; Waveshare examples' `sdkconfig.defaults` |
| Flash | 16 MB, XMC XM25QH128DHIQT, quad, 3.3 V | [S] U2; [M] manufacturer 0x20, device 0x4018, eFuse quad/3.3 V |
| Flash endurance | **not documented for the XM25QH128D**; sister chip XM25QH128A: 100,000 erase/program cycles (typical), 20 years data retention, sector erase 40 ms typical. Matters for the save game ([ADR 0018](adr/0018-save-game-format.md)) | XM25QH128A datasheet rev. H (LCSC: https://wmsc.lcsc.com/wmsc/upload/file/pdf/v2/lcsc/1811072025_XMC-XM25QH128AHIG_C328463.pdf); datasheet of the D type still to be found |
| Partitions | NVS `0x9000` 24 KB, app `factory` `0x10000` 4 MB, save game `save` `0x410000` 8 KB (2 × 4 KB, from phase 7); two app slots since 2026-10-23 ([ADR 0021](adr/0021-updates.md)) | [firmware/partitions.csv](../firmware/partitions.csv) |
| Temperature | ESP32-S3R8 specified up to 65 °C ambient only | [ESP] p. 13 |
| Security | Secure boot and flash encryption off, key blocks empty | [M] |
| Radio | Wi-Fi 802.11 b/g/n (2.4 GHz), Bluetooth 5 LE (no Classic) | [ESP] p. 3 |

## GPIO assignment
| GPIO | Function | Source |
|---|---|---|
| 0 | BOOT key (key 2) | [S] KEYS |
| 1 / 2 / 3 / 41 | SD: CMD / CLK / D0 / D3 | [S] SD-CARD; [BSP] |
| 4 / 5 / 6 / 7 | Display QSPI SIO0–3 | [S]; [BSP] |
| 8 | I²S DOUT → ES8311 DSDIN | [S] Codec; [BSP] |
| 9 | I²S BCLK | [S]; [BSP] |
| 10 | I²S DIN ← ES7210 SDOUT1 | [S] ADC; [BSP] |
| 11 | Touch INT | [S]; [BSP] |
| 12 | Display CS | [S]; [BSP] |
| 13 | RTC INT | [S] RTC |
| 14 / 15 | I²C SCL / SDA (2.2 kΩ pull-ups to 3.3 V) | [S]; [BSP] |
| 16 | State of the PWR key (through a BSS138, **pressed = HIGH**, idle = LOW) | [S] KEYS; [M] key test (reading the schematic as "pressed = LOW" was wrong) |
| 17 / 21 | IMU INT1 / INT2 | [S] 6/9-Axis |
| 18 | third key (key 3, 10 kΩ pull-up) | [S] KEYS; [WS] |
| 19 / 20 | USB D− / D+ (native USB Serial/JTAG) | [S] USB; [M] |
| 38 | Display SCLK | [S]; [BSP] |
| 39 | Display RST | [S]; [BSP] |
| 40 | Touch RST | [S]; [BSP] |
| 42 | I²S MCLK | [S]; [BSP] |
| 43 / 44 | UART0 TX / RX (brought out, no USB-UART bridge) | [S] GPIO table |
| 45 | I²S LRCK | [S]; [BSP] |
| 46 | Amplifier enable NS4150B (10 kΩ pull-down) | [S] PA&SPEAKER&MIC |

## I²C devices (7-bit addresses)
| Address | Device | Source |
|---|---|---|
| 0x18 | ES8311 (audio DAC) | [S] CE to AGND; [LIB] |
| 0x34 | AXP2101 (PMIC) | [LIB] XPowersLib; [M] I²C scan |
| 0x40 | ES7210 (microphone ADC) | [S] AD0/AD1 to AGND |
| 0x51 | PCF85063ATL (RTC) | [LIB] SensorLib |
| 0x5A | Touch CST9220 (BSP driver `esp_lcd_touch_cst9217`) | [LIB]; [BSP] |
| 0x6B | QMI8658A (IMU) | [S] SA0 to GND |

I²C scan on the board (2026-10-16, phase 4, `board_i2c_check()`): exactly these six addresses answer, no others [M].

## IMU (QMI8658A)
- WHO_AM_I = 0x05; accelerometer ±4 g (8,192 LSB/g), ODR code 0110 (~125 Hz), little endian with address auto-increment through CTRL1 (the default is big endian), gyroscope off [QMI] table 22, sensitivity table.
- Contradictory in the datasheet: soft reset value 0xB0 (§5.9) or 0x0B (§7.4). Kuboli does not use the soft reset.
- **Axes** (measured, at rest ±1 g) [M]: +Z points out of the display (display up: z ≈ +1,000 mg), +Y points away from the USB socket (USB down: y ≈ +1,030 mg). The direction of +X on the case is not assigned yet.
- Chip temperature at room temperature on USB: 27.7–28.0 °C [M].
- **Wake on Motion** (2026-11-09, device 2, datasheet section 12): set up as in Figure 26 (sensors off, CTRL2 21 Hz low power ±4 g, CAL1_L 100 mg, CAL1_H INT2 with initial value 0 and 16 samples blanking, CTRL9 command 0x08 with the CmdDone handshake, then CTRL7.aEN and CTRL1.INT2_EN), it works: lying still INT2 (GPIO 21) stays 0 and STATUS1.WoM 0; picked up, INT2 goes to 1 and STATUS1.WoM is 1. **Unlike section 12.4, reading STATUS1 does not set INT2 back to its initial value**: it stays 1 and changes only at the next movement. A host waking on a level therefore has to wait for the opposite of the present level [M]. In use since 2026-11-09 (`main.c`, the input task in the deep sleep). The CTRL9 handshake needs real waiting between the polls of STATUSINT: polled back to back without a delay it sometimes timed out [M].
- **Shaking** (`gesture_shake`, hardware independent, host tests): a peak = | |a| − 1 g | > 700 mg, peaks ≥ 300 ms apart, a shake = ≥ 3 peaks in one burst, a burst ends after 2 s of rest. Tuned on a recording (4 × shaking, 1 × turning); counter-check on the board: shaken 4 × → 4 detected, turning not counted [M].
- **Threshold set to 600 mg** after measuring the largest deviation per second (2026-10-16) [M]: at rest 3–33 mg, normal handling (picking up, carrying, turning over, 60 s) 56–493 mg, **gentle** shaking 1,094–2,522 mg (5 bursts, all 5 detected at a 400 mg threshold, no false alarm). 600 mg lies well between both ranges.
- Confirmed at 600 mg (2026-10-16, log per peak) [M]: 10 × "just about" shaking → 10 detected, each at the 3rd peak. The first peaks of a shake are often only 612–711 mg. Putting the board down gave single peaks of 644 and 706 mg, which correctly did not count without 3 peaks.

## Display and touch
- 2.16" AMOLED, 480 × 480, driver CO5300 over QSPI [WS]; [BSP].
- No TE signal at the ESP32 (test pad only), no power-enable GPIO (tied to 3.3 V through 10 kΩ), no backlight GPIO; brightness through display command 0x51 [S] J4; [BSP].
- **Running** (2026-10-16, [M]): `esp_lcd_co5300` 2.2.0 + `esp_lvgl_port` 2.7.2 + LVGL 9.5.0 ([ADR 0013](adr/0013-display-touch-drivers.md)), QSPI 40 MHz, RGB565 with byte swap, two partial buffers of 480 × 48 px in internal DMA RAM. Colours correct, no visible artefacts.
- **Orientation** for Kuboli (keys at the top, USB at the bottom): swap axes + mirror Y (MADCTL 0xA0). The panel's native orientation (MADCTL 0x00) is rotated 90° clockwise. `esp_lvgl_port` sets MADCTL from its rotation configuration when the display is registered and overwrites the value of the init sequence [M].
- **Edges:** a 2 px frame on the outermost pixels is visible on all four sides, no offset. A 20 × 20 px square in the top left corner is **not visible**: the display corners are rounded or masked. **Radius about 78 px (±5)**, measured 2026-11-03 on device 2 in the Waveshare case (panel and bezel together): two 2 px thick rulers of 10 px colour blocks from the top left corner, along the top and the left edge, both became visible only from about 65 px (user's photo); for a line in row 1, visible from x = R − √(2R − 1), so R ≈ 78. This fits the invisible 20 px square (it requires R > 68). A point (x, y) in the corner is visible if (R − x)² + (R − y)² ≤ R², or x ≥ R, or y ≥ R. The user interface must keep away from the corners [M].
- Touch controller CST9220 according to [WS]; no datasheet found. On the board the driver `esp_lcd_touch_cst9217` 2.0.0 reports **chip type 0x9220**, project ID 0x542F, resolution 480 × 480 [M].
- **Touch running** (2026-10-16) [M]: orientation matching the display with swap axes + mirror Y (as in the Waveshare BSP). Test taps holding the keys at the top: top left 59/52, top right 449/42, bottom right 453/445, bottom left 65/442, centre 234/249. The marker appeared under the finger each time.

## Power supply (AXP2101)
| Rail | Loads | Source |
|---|---|---|
| DCDC1 → VCC3V3 | ESP32, flash, display, touch, IMU, SD, ES8311 digital, amplifier, I²C pull-ups | [S] |
| ALDO1 → A3V3 | analogue part of ES7210 and ES8311 | [S] |
| RTCLDO → VCC-RTC | RTC, pull-up of the AXP IRQ | [S] |
| others (ALDO2–4, BLDO, DLDO, DCDC2–5) | unused | [S] |

- **Rails switched on, on the board** (2026-10-21) [M]: DCDC enable `0x80` = `0x0f` (DCDC1–4 on), LDO enable `0x90` = `0xff` (ALDO1–4, BLDO1–2, CPUSLDO, DLDO1), `0x91` = `0x01` (DLDO2). So the outputs unused according to the schematic run too. Register 0x90 per [AXP] §6.13.2.75: bit 0 ALDO1 … bit 3 ALDO4, bit 4 BLDO1 (misprinted as "aldo1" in the datasheet; XPowersLib `enableBLDO1()` uses bit 4), bit 5 BLDO2, bit 6 CPUSLDO, bit 7 DLDO1. **Assignment per the schematic** (pin-out of U P1 and the voltage table, 2026-10-21): inductors only at LX1 (LP1, DCDC1) and for Vsys/DCDC5 (LP2); LX2–LX4 without an inductor, so DCDC2–4 are not populated. The LDO nets VL2_3.3V (ALDO2), VL3_3V (ALDO3), VL3_1.8V (ALDO4), VL_2.8V (BLDO2), VCL_1.2V (CPUSLDO) only appear in the table of default voltages, so at no load; A3V3 (ALDO1) goes to the codecs. Register 0x81 (DCDC always PWM) defaults to 0 = automatic PWM/PFM [AXP] §6.13.2.69. Switching ALDO1 and the unused outputs off brought no measurable saving ([power.md](power.md)).
- **The AXP2101's IRQ is not connected to any GPIO**: PMIC events (battery, charging, key) only by polling over I²C [S].
- PWROK → CHIP_PU of the ESP32. There is no reset key of its own [S].
- PWR key → AXP PWRON, readable in parallel on GPIO16, pressed = HIGH [S]; [M].
- NTC 10 kΩ at the TS input (battery temperature) [S].
- **Battery connector: MX1.25, 2-pin** (settled 2026-11-05). [WS] says "MX1.25 lithium battery header … MX1.25 2PIN connector" for this board (so does the page of the sister board ESP32-C6-Touch-AMOLED-2.16), and the supplied battery, which demonstrably fits, is labelled "MX1.25 2P" (next point). The schematic says GH1.25; we take that as the part name in the schematic, not the connector type. A replacement battery needs an MX1.25 2-pin plug; mind the polarity.
- **Supplied battery** (print on the anti-static bag, read by the user 2026-10-18): "SKU: 33228, 3.7V 1000mA, 103030 MX1.25 2P". So a LiPo 3.7 V, **1000 mAh** ("mA" means the capacity), form factor 103030 (about 10 × 30 × 30 mm), connector **MX1.25 2-pin**. The battery is plugged in and works, so the connector fits; the stated capacity is not measured [label].
- **Charge termination voltage adjustable**: register 0x64[2:0] with 4.0 / 4.1 / 4.2 (default) / 4.35 / 4.4 V, accuracy ±0.5 % [AXP] p. 48 §6.13.2.62, p. 23 §6.7.1. The registers fall back to the default on a power-on reset, so the firmware has to set the value at every start. **Since 2026-10-19 the firmware sets 4.1 V** (`board_pmu_set_charge_voltage()`, read back and checked; the only AXP2101 register Kuboli writes). The charge percentage then probably shows less than 100 % when full; Kuboli reports "full" from the charging state "done".
- **No current measurement** (checked 2026-10-18): the 14-bit ADC measures only battery, USB and system voltage, the TS voltage and the chip temperature [AXP] p. 28 §6.10. Consumption therefore through discharge tests ([power.md](power.md)).
- **Charging parameters** [AXP] p. 24 table 6-2: charge voltage 4.2 V, charge current 300 mA, pre-charge current 125 mA, termination current 125 mA, safety timer 12 h (defaults). According to p. 48 §6.13.2.60 the charge current (REG 0x62, 25–1000 mA) comes from an eFuse; the value on this board has not been read yet. Charging done: VBAT above VRECHG and the charge current below ITERM, then the chip reports "done" and recharges automatically when VBAT falls below VRECHG (§6.7.3.3/4).
- **Charging on/off:** REG 0x18 bit 1 ("cell battery charge enable"), bit 3 the fuel gauge [LIB] XPowersLib `XPowersAXP2101.hpp` (`enableCellbatteryCharge`/`disableCellbatteryCharge`, commit d6997586e6). It stays set as long as the battery is connected; the firmware switches charging on at every start (2026-10-29, for current measurements on the cable).
- **Fuel gauge ("E-Gauge 3.0")** [AXP] p. 28 §6.11: charge level in REG 0xA4, on/off through REG 0x18[3]. The recommendation is to write the battery's data into REG 0xA1; without it the gauge learns the battery's properties "automatically". How, how fast, and whether it needs full charges for it, the datasheet does not say. **Measured:** the percentage jumps between about 3.79 and 3.67 V (58 → 21 % in 3 h at a steady voltage drop, on both devices, 2026-11-04/05); comparisons between measurements therefore go by mV/h ([power.md](power.md)).

## RTC
- PCF85063ATL with a 32.768 kHz crystal, supplied from VCC-RTC = RTCLDO of the AXP2101 [S].
- **No backup battery, no supercap**: VBACKUP has only 2.2 µF [S].
- With the board switched off RTCLDO stays on ("all voltage outputs are turned off except RTCLDO", battery current about 40 µA) [AXP] p. 19 §6.5.4, p. 11. So the clock keeps running as long as the battery is connected. If the battery is unplugged, the time is lost [AXP] p. 22.
- **Practical test passed** (2026-10-16, [M]): board switched off with a long PWR press, USB unplugged, battery connected, off for about 21 minutes. Afterwards the OS flag was not set, and the offset RTC to host clock was −88.8 s against −88.4 s before switching off. So the clock ran on. **Drift:** 0 s in 24 h (device 1, set 2026-11-03, read 2026-11-04) [M].

## Audio
- **Playback:** ES8311 as the DAC, amplifier NS4150B (enable GPIO46), speaker at the 2-pin connector P10 [S].
- **Recording:** two analogue microphones at ES7210 MIC1/MIC2 (bias MICBIAS12). The ES8311's microphone input is not connected [S]. [WS] speaks of "digital" microphones, the schematic shows an analogue, AC-coupled circuit.
- **Echo cancellation:** the ES8311 output is fed back through an RC divider as a reference to ES7210 MIC3 [S] block AEC.
- **Playback running** (2026-10-16) [M]: `esp_codec_dev` 1.5.11 ([ADR 0014](adr/0014-audio-codec-driver.md)), ES8311 in slave mode with MCLK = 256 × fs, I²S 16 kHz, 16 bit, mono. A 440 Hz test tone sounds clean, without clicks or distortion, even at volume 100.
- **Volume** (esp_codec_dev scale 0–100, test tone −12 dBFS) [M]: 50 a little too quiet, 80 borderline quiet, 90 pleasant, 100 still fine. Fixed: upper limit 100; default at first 90, since 2026-10-17 **60** and adjustable in the parents' menu (90 was too loud for the user in everyday use). Sounds are normalised to at most −12 dBFS, otherwise the same setting would be louder than tested. A sound pressure measurement was dropped (user, 2026-11-03): no sound level meter, and there is no Android app that could be recommended reliably (NIOSH studies: Android apps vary strongly by device, ±3–5 dB(A) without calibration). For comparison: EN 71-1 measures at 50 cm; summaries give 80–85 dB(A) for most toy categories, we do not have the exact text of the standard.
- **Harmless console message:** `i2s_channel_disable … the channel has not been enabled yet` before the first sound after a pause comes from `esp_codec_dev` 1.6.2 switching the channel off before setting the format, without checking it is on; ESP-IDF 5.5 just returns. It shows that the channel really is off between sounds ([backlog.md](backlog.md), 2026-11-05).
- Relevant for phase 13 (microphone on a key press only): ALDO1 (A3V3) supplies the analogue part of **both** codecs, so switching ALDO1 off also switches playback off. The microphone alone can only be switched off through the ES7210's power-down registers, or by not reading the I²S input (details in phase 13).

## SD card, keys, USB
- **TF card running** (2026-10-16, read only) [M]: SDMMC 1-bit through ESP-IDF `esp_vfs_fat_sdmmc_mount`, formatting disabled. Test card: 128 GB ("SN128", 121,942 MB), FAT mounted, root directory read (59 entries).
- **Write test passed** (2026-10-16) [M]: `board_sd_write_test()` creates `KUBOLI_T.TXT` (stops if the file exists), syncs, reads back, compares and deletes it. Result ESP_OK, 59 entries again afterwards. The test ran once and does not run at every start.
- TF slot: CMD/CLK/D0/D3 wired, D1/D2 open. So SPI or SDMMC 1-bit works; the BSP uses SDMMC 1-bit [S]; [BSP].
- Keys: PWR (AXP PWRON, GPIO16, pressed = HIGH), BOOT (GPIO0, pressed = LOW), key 3 (GPIO18, pressed = LOW) [S]; [M] key test 2026-10-16.
- USB-C: CC1/CC2 with 5.1 kΩ to GND (C-to-C cables work), TVS diode at VBUS [S]. Measured: `303a:1001` USB Serial/JTAG [M].

## LVGL in the Waveshare examples
- Arduino examples: LVGL 8.4.0 bundled. [WS]/Arduino: "Use LVGL v8.4.0, do not use LVGL v9" (compile errors).
- ESP-IDF examples: LVGL **9** (`02_lvgl_demo_v9`: `lvgl "9.*"`, others `^9.*`). The BSP allows `lvgl >=8,<10`.
- The restriction to v8 applies to the Arduino examples only. Kuboli uses LVGL 9 ([ADR 0012](adr/0012-lvgl-v9.md), superseding [ADR 0002](adr/0002-lvgl-v8.md)).

## Measurements in phase 4
| Date | Measurement | Value | Source |
|---|---|---|---|
| 2026-10-16 | RTC over 21 min "off" (battery only) | kept running, OS flag 0, offset to the host clock unchanged (−88.4 s → −88.8 s) | [M] `board_rtc_get()` |
| 2026-10-16 | AXP2101 REG 27 (key times) | power on 128 ms, power off **4 s**, long-press IRQ 1.5 s. According to [AXP] the POR default for power off is 6 s; the value read was probably set by the factory firmware and stays as long as the battery is connected (unconfirmed) | [M] `board_pmu_power_info()` |
| 2026-10-16 | AXP2101 REG 20/21 after the RTC test | last power-on source 0x04 = **VBUS plugged in**, last power-off source 0x01 = long PWR press | [M] `board_pmu_power_info()` |
| 2026-10-16 | Power-on test without USB: off with PWR 4–5 s, on with PWR about 1 s, then USB | REG 20 = 0x01 (PWR key), board was running before plugging in | [M] |
| 2026-10-16 | Fuel gauge after charging | 99 % at 4,095 mV (before 94 % at 4,094 mV): the percentage jumps at the same voltage | [M] `board_pmu_read()` |
| 2026-10-16 | AXP2101 on USB supply | VBUS good, battery detected, 4,093–4,095 mV, fuel gauge 94 %, charging phase CV | [M] `board_pmu_read()` |

## Frame rate (phase 6)
LVGL performance monitor (`LV_USE_PERF_MONITOR_LOG_MODE`), main screen with an animated Kuboli [M]:

| State | FPS | Drawing per frame | CPU |
|---|---|---|---|
| first state (soft shadow, `-Os`, 160 MHz, 33 ms period) | 10–22 | ~70 ms | 30–80 % |
| shadow replaced by a flat glow, `-O2`, 240 MHz | 20–26 (limited by the 33 ms period) | ~15 ms | ~20 % |
| plus `CONFIG_LV_DEF_REFR_PERIOD=16`, idle | 40–44 | ~15 ms | ~20 % |
| the same while used (buttons, stroking, shaking; 2 min, 394 samples) | 31–49, median 40 | mostly ≤ 15 ms, max. 42 ms | ≤ 73 % |
| full-screen buffers in PSRAM, all extensions, use with dragging/rubbing (2026-10-18, 5 min, 782 samples) | median 30; while dragging 19–25, briefly down to 12 | median 11 ms, max. 47 ms | median 44 %, while dragging 80–87 % |
| the same after pre-rendered 112 px symbols instead of scaling at run time (2026-10-18, 4 min, 788 samples) | median 33 | – | median 14 % |

The soft shadow (`shadow_width` 40 px) around the large rounded body takes most of the time in the software renderer. **Draw buffers since 2026-10-17:** two full-screen buffers (480 × 480 × 2 B = 450 KB each) in PSRAM, by DMA to the QSPI bus (ESP32-S3: `SOC_PSRAM_DMA_CAPABLE`). **Correction 2026-10-20:** in fact the SPI driver first copies every frame into internal DMA RAM (without `psram_dma_direct`; ESP-IDF `esp_lcd_panel_io_spi.c`), until then in chunks up to the full frame size. With the TF card mounted this failed for large redraws, and LVGL hung. DMA directly from PSRAM (`psram_dma_direct`) gives "DMA TX underflow" at 40 MHz QSPI (no picture) [M]. Since then chunks of 16 lines (`max_transfer_sz` = 15,360 B). With strips of 48 lines one could see Kuboli redrawn strip by strip during large movements (tilting, headstand); the TE signal is missing (test pad only), so synchronising with the panel is not possible. Drawing into PSRAM takes 15–46 ms per frame instead of ~15 ms; the user judges the result as smooth (2026-10-17) [M]. **Scaling at run time** (`lv_image_set_scale`) of a 64 px symbol to 112 px cost a lot of time while dragging; pre-rendered sizes are cheaper [M]. **Screen off:** LVGL kept drawing animations (e.g. pulsing symbols), ~30 FPS at ~36 % CPU (2026-10-18, for phase 8; fixed since) [M]. **Measured with the board self-test** (device 2, 2026-11-01, `tools/selftest.py`, counters at LVGL's display events): drawing 410–740 ns per pixel, handing over to the panel ~150 ns per pixel (the port blocks there while the previous transfer runs); 8–23 frames/s, longest frame ≤ 101 ms; LVGL holds the display lock 56–86 % of the time in the sequences, so tilt readings get lost if the input waits only briefly for the lock [M]. **Since 2026-11-01 LVGL draws with two threads** (one per core, ADR 0013): drawing 272–481 ns per pixel, longest frame ≤ 86 ms, 10–21 frames/s [M]. With 16 KB layer chunks (2026-11-05) drawing did not get slower (e.g. feeding 512 → 344–485 ns per pixel).

## Free memory at run time (2026-11-03)
Measured on device 2 (developer build v0.11.1 with `MEM`, a command over USB, also in the normal build), without a TF card. "Lowest" is the smallest free value since the start (`heap_caps_get_minimum_free_size`), "block" the largest contiguous free block [M]:

| Moment | Internal free (lowest, block) | DMA-capable free (lowest, block) | PSRAM free | LVGL heap used (peak) |
|---|---|---|---|---|
| 8 s after the start | 149 KB (71 KB, 76 KB) | 142 KB (64 KB, 76 KB) | 7287 KB | 35 of 90 KB (44 KB) |
| after the board self-test (feeding, tickling, falling over, getting up, washing, playing) | 107 KB (70 KB, 31 KB) | 99 KB (63 KB, 31 KB) | 7287 KB | 36 of 90 KB (54 KB) |
| parents' menu open | 116 KB (70 KB, 31 KB) | 108 KB (63 KB, 31 KB) | 7287 KB | 50 of 88 KB (62 KB) |

Assessment: the lowest value (70 KB internal, 63 KB DMA-capable) arises at the start and is not undercut during operation. The largest free block shrinks over time (fragmentation) to 31 KB; the display transfer needs 15 KB in one piece (`max_transfer_sz`), which fits with room to spare. PSRAM holds almost only the two draw buffers (2 × 450 KB). **With a TF card** (device 1, v0.12.0, after 23.7 h with the battery log, 2026-11-04): internal 144 KB free (lowest 54 KB, block 32 KB), DMA-capable 136 KB (46 KB, 32 KB), PSRAM 7265 KB, LVGL 36 of 90 KB (peak 80 KB) [M]. So the card costs ~16 KB of the internal lowest value. The LVGL peak of 80 KB left only ~10 KB; **since 2026-11-05** the chunks for semi-transparent parts are 16 KB instead of 24 KB (two draw threads may hold one each), and the simulator checks that worst case ([ADR 0013](adr/0013-display-touch-drivers.md), amendment 2026-11-05).

## Open points
- Power-on after the RTC test: once the board only came on when USB was plugged in (REG 20 = VBUS), although PWR had been pressed several times before. In a repeat test PWR switched the board on reliably (REG 20 = 0x01). Seen once, not reproduced; keep watching in everyday use (phase 8).
- Fuel gauge percentage jumps (94 % → 99 % at the same voltage; 58 → 21 % between 3.79 and 3.67 V).
- Check the RTC crystal's load capacitor (CAP_SEL 7 pF or 12.5 pF) against the crystal type.
- CST9220 datasheet missing (chip identified on the board as 0x9220).
- **Putting the CST9220 to sleep** (2026-10-20): commands from SensorLib `TouchDrvCST92xx::sleep()`/`wakeup()` in the Waveshare repository (`examples/arduino/libraries/SensorLib/src/touch/TouchDrvCST92xx.cpp`, registers in `REG/CST9xxConstants.h`, commit `225a62b`): 16-bit command `0xD101` (command mode), then `0xD105` (sleep); wake by reset (RST GPIO40). On the board [M]: falling asleep triggers the INT line, a read afterwards fails (the controller does not answer) and the LVGL port aborts; so switch the interrupt and the input device off first. Current in sleep: not documented.
- Function of the unlabelled pads J3 (GND/DATA/GND) and J5–J8 unclear.
- Choose the charge termination for "80 %" from the cell's curve (phase 8).
- **The panel shows its memory at "display on"** (2026-11-13, device 2): after a start, a quiet start or the deep standby the CO5300's memory is empty (white) or holds an old picture, and it is visible until LVGL has drawn the next one. So the firmware sends "display on" only after the first refresh (`board_display.c`) [M].
- **The IMU keeps its settings over a restart of the ESP32** (2026-11-14, device 2): after the night's deep sleep (a restart) the QMI8658A was still in Wake on Motion. Writing CTRL1/CTRL2/CTRL7 does not leave it; it takes the exit sequence of section 12.6 (sensors off, CAL1 0, CTRL9 command 0x08). `board_imu_init()` runs it at every start [M].
- **The deep sleep timer runs on the internal RC oscillator** (2026-11-15, device 2): over 11.5 h it fired ~8 min early (~1.2 % fast). The night's wake timer therefore may come before the end of the night rest; the board then sleeps again for the rest (ADR 0025) [M].
