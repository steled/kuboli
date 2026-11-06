# Third-party components

The firmware includes the following components (versions pinned exactly, see `firmware/components/*/idf_component.yml` and `firmware/dependencies.lock`). Source: the ESP Component Registry. Each component ships its licence text, which the build places under `firmware/managed_components/`.

| Component | Version | Origin | Licence | Use |
|---|---|---|---|---|
| `lvgl/lvgl` | 9.6.0 | LVGL Kft | MIT | graphics ([ADR 0012](docs/adr/0012-lvgl-v9.md)) |
| `espressif/esp_lvgl_port` | 2.9.0 | Espressif Systems | Apache-2.0 | LVGL integration ([ADR 0013](docs/adr/0013-display-touch-treiber.md)) |
| `espressif/esp_lcd_co5300` | 2.2.0 | Espressif Systems | Apache-2.0 | display driver CO5300 |
| `espressif/esp_lcd_touch` | 1.2.1 | Espressif Systems | Apache-2.0 | touch interface |
| `waveshare/esp_lcd_touch_cst9217` | 2.0.0 | Waveshare | Apache-2.0 | touch driver CST9220 |
| `espressif/esp_codec_dev` | 1.6.2 | Espressif Systems (esp-adf) | Apache-2.0 | audio codec ES8311 ([ADR 0014](docs/adr/0014-audio-codec-treiber.md)) |
| ESP-IDF | 5.5.6 | Espressif Systems | Apache-2.0 | framework ([ADR 0001](docs/adr/0001-framework-esp-idf.md)) |

## Fonts
- **Montserrat** (Medium), Copyright 2011 The Montserrat Project Authors (https://github.com/JulietaUla/Montserrat), SIL Open Font License 1.1. As a subset (ASCII, Latin-1, some punctuation) in 14 and 24 px in `firmware/components/ui/assets/kuboli_font_*.c`.
- **Font Awesome Free 5** (font file), Copyright (c) 2022 Fonticons, Inc. (https://fontawesome.com), SIL Open Font License 1.1, reserved font name "Font Awesome". Only the LVGL symbols, in the same files; the generated font is named `kuboli_font_*`.
- Both source files come from LVGL 9.5.0 (`scripts/built_in_font/`). The licence texts are unchanged in [licenses/OFL-Montserrat.txt](licenses/OFL-Montserrat.txt) and [licenses/LICENSE-FontAwesome5.txt](licenses/LICENSE-FontAwesome5.txt) ([ADR 0017](docs/adr/0017-schrift-pipeline.md)).

## Code taken over
- `firmware/components/board/board_display.c`: the panel's init sequence (`k_init_cmds`) and area rounding (`rounder_cb`) from the Waveshare BSP `waveshare/esp32_s3_touch_amoled_2_16` v2.0.1 (`esp32_s3_touch_amoled_2_16.c`), Copyright Waveshare, Apache License 2.0. Unchanged except for formatting and comments.
