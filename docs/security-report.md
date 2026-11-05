# Sicherheits- und Privatsphäre-Bericht

Phase 11 ([PROJEKT-PROMPT.md](PROJEKT-PROMPT.md)). Bedrohungen und Schnittstellen: [threat-model.md](threat-model.md).

## Stand
- **Datum:** 2026-10-29, abgeschlossen 2026-11-03
- **Firmware:** v0.11.1 (Tag auf Commit `a9a2a6b`). `kuboli.bin` auf Gerät 1, lokal mit `tools/release.sh` gebaut: SHA-256 `ae164ac66a6a098ffb9dc598a0c6912f2bca6d893a60dfc7b6aaeaaf327dd059`. Der CI-Build im GitHub-Release (`SHA256SUMS`): `2b3a222051f2092265b9ee488dc0eabe4528d7f4163a7abc6af77b5b11e1fd0b`. Beide stammen aus demselben Commit und unterscheiden sich nur durch die Bauzeit (71 Byte verglichen): App-Beschreibung (Datum und Uhrzeit, daraus der ELF-SHA-256), Prüfsumme am Ende des Abbilds und die Bauzeit als Rückfallwert für die Uhr (`main.c`, `__DATE__`/`__TIME__`). Seit 2026-11-03 sind die Builds bitgleich (ADR 0022): Zwei Builds desselben Stands zu verschiedenen Zeiten ergaben dieselbe `kuboli.bin`; `tools/verify-release.sh` prüft den lokalen Build gegen das GitHub-Release. Erster Nachweis mit **v0.12.0** (2026-11-03): Bootloader, Partitionstabelle, `ota_data_initial.bin` und `kuboli.bin` (SHA-256 `c84608c23b6712b5af7bd0a19e9aab4305de1ec3380f9a8d65b3389052024a47`) sind bitgleich. **v0.13.0** (2026-11-05, nachträglich aus einem frischen Klon am Tag gebaut): bitgleich, `kuboli.bin` SHA-256 `8b50ee65d163dc4e67915993172db9c6ded5674d354733d9b37a5f4dc2c6f57d`; diese Firmware läuft auf Gerät 1.
- **ESP-IDF** 5.5.6 (Docker-Image per Digest gepinnt), **LVGL** 9.6.0, **esp_codec_dev** 1.6.2, **esp_lvgl_port** 2.9.0, **esp_lcd_co5300** 2.2.0, **esp_lcd_touch** 1.2.1, **esp_lcd_touch_cst9217** 2.0.0 (`firmware/dependencies.lock`).

## Ergebnisse
| # | Punkt | Ergebnis |
|---|---|---|
| 1 | Bedrohungsmodell | [threat-model.md](threat-model.md) |
| 2 | Binär-Audit | ✔ automatisch bei jedem Firmware-Build (`tools/network-gate.sh`), selbst getestet (`tools/tests/test-network-gate.sh`) |
| 3 | Funk-Test am laufenden Gerät | **zurückgestellt (Nutzer):** Bei jedem Build belegt das Gate, dass kein Funkteil gelinkt ist. Der Mitschnitt am Gerät braucht Monitor-Modus, mit der Laptop-Karte nur unter Linux (B6); Anleitung und Skript in [tools/network-audit/](../tools/network-audit/README.md) |
| 4 | Lieferkette | ✔ keine offene CVE, die uns betrifft (siehe unten) |
| 5 | Code-Sicherheit | ✔ Sanitizer, Fuzzing, statische Analyse; Stack-Schutz neu eingeschaltet |
| 6 | Secure Boot v2 / Flash-Verschlüsselung | erklärt; nicht umsetzen (Nutzer, 2026-10-29) |
| 7 | Kindersicherheit | ✔ Mikrofon gesperrt und nachgewiesen, keine personenbezogenen Daten, Akku- und Lautstärkeschutz |

### 2. Binär-Audit
Das Gate läuft im Firmware-Build und bricht ihn bei einem Fund ab. Es prüft am gebauten ELF:
- **Kein Funk, kein Netz:** keine Symbole von WLAN, Bluetooth/BLE, lwIP und TCP/IP, HTTP, MQTT, TLS.
- **Kein Funkteil:** kein Code für PHY, RF-Kalibrierung oder Koexistenz im Flash oder RAM. Ohne ihn kann der Chip nicht senden. Die Einsprungadressen in den Chip-ROM (Typ `A` im Linker-Skript) gibt es in jedem ESP32-S3; sie laufen nur, wenn Code aus der Firmware sie aufruft.
- **Keine fremden Adressen:** keine URLs, Hostnamen oder IP-Adressen in den geflashten Daten. Ausnahmen nur mit Begründung in `tools/network-gate-allowlist.txt` (Doku-Links in ESP-IDF-Fehlermeldungen, Log-Namen von `esp_lcd`).
- **Mikrofon gesperrt** ([ADR 0024](adr/0024-mikrofon-sperre.md)): Kconfig aus, Lesen von I²S beim Linken gesperrt, die echte Lesefunktion nicht gelinkt, kein ES7210-Treiber.
- **Komponenten:** die Liste aller einkompilierten Pakete liefert die SBOM (`build/kuboli.spdx`, SPDX, `esp-idf-sbom` 1.4.0), im Release-Artefakt.

Die Tests bauen kleine Host-ELFs mit jeder Verletzung einzeln. Gegenprobe an der echten Firmware: Ohne Linker-Sperre schlägt das Gate an.

### 4. Lieferkette
- **Pinning:** Docker-Images per Digest, GitHub Actions per Commit-SHA, IDF-Komponenten im Lockfile, Python-Werkzeuge mit Version. Renovate schlägt Updates vor, die erst nach Tests übernommen werden.
- **SBOM-Abgleich** mit der NVD bei jedem Build: 63 Pakete, **0 offene CVEs**. 7 CVEs hat Espressif mit Begründung ausgeschlossen, keine betrifft uns:

  | Paket | CVE | Warum nicht betroffen |
  |---|---|---|
  | FreeRTOS 10.5.1 | CVE-2024-28115, CVE-2026-77234, -77235, -77236, -77237 | nur Ports mit MPU oder ARMv8-M-Secure-Kontext; ESP32-S3 nutzt keinen davon |
  | newlib 4.3.0 | CVE-2024-30949 | RISC-V-`libgloss`; ESP-IDF linkt sie nicht |
  | ESP-IDF 5.5.6 | CVE-2025-27840 | Bluetooth-Controller; nicht einkompiliert |

- **GitHub-Sicherheitshinweise** zu ESP-IDF (Stand 2026-10-29, ab 2025-06) einzeln geprüft. Alle sind in 5.5.6 behoben oder betreffen Teile, die nicht einkompiliert sind (das Gate belegt es):
  - Bluetooth: Bluedroid, Controller, BLE-Provisioning, BluFi, protocomm;
  - WLAN: WPS, ESP-NOW;
  - lwIP-DHCP-Server und WebSocket-Server;
  - ESP-TEE: gibt es auf dem ESP32-S3 nicht;
  - JPEG-Decoder: Hardware des ESP32-P4; im Binary steckt kein JPEG-Code.
- **LVGL:** keine Sicherheitshinweise bei GitHub und keine CVE zu 9.x gefunden. Espressif-Komponenten (`esp-bsp`, `esp-adf`, `esp-iot-solution`): keine Hinweise.

### 5. Code-Sicherheit
- **Eingaben, die nicht vertrauenswürdig sind:**
  - Zeilen über USB: zeilenweise, Länge begrenzt, Zahlen streng geprüft (`usbcmd.c`).
  - Spielstand: CRC, Wertebereiche, zwei Fächer; Fuzzing des Parsers mit libFuzzer (`tests/fuzz/fuzz_save.c`), Stromausfall an jedem Byte getestet.
  - TF-Karte: die eigene Log-Datei und Firmware-Dateien (`*.BIN`, nur gelesen): Kopf geprüft (Magic, Chip, Projekt, Version neuer als die laufende), SHA-256 beim Einspielen, Rücksprung, wenn die neue Firmware nicht startet (ADR 0021); Host-Tests in `tests/test_fwupdate.c`. Das Gate nennt die Endung in der Liste „Was im Gerät steckt“.
- **Prüfungen bei jedem Lauf:**
  - Host-Tests mit ASan und UBSan;
  - Simulator-Tests auch mit ASan und als 32-Bit-Build;
  - cppcheck (warning, performance, portability);
  - Fuzzing.
- **Neu: Stack-Schutz** (`CONFIG_COMPILER_STACK_CHECK_MODE_STRONG`). Er war aus. Ein Pufferüberlauf startet das Gerät jetzt neu, statt still Speicher zu überschreiben. Kosten: 25,5 KB Flash, 4,6 KB DIRAM. Am Board läuft es (2026-10-29).

### 6. Secure Boot v2 und Flash-Verschlüsselung
Zur Entscheidung, nicht umgesetzt:
- **Nutzen:**
  - Mit Secure Boot startet nur Firmware, die mit unserem Schlüssel signiert ist; eine fremde Firmware über USB oder TF-Karte läuft dann nicht.
  - Mit Flash-Verschlüsselung lässt sich der Flash nicht mehr auslesen (Spielstand, PIN).
- **Nachteile:**
  - Beides setzt **eFuses, unumkehrbar**. Ein Fehler (verlorener Schlüssel, falsche Reihenfolge) macht das Board unbrauchbar oder sperrt Updates für immer.
  - Der private Signierschlüssel muss sicher aufbewahrt werden, aber nie im Repo.
  - Jede Entwicklungs-Firmware muss signiert werden. JTAG und das freie Flashen über USB entfallen (auch für die Hilfe bei vergessener PIN).
  - Ein Zurück zur Werks-Firmware ist nicht mehr möglich.
- **Einschätzung:** Für ein Spielgerät ohne Netz und ohne Geheimnisse steht der Nutzen in keinem Verhältnis zum Risiko. Wer Gerät und PC hat, gefährdet höchstens den Spielstand.
- **Entscheidung (Nutzer, 2026-10-29): nicht umsetzen.**

### 7. Kindersicherheit
- **Mikrofon:** gesperrt und bei jedem Build nachgewiesen ([ADR 0024](adr/0024-mikrofon-sperre.md)).
- **Keine personenbezogenen Daten:** kein Name, keine Aufnahmen, keine Fotos. Gespeichert werden Kubolis Zustand, Einstellungen, PIN und das Stern-Tagebuch (wann Kuboli traurig war); alles bleibt auf dem Gerät.
- **Lautstärke:** Pegel aller Klänge höchstens −12 dBFS, Lautstärke nach oben begrenzt ([ADR 0014](adr/0014-audio-codec-treiber.md)).
- **Akku:** Laden nur bis 4,1 V. Hinweise zur Akkusicherheit stehen in [README](../README.md) und [Übergabe-Checkliste](uebergabe.md).

## Befunde
| # | Befund | Schwere | Stand |
|---|---|---|---|
| B1 | Mikrofon nur im Quelltext aus: Das ELF enthielt den I²S-Lesepfad (über `esp_codec_dev`) | mittel | ✔ behoben: drei Sperren, im Gate geprüft ([ADR 0024](adr/0024-mikrofon-sperre.md)) |
| B2 | Netzwerk-Gate meldete OK, wenn `objcopy` das ELF nicht lesen konnte (URL-Suche fiel still aus) | mittel | ✔ behoben, mit Tests |
| B3 | Stack-Schutz aus | niedrig | ✔ behoben (strong) |
| B7 | Die README konnte behaupten, was die Firmware nicht hält | – | ✔ neu: Checkliste „Was im Gerät steckt“ entsteht aus den Fakten des Gates; Build und Host-Tests prüfen, dass sie passt. Sie nennt je Zeile die Art des Nachweises (Binary, Test, Code) und wo er steht |
| B4 | USB-Befehle zur Entwicklung im Release (`CHARGE 0` schaltet das Laden bis zum Neustart ab, `ALDO1 0` den Ton, `RAILS 0`, `SLEEPUSB`, `MEASURE`, `DEEP`) | niedrig (Kabel und PC nötig) | ✔ behoben (Nutzer, 2026-10-29): nur noch im Entwickler-Build (`tools/build.sh --dev`, eigener Ordner `build-dev`, Kconfig `KUBOLI_DEV_COMMANDS`); das Gate prüft, dass der normale Build keinen Messcode enthält. Am Board: `CHARGE 0` wird abgelehnt, `STATE` geht |
| B5 | Flash und JTAG über USB offen; PIN im Klartext | niedrig | akzeptiert: gewollt für Updates und PIN-Hilfe; Secure Boot wird nicht umgesetzt (Nutzer, 2026-10-29) |
| B6 | Kein Funk-Test am laufenden Gerät | – | **zurückgestellt (Nutzer, 2026-10-29).** Ersatz bei jedem Build: kein Funkteil gelinkt (Gate). Automatisch am Gerät nur mit einem Testaufbau (Backlog). Weg für einen einmaligen Test: Die WLAN-Karte des Laptops (Intel AX211) kann unter Windows keinen Monitor-Modus („Nicht unterstützt“, `netsh wlan show wirelesscapabilities`), unter Linux (`iwlwifi`) schon: Test von einem Linux-Live-USB-Stick aus möglich |
