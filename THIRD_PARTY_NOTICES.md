# Drittanbieter-Komponenten

Die Firmware bindet folgende Komponenten ein (Versionen exakt gepinnt, siehe `firmware/components/board/idf_component.yml` und `firmware/dependencies.lock`). Bezug: ESP Component Registry. Die Lizenztexte liegen jeweils der Komponente bei und werden beim Build unter `firmware/managed_components/` abgelegt.

| Komponente | Version | Herkunft | Lizenz | Verwendung |
|---|---|---|---|---|
| `lvgl/lvgl` | 9.5.0 | LVGL Kft | MIT | Grafik ([ADR 0012](docs/adr/0012-lvgl-v9.md)) |
| `espressif/esp_lvgl_port` | 2.7.2 | Espressif Systems | Apache-2.0 | LVGL-Anbindung ([ADR 0013](docs/adr/0013-display-touch-treiber.md)) |
| `espressif/esp_lcd_co5300` | 2.2.0 | Espressif Systems | Apache-2.0 | Display-Treiber CO5300 |
| `espressif/esp_lcd_touch` | 1.2.1 | Espressif Systems | Apache-2.0 | Touch-Schnittstelle |
| `waveshare/esp_lcd_touch_cst9217` | 2.0.0 | Waveshare | Apache-2.0 | Touch-Treiber CST9220 |
| `espressif/esp_codec_dev` | 1.5.11 | Espressif Systems (esp-adf) | Apache-2.0 | Audio-Codec ES8311 ([ADR 0014](docs/adr/0014-audio-codec-treiber.md)) |
| ESP-IDF | 5.5.x | Espressif Systems | Apache-2.0 | Framework ([ADR 0001](docs/adr/0001-framework-esp-idf.md)) |

## Schriften
- **Montserrat** (Medium), Copyright 2011 The Montserrat Project Authors (https://github.com/JulietaUla/Montserrat), SIL Open Font License 1.1. Als Teilmenge (ASCII, Latin-1, einige Satzzeichen) in 14 und 24 px in `firmware/components/ui/assets/kuboli_font_*.c`.
- **Font Awesome Free 5** (Schriftdatei), Copyright (c) 2022 Fonticons, Inc. (https://fontawesome.com), SIL Open Font License 1.1, reservierter Schriftname „Font Awesome“. Nur die LVGL-Symbole, in denselben Dateien; die erzeugte Schrift trägt den Namen `kuboli_font_*`.
- Beide Quelldateien stammen aus LVGL 9.5.0 (`scripts/built_in_font/`). Die Lizenztexte liegen unverändert in [licenses/OFL-Montserrat.txt](licenses/OFL-Montserrat.txt) und [licenses/LICENSE-FontAwesome5.txt](licenses/LICENSE-FontAwesome5.txt) ([ADR 0017](docs/adr/0017-schrift-pipeline.md)).

## Übernommener Code
- `firmware/components/board/board_display.c`: Init-Sequenz des Panels (`k_init_cmds`) und Bereichsrundung (`rounder_cb`) aus der Waveshare-BSP `waveshare/esp32_s3_touch_amoled_2_16` v2.0.1 (`esp32_s3_touch_amoled_2_16.c`), Copyright Waveshare, Apache License 2.0. Unverändert bis auf Formatierung und Kommentare.
