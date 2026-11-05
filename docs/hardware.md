# Hardware: Waveshare ESP32-S3-Touch-AMOLED-2.16

Stand: 2026-10-16 (Phase 3). Jede Angabe mit Quelle. „Gemessen“ bedeutet: am eigenen Board ausgelesen.

## Quellen
- **[S]** Schaltplan `schematic/ESP32-S3-Touch-AMOLED-2.16-Schematic.pdf`, Seite 1 (Block-Titel in Klammern), Repo [waveshareteam/ESP32-S3-Touch-AMOLED-2.16](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16) @ `225a62bff11b5d0a0b607873860d39485a9a9685`
- **[BSP]** ESP-Component `waveshare/esp32_s3_touch_amoled_2_16` v2.0.1 (Version, die die ESP-IDF-Beispiele mit `^2.0.1` anfordern), `include/bsp/esp32_s3_touch_amoled_2_16.h`
- **[AXP]** AXP2101 Datasheet V1.0 (im Waveshare-Repo unter `examples/arduino/libraries/XPowersLib/datasheet/`)
- **[ESP]** [ESP32-S3 Datasheet v2.2](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **[WS]** [docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16)
- **[LIB]** Bibliotheken im Waveshare-Repo (XPowersLib, SensorLib, Beispiel-Treiber)
- **[QMI]** QST QMI8658A Datasheet Rev A (im Waveshare-Repo unter `examples/arduino/libraries/SensorLib/datasheet/`)
- **[PCF]** NXP PCF85063A Data Sheet Rev. 7, 2018-03-30 (ebenda; die NXP-URL lieferte am 2026-10-16 HTTP 404)
- **[M]** Gemessen auf `pc-dev`: `esptool` v5.4.0 (`flash-id`, `get-security-info`) und Kuboli-Firmware (Phase 4)

## SoC und Speicher
| Merkmal | Wert | Quelle |
|---|---|---|
| SoC | ESP32-S3R8 (QFN56), Revision v0.2, 240 MHz, 40-MHz-Quarz | [S] ESP32-S3; [M] |
| PSRAM | 8 MB im Gehäuse, **Octal**, 3,3 V (`CONFIG_SPIRAM_MODE_OCT=y`) | [ESP] S. 13 Tab. 1-1; [M] „Embedded PSRAM 8MB (AP_3v3)“; Waveshare-Beispiele `sdkconfig.defaults` |
| Flash | 16 MB, XMC XM25QH128DHIQT, Quad, 3,3 V | [S] U2; [M] Hersteller 0x20, Device 0x4018, eFuse quad/3,3 V |
| Flash-Haltbarkeit | **nicht für XM25QH128D belegt**; Schwesterchip XM25QH128A: 100.000 Lösch-/Schreibzyklen (typisch), 20 Jahre Datenerhalt, Sektor löschen 40 ms typisch. Relevant für den Spielstand ([ADR 0018](adr/0018-spielstand-format.md)) | Datenblatt XM25QH128A Rev. H (LCSC: https://wmsc.lcsc.com/wmsc/upload/file/pdf/v2/lcsc/1811072025_XMC-XM25QH128AHIG_C328463.pdf); Datenblatt des D-Typs noch suchen |
| Partitionen | NVS `0x9000` 24 KB, App `factory` `0x10000` 4 MB, Spielstand `save` `0x410000` 8 KB (2 × 4 KB, ab Phase 7) | [firmware/partitions.csv](../firmware/partitions.csv) |
| Temperatur | ESP32-S3R8 nur bis 65 °C Umgebung spezifiziert | [ESP] S. 13 |
| Sicherheit | Secure Boot und Flash-Verschlüsselung aus, Key-Blöcke leer | [M] |
| Funk | WLAN 802.11 b/g/n (2,4 GHz), Bluetooth 5 LE (kein Classic) | [ESP] S. 3 |

## GPIO-Belegung
| GPIO | Funktion | Quelle |
|---|---|---|
| 0 | BOOT-Taste (Key2) | [S] KEYS |
| 1 / 2 / 3 / 41 | SD: CMD / CLK / D0 / D3 | [S] SD-CARD; [BSP] |
| 4 / 5 / 6 / 7 | Display QSPI SIO0–3 | [S]; [BSP] |
| 8 | I²S DOUT → ES8311 DSDIN | [S] Codec; [BSP] |
| 9 | I²S BCLK | [S]; [BSP] |
| 10 | I²S DIN ← ES7210 SDOUT1 | [S] ADC; [BSP] |
| 11 | Touch INT | [S]; [BSP] |
| 12 | Display CS | [S]; [BSP] |
| 13 | RTC INT | [S] RTC |
| 14 / 15 | I²C SCL / SDA (2,2 kΩ Pull-up auf 3,3 V) | [S]; [BSP] |
| 16 | Zustand PWR-Taste (über BSS138, **gedrückt = HIGH**, Ruhe = LOW) | [S] KEYS; [M] Tastentest (die Schaltplan-Auswertung „gedrückt = LOW“ war falsch) |
| 17 / 21 | IMU INT1 / INT2 | [S] 6/9-Axis |
| 18 | dritte Taste (Key3, 10-kΩ-Pull-up) | [S] KEYS; [WS] |
| 19 / 20 | USB D− / D+ (natives USB-Serial/JTAG) | [S] USB; [M] |
| 38 | Display SCLK | [S]; [BSP] |
| 39 | Display RST | [S]; [BSP] |
| 40 | Touch RST | [S]; [BSP] |
| 42 | I²S MCLK | [S]; [BSP] |
| 43 / 44 | UART0 TX / RX (herausgeführt, kein USB-UART-Wandler) | [S] GPIO-Tabelle |
| 45 | I²S LRCK | [S]; [BSP] |
| 46 | Verstärker-Enable NS4150B (10-kΩ-Pull-down) | [S] PA&SPEAKER&MIC |

## I²C-Geräte (7-Bit-Adressen)
| Adresse | Gerät | Quelle |
|---|---|---|
| 0x18 | ES8311 (Audio-DAC) | [S] CE an AGND; [LIB] |
| 0x34 | AXP2101 (PMIC) | [LIB] XPowersLib; [M] I²C-Scan |
| 0x40 | ES7210 (Mikrofon-ADC) | [S] AD0/AD1 an AGND |
| 0x51 | PCF85063ATL (RTC) | [LIB] SensorLib |
| 0x5A | Touch CST9220 (BSP-Treiber `esp_lcd_touch_cst9217`) | [LIB]; [BSP] |
| 0x6B | QMI8658A (IMU) | [S] SA0 an GND |

I²C-Scan am Board (2026-10-16, Phase 4, `board_i2c_check()`): genau diese sechs Adressen antworten, keine weiteren [M].

## IMU (QMI8658A)
- WHO_AM_I = 0x05, Beschleunigungssensor ±4 g (8.192 LSB/g), ODR-Code 0110 (~125 Hz), Little-Endian mit Adress-Autoinkrement über CTRL1 (Default ist Big-Endian), Gyroskop aus [QMI] Tabelle 22, Sensitivitätstabelle.
- Im Datenblatt widersprüchlich: Soft-Reset-Wert 0xB0 (§5.9) bzw. 0x0B (§7.4). Kuboli nutzt den Soft-Reset nicht.
- **Achsen** (gemessen, Ruhelage ±1 g) [M]: +Z zeigt aus dem Display heraus (Display oben: z ≈ +1.000 mg), +Y zeigt von der USB-Buchse weg (USB unten: y ≈ +1.030 mg). Richtung von +X am Gehäuse noch nicht zugeordnet.
- Chiptemperatur bei Zimmertemperatur und USB-Betrieb: 27,7–28,0 °C [M].
- **Schütteln** (`gesture_shake`, hardwareunabhängig, Host-Tests): Ausschlag = | |a| − 1 g | > 700 mg, Ausschläge ≥ 300 ms auseinander, Schütteln = ≥ 3 Ausschläge in einem Ausbruch, Ausbruch endet nach 2 s Ruhe. Abgestimmt an einer Aufzeichnung (4 × Schütteln, 1 × Drehen); Gegenprobe am Board: 4 × geschüttelt → 4 erkannt, Drehen nicht gezählt [M].
- **Schwelle auf 600 mg gesetzt** nach einer Messung der größten Abweichung pro Sekunde (2026-10-16) [M]: Ruhe 3–33 mg, normales Hantieren (aufheben, tragen, umdrehen, 60 s) 56–493 mg, **sanftes** Schütteln 1.094–2.522 mg (5 Ausbrüche, bei Schwelle 400 mg alle 5 erkannt, kein Fehlalarm). 600 mg liegt mit Abstand zwischen beiden Bereichen.
- Bestätigung mit 600 mg (2026-10-16, Protokoll pro Ausschlag) [M]: 10 × „gerade noch“-Schütteln → 10 erkannt, jeweils beim 3. Ausschlag. Die ersten Ausschläge eines Schüttelns liegen oft nur bei 612–711 mg. Beim Ablegen traten einzelne Ausschläge von 644 und 706 mg auf, die mangels 3 Ausschlägen korrekt nicht zählten.

## Display und Touch
- 2,16"-AMOLED, 480 × 480, Treiber CO5300 über QSPI [WS]; [BSP].
- Kein TE-Signal am ESP32 (nur Testpad), kein Power-Enable-GPIO (über 10 kΩ fest auf 3,3 V), kein Backlight-GPIO; Helligkeit per Display-Befehl 0x51 [S] J4; [BSP].
- **In Betrieb** (2026-10-16, [M]): `esp_lcd_co5300` 2.2.0 + `esp_lvgl_port` 2.7.2 + LVGL 9.5.0 ([ADR 0013](adr/0013-display-touch-treiber.md)), QSPI 40 MHz, RGB565 mit Byte-Tausch, zwei Teilpuffer à 480 × 48 px im internen DMA-RAM. Farben korrekt, keine Bildfehler sichtbar.
- **Ausrichtung** für Kuboli (Tasten oben, USB unten): Achsen tauschen + Y spiegeln (MADCTL 0xA0). Die Grundausrichtung des Panels (MADCTL 0x00) ist um 90° im Uhrzeigersinn gedreht. `esp_lvgl_port` setzt MADCTL beim Anmelden des Displays aus seiner Rotationskonfiguration und überschreibt den Wert der Init-Sequenz [M].
- **Ränder:** Ein 2-px-Rahmen auf den äußersten Pixeln ist an allen vier Seiten sichtbar, kein Versatz. Ein 20 × 20 px großes Quadrat in der Ecke oben links ist **nicht sichtbar**: Die Display-Ecken sind abgerundet bzw. maskiert. **Radius etwa 78 px (±5)**, gemessen 2026-11-03 an Gerät 2 im Waveshare-Gehäuse (Panel und Rahmen zusammen): Zwei 2 px dicke Lineale aus 10-px-Farbblöcken ab der Ecke oben links, am oberen und am linken Rand, wurden beide erst etwa ab 65 px sichtbar (Foto des Nutzers); für eine Linie in Zeile 1 gilt sichtbar ab x = R − √(2R − 1), also R ≈ 78. Das passt zum unsichtbaren 20-px-Quadrat (es verlangt R > 68). Ein Punkt (x, y) in der Ecke ist sichtbar, wenn (R − x)² + (R − y)² ≤ R² oder x ≥ R oder y ≥ R. Die Oberfläche muss Abstand zu den Ecken halten [M].
- Touch-Controller CST9220 laut [WS]; ein Datenblatt dazu wurde nicht gefunden. Am Board meldet der Treiber `esp_lcd_touch_cst9217` 2.0.0: **Chip Type 0x9220**, ProjectID 0x542F, Auflösung 480 × 480 [M].
- **Touch in Betrieb** (2026-10-16) [M]: Ausrichtung passend zur Anzeige mit Achsen tauschen + Y spiegeln (wie in der Waveshare-BSP). Testtipps in der Haltung Tasten oben: oben links 59/52, oben rechts 449/42, unten rechts 453/445, unten links 65/442, Mitte 234/249. Der Markierungspunkt erschien jeweils unter dem Finger.

## Stromversorgung (AXP2101)
| Schiene | Verbraucher | Quelle |
|---|---|---|
| DCDC1 → VCC3V3 | ESP32, Flash, Display, Touch, IMU, SD, ES8311 digital, Verstärker, I²C-Pull-ups | [S] |
| ALDO1 → A3V3 | Analogteil ES7210 und ES8311 | [S] |
| RTCLDO → VCC-RTC | RTC, Pull-up am AXP-IRQ | [S] |
| übrige (ALDO2–4, BLDO, DLDO, DCDC2–5) | unbenutzt | [S] |

- **Eingeschaltete Schienen am Board** (2026-10-21) [M]: DCDC-Enable `0x80` = `0x0f` (DCDC1–4 an), LDO-Enable `0x90` = `0xff` (ALDO1–4, BLDO1–2, CPUSLDO, DLDO1), `0x91` = `0x01` (DLDO2). Also laufen auch die laut Schaltplan unbenutzten Ausgänge. Register 0x90 laut [AXP] §6.13.2.75: Bit 0 ALDO1 … Bit 3 ALDO4, Bit 4 BLDO1 (im Datenblatt als „aldo1“ verdruckt; XPowersLib `enableBLDO1()` nutzt Bit 4), Bit 5 BLDO2, Bit 6 CPUSLDO, Bit 7 DLDO1. **Belegung laut Schaltplan** (Pinbelegung U P1 und Spannungstabelle, 2026-10-21): Spulen nur an LX1 (LP1, DCDC1) und für Vsys/DCDC5 (LP2); LX2–LX4 ohne Spule, DCDC2–4 also nicht bestückt. Die LDO-Netze VL2_3.3V (ALDO2), VL3_3V (ALDO3), VL3_1.8V (ALDO4), VL_2.8V (BLDO2), VCL_1.2V (CPUSLDO) erscheinen nur in der Tabelle der Standardspannungen, also an keinem Verbraucher; A3V3 (ALDO1) führt zu den Codecs. Register 0x81 (DCDC immer PWM) Standard 0 = automatisch PWM/PFM [AXP] §6.13.2.69.

- **IRQ des AXP2101 an keinem GPIO**: PMIC-Ereignisse (Akku, Laden, Taste) nur per Polling über I²C [S].
- PWROK → CHIP_PU des ESP32. Eine eigene Reset-Taste gibt es nicht [S].
- PWR-Taste → AXP PWRON, parallel lesbar auf GPIO16, gedrückt = HIGH [S]; [M].
- NTC 10 kΩ am TS-Eingang (Akkutemperatur) [S].
- **Akkustecker: MX1.25, 2-polig** (geklärt 2026-11-05). [WS] nennt für dieses Board „MX1.25 lithium battery header … MX1.25 2PIN connector“ (ebenso die Seite des Schwesterboards ESP32-C6-Touch-AMOLED-2.16), und der mitgelieferte Akku, der nachweislich passt, ist als „MX1.25 2P“ beschriftet (nächster Punkt). Der Schaltplan nennt GH1.25; das gilt als Bauteilbezeichnung im Schaltplan, nicht als Steckertyp. Ein Ersatzakku braucht also einen MX1.25-Stecker, 2-polig, auf Polarität achten.
- **Mitgelieferter Akku** (Aufdruck der Antistatik-Tüte, vom Nutzer abgelesen 2026-10-18): „SKU: 33228, 3.7V 1000mA, 103030 MX1.25 2P“. Also LiPo 3,7 V, **1000 mAh** (die Angabe „mA“ meint die Kapazität), Bauform 103030 (ca. 10 × 30 × 30 mm), Stecker **MX1.25 2-polig**. Der Akku steckt und funktioniert, der Stecker passt also; die Herstellerangabe zur Kapazität ist nicht gemessen [Etikett].
- **Ladeschlussspannung einstellbar**: Register 0x64[2:0] mit 4,0 / 4,1 / 4,2 (Standard) / 4,35 / 4,4 V, Genauigkeit ±0,5 % [AXP] S. 48 §6.13.2.62, S. 23 §6.7.1. Die Register fallen beim Power-on-Reset auf den Standardwert zurück, die Firmware muss den Wert also bei jedem Start setzen. **Seit 2026-10-19 setzt die Firmware 4,1 V** (`board_pmu_set_charge_voltage()`, zurückgelesen und geprüft; einziges Register, das Kuboli im AXP2101 schreibt). Die Ladestandsanzeige zeigt bei voller Ladung dann voraussichtlich weniger als 100 %; „voll“ meldet Kuboli nach dem Ladestatus „done“.
- **Keine Strommessung** (geprüft 2026-10-18): Der 14-Bit-ADC misst nur Akku-, USB- und Systemspannung, TS-Spannung und Chiptemperatur [AXP] S. 28 §6.10. Verbrauch deshalb über Entladetests ([power.md](power.md)).
- **Ladeparameter** [AXP] S. 24 Tabelle 6-2: Ladespannung 4,2 V, Ladestrom 300 mA, Vorladestrom 125 mA, Abschaltstrom 125 mA, Sicherheits-Timer 12 h (Standardwerte). Der Ladestrom (REG 0x62, 25–1000 mA) kommt laut S. 48 §6.13.2.60 aus einer eFuse; der Wert auf diesem Board ist noch nicht gelesen. Laden fertig: VBAT über VRECHG und Ladestrom unter ITERM, dann meldet der Chip „done“ und lädt automatisch nach, wenn VBAT unter VRECHG fällt (§6.7.3.3/4).
- **Laden an/aus:** REG 0x18 Bit 1 („cell battery charge enable“), Bit 3 die Fuel Gauge [LIB] XPowersLib `XPowersAXP2101.hpp` (`enableCellbatteryCharge`/`disableCellbatteryCharge`, Commit d6997586e6). Bleibt gesetzt, solange der Akku angeschlossen ist; die Firmware schaltet das Laden bei jedem Start ein (2026-10-29, für Strommessungen am Kabel).
- **Fuel Gauge („E-Gauge 3.0“)** [AXP] S. 28 §6.11: Ladestand in REG 0xA4, an/aus über REG 0x18[3]. Empfohlen ist, Akkudaten des verwendeten Akkus in REG 0xA1 zu schreiben; ohne sie lernt die Gauge die Akkueigenschaften „automatisch“. Wie und wie schnell sie lernt und ob sie dafür volle Ladungen braucht, steht im Datenblatt nicht.

## RTC
- PCF85063ATL mit 32,768-kHz-Quarz, versorgt aus VCC-RTC = RTCLDO des AXP2101 [S].
- **Kein Backup-Akku, kein Supercap**: VBACKUP hat nur 2,2 µF [S].
- Bei ausgeschaltetem Board bleibt RTCLDO an („all voltage outputs are turned off except RTCLDO“, Akkustrom ca. 40 µA) [AXP] S. 19 §6.5.4, S. 11. Die Uhr läuft also weiter, solange der Akku steckt. Wird der Akku abgezogen, geht die Uhrzeit verloren [AXP] S. 22.
- **Praxistest bestanden** (2026-10-16, [M]): Board per PWR-Langdruck ausgeschaltet, USB abgezogen, Akku gesteckt, etwa 21 Minuten aus (14:54 bis ca. 15:16 UTC). Danach war das OS-Flag nicht gesetzt, und der Abstand RTC zu Host-Uhr betrug −88,8 s gegenüber −88,4 s vor dem Ausschalten. Die Uhr lief also durch. Die Gangabweichung lässt sich bei 1 s Auflösung über diese Zeit nicht beziffern; ein Langzeittest folgt.

## Audio
- **Wiedergabe:** ES8311 als DAC, Verstärker NS4150B (Enable GPIO46), Lautsprecher am 2-poligen Stecker P10 [S].
- **Aufnahme:** zwei analoge Mikrofone an ES7210 MIC1/MIC2 (Bias MICBIAS12). Der Mikrofoneingang des ES8311 ist unbeschaltet [S]. [WS] spricht von „digitalen“ Mikrofonen, der Schaltplan zeigt eine analoge, AC-gekoppelte Beschaltung.
- **Echounterdrückung:** Der ES8311-Ausgang wird über einen RC-Teiler als Referenz auf ES7210 MIC3 zurückgeführt [S] Block AEC.
- **Wiedergabe in Betrieb** (2026-10-16) [M]: `esp_codec_dev` 1.5.11 ([ADR 0014](adr/0014-audio-codec-treiber.md)), ES8311 im Slave-Modus mit MCLK = 256 × fs, I²S 16 kHz, 16 Bit, mono. Testton 440 Hz klingt sauber, ohne Knacken oder Verzerrung, auch bei Lautstärke 100.
- **Lautstärke** (esp_codec_dev-Skala 0–100, Testton −12 dBFS) [M]: 50 etwas zu leise, 80 grenzwertig leise, 90 angenehm, 100 noch in Ordnung. Festgelegt: Obergrenze 100; Standard zunächst 90, seit 2026-10-17 **60** und im Eltern-Menü einstellbar (90 war dem Nutzer im Alltag zu laut). Klänge werden auf höchstens −12 dBFS normalisiert, sonst wäre dieselbe Einstellung lauter als getestet. Eine Schalldruckmessung ist gestrichen (Nutzer, 2026-11-03): kein Schallpegelmesser vorhanden, und für Android gibt es keine App, die sich verlässlich empfehlen ließe (Studien der NIOSH: Android-Apps streuen je nach Gerät stark, ±3–5 dB(A) ohne Kalibrierung). Zum Vergleich: EN 71-1 misst in 50 cm; Zusammenfassungen nennen für die meisten Spielzeug-Kategorien 80–85 dB(A), den genauen Normtext haben wir nicht.
- Für Phase 13 (Mikrofon nur auf Tastendruck) relevant: ALDO1 (A3V3) versorgt den Analogteil **beider** Codecs. Wer ALDO1 abschaltet, schaltet also auch die Wiedergabe ab. Das Mikrofon allein lässt sich nur über die Stromspar-Register des ES7210 abschalten, oder indem man den I²S-Eingang nicht liest (Details in Phase 13).

## SD-Karte, Tasten, USB
- **TF-Karte in Betrieb** (2026-10-16, nur lesend) [M]: SDMMC 1-Bit über ESP-IDF `esp_vfs_fat_sdmmc_mount`, Formatieren abgeschaltet. Testkarte: 128 GB („SN128“, 121.942 MB), FAT eingebunden, Hauptverzeichnis gelesen (59 Einträge).
- **Schreibtest bestanden** (2026-10-16) [M]: `board_sd_write_test()` legt `KUBOLI_T.TXT` an (bricht ab, falls die Datei existiert), synchronisiert, liest zurück, vergleicht und löscht sie. Ergebnis ESP_OK, danach wieder 59 Einträge. Der Test lief einmalig und wird nicht bei jedem Start ausgeführt.
- TF-Slot: CMD/CLK/D0/D3 verdrahtet, D1/D2 offen. Damit geht SPI oder SDMMC 1-Bit; die BSP nutzt SDMMC 1-Bit [S]; [BSP].
- Tasten: PWR (AXP PWRON, GPIO16, gedrückt = HIGH), BOOT (GPIO0, gedrückt = LOW), Key3 (GPIO18, gedrückt = LOW) [S]; [M] Tastentest 2026-10-16.
- USB-C: CC1/CC2 mit 5,1 kΩ gegen GND (C-zu-C-Kabel funktionieren), TVS-Diode an VBUS [S]. Gemessen: `303a:1001` USB-Serial/JTAG [M].

## LVGL in den Waveshare-Beispielen
- Arduino-Beispiele: LVGL 8.4.0 mitgeliefert. [WS]/Arduino: „Use LVGL v8.4.0, do not use LVGL v9“ (Kompilierfehler).
- ESP-IDF-Beispiele: LVGL **9** (`02_lvgl_demo_v9`: `lvgl "9.*"`, weitere `^9.*`). Die BSP erlaubt `lvgl >=8,<10`.
- Die Einschränkung auf v8 gilt also nur für die Arduino-Beispiele. Auswirkung auf [ADR 0002](adr/0002-lvgl-v8.md) ist noch zu bewerten.

## Messwerte Phase 4
| Datum | Messung | Wert | Quelle |
|---|---|---|---|
| 2026-10-16 | RTC über 21 min „aus“ (nur Akku) | weitergelaufen, OS-Flag 0, Abstand zur Host-Uhr unverändert (−88,4 s → −88,8 s) | [M] `board_rtc_get()` |
| 2026-10-16 | AXP2101 REG 27 (Tastenzeiten) | Einschalten 128 ms, Ausschalten **4 s**, Langdruck-IRQ 1,5 s. Laut [AXP] ist der POR-Default für Ausschalten 6 s; der gelesene Wert wurde vermutlich von der Werks-Firmware gesetzt und bleibt erhalten, solange der Akku steckt (unbelegt) | [M] `board_pmu_power_info()` |
| 2026-10-16 | AXP2101 REG 20/21 nach dem RTC-Test | letzte Einschaltquelle 0x04 = **VBUS eingesteckt**, letzte Ausschaltquelle 0x01 = PWR-Langdruck | [M] `board_pmu_power_info()` |
| 2026-10-16 | Einschalttest ohne USB: aus per PWR 4–5 s, an per PWR ca. 1 s, dann USB | REG 20 = 0x01 (PWR-Taste), Board lief vor dem Anstecken | [M] |
| 2026-10-16 | Fuel Gauge nach Ladezeit | 99 % bei 4.095 mV (zuvor 94 % bei 4.094 mV): Prozentwert springt bei gleicher Spannung | [M] `board_pmu_read()` |
| 2026-10-16 | AXP2101 bei USB-Versorgung | VBUS gut, Akku erkannt, 4.093–4.095 mV, Fuel Gauge 94 %, Ladephase CV | [M] `board_pmu_read()` |

## Bildwiederholrate (Phase 6)
LVGL-Performance-Monitor (`LV_USE_PERF_MONITOR_LOG_MODE`), Hauptbildschirm mit animiertem Kuboli [M]:

| Stand | FPS | Zeichnen pro Bild | CPU |
|---|---|---|---|
| erster Stand (weicher Schatten, `-Os`, 160 MHz, 33-ms-Takt) | 10–22 | ~70 ms | 30–80 % |
| Schatten durch flachen Schein ersetzt, `-O2`, 240 MHz | 20–26 (begrenzt durch 33-ms-Takt) | ~15 ms | ~20 % |
| zusätzlich `CONFIG_LV_DEF_REFR_PERIOD=16`, in Ruhe | 40–44 | ~15 ms | ~20 % |
| dasselbe bei Bedienung (Knöpfe, Streicheln, Schütteln; 2 min, 394 Messwerte) | 31–49, Median 40 | meist ≤ 15 ms, max. 42 ms | ≤ 73 % |
| Vollbild-Puffer im PSRAM, alle Erweiterungen, Bedienung mit Ziehen/Rubbeln (2026-10-18, 5 min, 782 Messwerte) | Median 30; beim Ziehen 19–25, kurz bis 12 | Median 11 ms, max. 47 ms | Median 44 %, beim Ziehen 80–87 % |
| dasselbe nach vorgerenderten 112-px-Symbolen statt Laufzeit-Skalierung (2026-10-18, 4 min, 788 Messwerte) | Median 33 | – | Median 14 % |

Der weiche Schatten (`shadow_width` 40 px) um den großen abgerundeten Körper kostet im Software-Renderer den Großteil der Zeit. **Zeichenpuffer seit 2026-10-17:** zwei Puffer in voller Bildschirmgröße (480 × 480 × 2 B = 450 KB je Puffer) im PSRAM, per DMA an den QSPI-Bus (ESP32-S3: `SOC_PSRAM_DMA_CAPABLE`). **Korrektur 2026-10-20:** Tatsächlich kopiert der SPI-Treiber jedes Bild zuerst in internes DMA-RAM (ohne `psram_dma_direct`; ESP-IDF `esp_lcd_panel_io_spi.c`), bisher in Stücken bis zur vollen Bildgröße. Mit eingebundener TF-Karte schlug das bei großen Neuzeichnungen fehl, und LVGL hing. DMA direkt aus dem PSRAM (`psram_dma_direct`) erzeugt bei 40 MHz QSPI „DMA TX underflow“ (kein Bild) [M]. Seitdem Stücke von 16 Zeilen (`max_transfer_sz` = 15.360 B). Mit Streifen von 48 Zeilen sah man bei großen Bewegungen (Neigen, Kopfstand), wie Kuboli Streifen für Streifen neu gezeichnet wird; das TE-Signal fehlt (nur Testpad), eine Synchronisation mit dem Panel ist also nicht möglich. Zeichnen ins PSRAM dauert 15–46 ms pro Bild statt ~15 ms; der Nutzer bewertet das Ergebnis als flüssig [M]. Der Nutzer bewertet das Bild am Board als flüssig (2026-10-17). **Laufzeit-Skalierung** (`lv_image_set_scale`) eines 64-px-Symbols auf 112 px kostete beim Ziehen deutlich Rechenzeit; vorgerenderte Größen sind billiger [M]. **Bildschirm aus:** LVGL zeichnet Animationen (z. B. pulsierende Symbole) weiter, ~30 FPS bei ~36 % CPU (2026-10-18, für Phase 8) [M]. **Gemessen mit dem Board-Selbsttest** (Gerät 2, 2026-11-01, `tools/selftest.py`, Zähler an LVGLs Display-Ereignissen): Zeichnen 410–740 ns pro Pixel, Übergabe an das Panel ~150 ns pro Pixel (der Port blockiert dort, solange die vorige Übertragung läuft); 8–23 Bilder/s, längstes Bild ≤ 101 ms; LVGL hält die Display-Sperre in den Abläufen 56–86 % der Zeit, deshalb gehen Lage-Messungen verloren, wenn die Eingabe nur kurz auf die Sperre wartet [M]. **Seit 2026-11-01 zeichnet LVGL mit zwei Threads** (einer je Kern, ADR 0013): Zeichnen 272–481 ns pro Pixel, längstes Bild ≤ 86 ms, 10–21 Bilder/s [M].

## Freier Speicher zur Laufzeit (2026-11-03)
Gemessen an Gerät 2 (Dev-Build v0.11.1 mit `MEM`, Befehl über USB, auch im normalen Build), ohne TF-Karte. „Tiefstwert“ ist der kleinste freie Wert seit dem Start (`heap_caps_get_minimum_free_size`), „Block“ der größte zusammenhängende freie Block [M]:

| Zeitpunkt | Intern frei (Tiefstwert, Block) | DMA-fähig frei (Tiefstwert, Block) | PSRAM frei | LVGL-Heap belegt (Spitze) |
|---|---|---|---|---|
| 8 s nach dem Start | 149 KB (71 KB, 76 KB) | 142 KB (64 KB, 76 KB) | 7287 KB | 35 von 90 KB (44 KB) |
| nach dem Board-Selbsttest (Füttern, Kitzeln, Umfallen, Aufstehen, Waschen, Spielen) | 107 KB (70 KB, 31 KB) | 99 KB (63 KB, 31 KB) | 7287 KB | 36 von 90 KB (54 KB) |
| Eltern-Menü offen | 116 KB (70 KB, 31 KB) | 108 KB (63 KB, 31 KB) | 7287 KB | 50 von 88 KB (62 KB) |

Bewertung: Der Tiefstwert (70 KB intern, 63 KB DMA-fähig) entsteht beim Start und wird im Betrieb nicht unterschritten. Der größte freie Block schrumpft mit der Zeit (Zerstückelung) auf 31 KB; die Display-Übertragung braucht 15 KB am Stück (`max_transfer_sz`), das passt mit Abstand. Das PSRAM trägt fast nur die zwei Zeichenpuffer (2 × 450 KB). Der LVGL-Heap hat mit offenem Eltern-Menü noch ~26 KB Luft. **Mit TF-Karte** (Gerät 1, v0.12.0, nach 23,7 h Betrieb mit Akku-Log, 2026-11-04): intern 144 KB frei (Tiefstwert 54 KB, Block 32 KB), DMA-fähig 136 KB (46 KB, 32 KB), PSRAM 7265 KB, LVGL 36 von 90 KB (Spitze 80 KB) [M]. Die Karte kostet also ~16 KB vom internen Tiefstwert; Block und Display-Übertragung passen weiter. Die LVGL-Spitze von 80 KB lässt nur noch ~10 KB Luft – bei neuen großen Bildschirmen im Blick behalten. **Seit 2026-11-05** sind die Zwischenpuffer für halbtransparente Teile 16 statt 24 KB groß, und der Simulator prüft den schlimmsten Fall mit zwei gleichzeitigen Puffern ([ADR 0013](adr/0013-display-touch-treiber.md), Nachtrag 2026-11-05).

## Offene Punkte
- Einschalten nach dem RTC-Test: Das Board ging einmal erst an, als USB eingesteckt wurde (REG 20 = VBUS), obwohl PWR vorher mehrfach gedrückt wurde. Im Wiederholungstest schaltete PWR das Board zuverlässig ein (REG 20 = 0x01). Einmal beobachtet, nicht reproduziert; im Alltagstest (Phase 8) weiter beobachten.
- Fuel-Gauge-Prozentwert springt (94 % → 99 % bei gleicher Spannung); für die Akkuanzeige in Phase 8 bewerten.
- Ladekondensator des RTC-Quarzes (CAP_SEL 7 pF oder 12,5 pF) gegen den Quarztyp prüfen; Gangabweichung im Langzeittest messen.
- ~~Akkustecker GH1.25 oder MX1.25 am Board prüfen~~ MX1.25 (2026-11-05, siehe oben).
- Datenblatt CST9220 fehlt (Chip am Board als 0x9220 identifiziert).
- **CST9220 schlafen legen** (2026-10-20): Befehle aus SensorLib `TouchDrvCST92xx::sleep()`/`wakeup()` im Waveshare-Repo (`examples/arduino/libraries/SensorLib/src/touch/TouchDrvCST92xx.cpp`, Register in `REG/CST9xxConstants.h`, Commit `225a62b`): 16-Bit-Befehl `0xD101` (Befehlsmodus), dann `0xD105` (Schlaf); Wecken per Reset (RST GPIO40). Am Board [M]: Beim Einschlafen löst die INT-Leitung aus, ein Lesen danach scheitert (der Controller antwortet nicht) und der LVGL-Port bricht ab; deshalb vorher Interrupt und Eingabegerät abschalten. Stromaufnahme im Schlaf: nicht dokumentiert, Messung folgt.
- Funktion der unbeschrifteten Pads J3 (GND/DATA/GND) und J5–J8 unklar.
- Ladeschluss für „80 %“ anhand der Zellkennlinie festlegen (Phase 8).
