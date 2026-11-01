# ADR 0013: Display- und Touch-Treiber: Einzelkomponenten statt Waveshare-BSP

Status: akzeptiert (2026-10-16)

## Kontext
Für Display (CO5300, QSPI, 480 × 480) und Touch (CST9220, I²C 0x5A) braucht Phase 4 Treiber und eine Anbindung an LVGL 9.5 ([ADR 0012](0012-lvgl-v9.md)). Die bisherigen Board-Treiber (I²C, AXP2101, Tasten, RTC, IMU) sind eigene, schlanke Implementierungen nach Datenblatt in `components/board/`.

Geprüft am 2026-10-16 (Pakete aus der ESP Component Registry heruntergeladen, Lizenzdateien gelesen):

| Komponente | Herkunft | Version | Lizenz |
|---|---|---|---|
| `waveshare/esp32_s3_touch_amoled_2_16` (BSP) | Waveshare | 2.0.1 (04.07.2026) | Apache-2.0 |
| `espressif/esp_lcd_co5300` | Espressif, esp-iot-solution | 2.2.0 (10.09.2026) | Apache-2.0 |
| `waveshare/esp_lcd_touch_cst9217` | Waveshare | 2.0.0 (18.06.2026) | Apache-2.0 |
| `espressif/esp_lcd_touch` | Espressif, esp-bsp | 1.2.1 (10.12.2025) | Apache-2.0 |
| `espressif/esp_lvgl_port` | Espressif, esp-bsp | 2.9.0 (07.08.2026); 2.7.2 (25.02.2026) | Apache-2.0 |
| `lvgl/lvgl` | LVGL | 9.5.0 | MIT |

Die BSP bringt außerdem `espressif/esp_lvgl_adapter ~0.6` (Version 0.x, seit Juni 2026), `esp_codec_dev`, SPIFFS/FAT und LEDC mit. Sie initialisiert den I²C-Bus selbst, was mit unserem `board_i2c` kollidiert. Das Panel-spezifische Wissen steckt in einer Init-Sequenz aus 15 Befehlen (`lcd_init_cmds` in `esp32_s3_touch_amoled_2_16.c`) und in den Touch-Flags (`swap_xy = 1`, `mirror_y = 1`).

## Optionen
1. **Komplette Waveshare-BSP.** Am schnellsten lauffähig. Nachteile: viele Abhängigkeiten, darunter eine junge 0.x-Komponente; doppelte Bus- und Geräteverwaltung neben `board`; Code, den wir nicht brauchen, auch im Kinderprodukt.
2. **Einzelkomponenten plus eigene dünne Schicht.** `esp_lcd_co5300` (Espressif) und `esp_lcd_touch_cst9217` (Waveshare) als gepinnte Treiber, `esp_lvgl_port` für die Anbindung an LVGL. Die Init-Sequenz und die Touch-Ausrichtung werden mit Quellen- und Lizenzhinweis übernommen; `board_display`/`board_touch` nutzen unseren gemeinsamen I²C-Bus.
3. **Alles selbst schreiben** (QSPI-Panel-Treiber, Touch-Protokoll). Volle Kontrolle, aber hoher Aufwand. Für den CST9220 gibt es kein öffentliches Datenblatt (siehe [hardware.md](../hardware.md)), wir müssten also ohnehin Waveshares Code nachbauen.

## Entscheidung
**Option 2.** Gepinnt:
- `espressif/esp_lcd_co5300` 2.2.0
- `waveshare/esp_lcd_touch_cst9217` 2.0.0, dazu `espressif/esp_lcd_touch` 1.2.1
- `espressif/esp_lvgl_port` 2.7.2, weil sie seit acht Monaten verfügbar ist; 2.8 und 2.9 bringen nur RGB-, MIPI- und USB-Neuerungen, die das Board nicht nutzt
- `lvgl/lvgl` 9.5.0

Alle Versionen stehen exakt (`==`) im Manifest, `dependencies.lock` wird eingecheckt.

## Konsequenzen
- Die übernommene Init-Sequenz steht in `board_display.c` mit Herkunft (Waveshare-BSP 2.0.1, Apache-2.0) und Copyright-Hinweis. Im Repo kommt eine Datei `THIRD_PARTY_NOTICES.md` dazu, die alle eingebundenen Fremdkomponenten mit Lizenz auflistet. Apache-2.0 verlangt bei Weitergabe den Lizenztext und Hinweise auf Änderungen.
- Die Netzwerk-Prüfung und die SBOM-Prüfung decken die neuen Komponenten automatisch mit ab.
- Updates der IDF-Komponenten: Ob Renovate den IDF Component Manager unterstützt, ist nicht geprüft. Bis das geklärt ist, gibt es eine manuelle Prüfung pro Phase (offener Punkt in [STATUS.md](../STATUS.md)).
- Ein späterer Wechsel auf die BSP bleibt möglich, weil `board_display`/`board_touch` eine eigene schmale Schnittstelle haben.

## Nachtrag 2026-11-01: LVGL zeichnet mit zwei Threads
Der Board-Selbsttest (ADR 0019 Schritt 9, Teil 3) zeigte: Zeichnen kostet 410–740 ns je Pixel, LVGL hält die Display-Sperre 56–86 % der Zeit. Gemessen am zweiten Gerät, je drei Läufe aller Abläufe:
- **Gewählt: `LV_OS_FREERTOS` mit zwei Zeicheneinheiten** (`LV_DRAW_SW_DRAW_UNIT_CNT=2`): LVGL zeichnet in zwei Threads, einer je Kern. Zeit je Pixel −23 bis −38 %, längstes Bild 73–86 statt 87–101 ms, Bildrate beim Umfallen 14,6 statt 11,9/s. LVGL nutzt die gewonnene Zeit für mehr Bilder, der Anteil mit gehaltener Sperre bleibt etwa gleich. Die Threads (Priorität 3, unter LVGL-Task und Eingabe) brauchen ~1,8 KB Stapel; sie bekommen 12 KB wie der LVGL-Task. Light Sleep bei dunklem Bildschirm unverändert. Alle Sperren laufen weiter über `lvgl_port_lock()`; LVGLs eigene Sperre sitzt darin. Drei unbenutzte Hilfsfunktionen aus `freertos/atomic.h` warnen in `lv_freertos.c`; nur dort abgeschaltet (`firmware/CMakeLists.txt`).
- Verworfen: 64 KB Daten-Cache mit 64-Byte-Zeilen: allein ~8 %, zusätzlich zu den Threads nichts messbar; er kostet 32 KB internes RAM.
- Nicht möglich: die SIMD-Routinen von esp_lvgl_port (nur für LVGL 9.1); Schatten-Cache (Kuboli hat keinen echten Schatten mehr).
- Nicht gewählt: Zeichenpuffer als Streifen im internen RAM; man sah dann, wie Kuboli Streifen für Streifen neu gezeichnet wird (Nutzer, Phase 6).
