# Projektstatus und Übergabe

Stand: 2026-10-16. Zweck: Eine neue Claude-Code-Sitzung (z. B. auf dem Laptop `pc-dev`) liest zuerst [CLAUDE.md](../CLAUDE.md), diese Datei und [PROJEKT-PROMPT.md](PROJEKT-PROMPT.md).

## Wo wir stehen
- **Phase 0, 1, 2, 3 abgeschlossen** (ADRs 0001–0017, Repo, Logo, Toolchain, CI grün auf GitHub: https://github.com/steled/kuboli, privat).
- **Phase 4 abgeschlossen** (2026-10-16), **Phase 5 abgeschlossen** (2026-10-17, Spielkern, [ADR 0015](adr/0015-spielkern-modell.md), [balancing.md](balancing.md)), **Phase 6 umgesetzt** (2026-10-17, Oberfläche, [ADR 0016](adr/0016-ui-architektur.md)), Abschluss und Freigabe von Phase 7 stehen aus. Die Werks-Firmware ist durch Kuboli ersetzt (Backup und Restore siehe [flash-restore.md](flash-restore.md)). LVGL 9.5 per [ADR 0012](adr/0012-lvgl-v9.md).
- **`pc-dev` eingerichtet** (2026-10-16) nach [setup-wsl.md](setup-wsl.md): WSL Ubuntu 24.04 mit systemd, Docker, gh, pre-commit (Hook aktiv), usbipd-win. Abweichung: Repo liegt auf NTFS (`/mnt/c/Users/<user>/repositories/kuboli`, `~/repositories` ist ein Symlink dorthin), nicht im WSL-Dateisystem; funktioniert, ist aber langsamer.
- **Erster lokaler Build grün** (`tools/build.sh` auf `pc-dev`): `kuboli.bin` 180.720 B (Budget 3 MB, App-Partition 4 MB), DIRAM 54.831 / 341.760 B (16 %), IRAM 16.384 / 16.384 B, Bootloader 20.464 B; Network-Gate OK; SBOM-Check 0 CVEs. Host-Tests grün.
- **Board erreichbar** über usbipd (BUSID 2-5, `303a:1001`, Windows COMx, WSL `/dev/ttyACM0`). `esptool` v5.4.0 in `~/.venvs/esptool` (außerhalb des Repos). `flash-id` (nur lesend): ESP32-S3 (QFN56) rev v0.2, Embedded PSRAM 8 MB (AP_3v3), Flash 16 MB (Hersteller-ID 0x20, Device 0x4018), Flash-Typ laut eFuse quad, 3,3 V, Quarz 40 MHz, USB-Serial/JTAG. Noch nicht in `docs/hardware.md` übernommen (Quellenabgleich offen).

## Phase 4 (abgeschlossen)
Fertig in `firmware/components/board/` (Messwerte in [hardware.md](hardware.md)), Ausgabe auf dem Diagnosebildschirm und der seriellen Konsole:
- TF-Karte: SDMMC 1-Bit, lesen und Schreibtest bestanden, Formatieren abgeschaltet.
- Display CO5300 + LVGL 9.5 mit Diagnosebildschirm (Live-Werte, Rand-Test, Tastenzähler), Touch CST9220 (Ausrichtung geprüft), Audio ES8311 + NS4150B ([ADR 0014](adr/0014-audio-codec-treiber.md), Testton auf KEY3, Lautstärke per BOOT, Standard 90).
- I²C-Bus und Scan (alle 6 Geräte), AXP2101 nur lesend (Spannung, Ladezustand, Ein-/Ausschaltquelle, Tastenzeiten), Tasten (PWR ist HIGH-aktiv), RTC PCF85063A (Test „läuft bei ausgeschaltetem Board“ bestanden), IMU QMI8658A plus hardwareunabhängige Schüttel-Erkennung (`components/gesture`, Host-Tests).
- Abschluss: App 676.448 B (22 % von 3 MB), DIRAM statisch 140.523 B (41,1 %), dazu zur Laufzeit 2 × 46 KB LVGL-Puffer im internen DMA-RAM.

Offene Punkte aus Phase 4 (Details in [hardware.md](hardware.md)): Radius der Display-Ecken (Phase 6), Schalldruckmessung, Akkustecker GH1.25 oder MX1.25 prüfen, Fuel-Gauge-Sprünge und Einschaltverhalten beobachten (Phase 8), Gangabweichung der RTC (Langzeittest), CPU-Takt 160 MHz und Flash im DIO-Modus bewerten, freien Heap zur Laufzeit messen, LVGL-Puffer ins PSRAM prüfen (Phase 6).

## Phase 6 (umgesetzt)
- `components/ui`: animierter Kuboli aus Formen, Bedürfnis-Symbole mit Füllstand, vier Aktionsknöpfe, Denkblase, Ausblenden bei Ruhe, Weckregel (schläft Kuboli, weckt nur eine Taste), Bildschirm-Aus 30 s bzw. 10 s im Schlaf, Nachtdimmung, Pixel-Shift. Diagnosemodus: KEY3 beim Start halten.
- PC-Simulator `simulator/` (SDL-Fenster und kopflose Szenen als PNG), Bild-Pipeline `tools/assets/`, beides in der CI.
- Board: 31–49 FPS bei Bedienung (Median 40), ~15 ms pro Bild, CPU ~20 % in Ruhe ([hardware.md](hardware.md)). App 861.456 B, DIRAM 146.111 B (42,8 %).
- Simulator auf `pc-dev` bauen: `cmake -S simulator -B ~/kuboli-sim-build -G Ninja && cmake --build ~/kuboli-sim-build`; Szenen: `~/kuboli-sim-build/kuboli_sim --scenes DIR`. Icon-Pipeline: venv `~/.venvs/kuboli-assets` aus `tools/assets/requirements.txt`.
- Schrift mit Umlauten über `tools/assets/build_fonts.sh` (lv_font_conv im Docker-Container, [ADR 0017](adr/0017-schrift-pipeline.md)); nach neuen Schriftdateien den Simulator neu konfigurieren (`cmake -S simulator ...`), weil die Assets per Glob eingebunden sind.
- Offen: Schwelle für „zu starkes Schütteln“ (3000 mg) vorläufig, Spielstand geht beim Neustart verloren (Phase 7).

Erweiterungen von Phase 6 laufen (Stand in [backlog.md](backlog.md)): erledigt sind Zeitumstellung, Eltern-Menü, Neigung/Kopfstand, Streicheln/Kitzeln, Eigenleben mit Winken und sanftem Rufen, Spielpause (#7), Hand beim Winken und abwechselnde Begrüßungen (#15, #18), Umlaut-Schrift (#10), Füttern per Ziehen (#8), Waschen durch Rubbeln (#9). Alle freigegebenen Erweiterungen sind umgesetzt; offen ist nur noch der Phasenabschluss. Danach Phasenabschluss und Freigabe von Phase 7.

Offen: Renovate-Unterstützung für den IDF Component Manager klären; bis dahin IDF-Komponenten pro Phase manuell auf Updates prüfen.

Werkzeuge auf `pc-dev`: Flashen mit `~/.venvs/esptool/bin/esptool --chip esp32s3 --port /dev/ttyACM0 write-flash @flash_args` in `firmware/build`. Reißt die WSL-Verbindung ab (`/dev/ttyACM0` fehlt), `usbipd.exe attach --wsl --busid 2-5` wiederholen.

## Phase 3 (abgeschlossen)
1. ~~Board anschließen, Port bestimmen. 16 MB Flash sichern.~~ Erledigt 2026-10-16: zweimal mit `esptool read-flash 0 ALL` gelesen, beide identisch, SHA-256 `0f1dafad34e60825d421c546d8d0b111fa5807206073ff1ddb959aff4cee6b8b`, abgelegt auf `pc-dev` unter `~/kuboli-backup/` (außerhalb des Repos, Urheberrecht Waveshare). Zweite Kopie liegt vorerst ebenfalls auf `pc-dev`. Wiederherstellung in [flash-restore.md](flash-restore.md) dokumentiert und mit Zustimmung einmal getestet (zurückgeschrieben, Hash verifiziert, erneut gelesen: identisch).
2. ~~Werks-Firmware statisch analysieren~~ Erledigt, siehe [factory-firmware.md](factory-firmware.md): aktiv bootet xiaozhi 2.2.4 (Cloud-Sprachassistent, OTA `api.tenclass.net`), keine WLAN-Zugangsdaten in NVS. Board bis zum Ersetzen der Firmware kein WLAN geben. Ursprünglicher Auftrag: Werks-Firmware statisch analysieren (`strings`: URLs, Hosts, IPs, Zertifikate). Dynamische Analyse (isoliertes Test-WLAN, Traffic-Mitschnitt, Raspberry Pi als Access Point) **nur mit ausdrücklicher Zustimmung**.
3. ~~Hardware-Fakten prüfen~~ Erledigt, siehe [hardware.md](hardware.md). Wichtigste Abweichungen: Mikrofone nur am ES7210, AXP-IRQ an keinem GPIO, kein RTC-Backup (Uhr läuft nur mit Akku), Akkustecker laut Schaltplan GH1.25, ESP-IDF-Beispiele nutzen LVGL 9 (ADR 0002 neu bewerten). Ursprünglicher Auftrag: Hardware-Fakten aus Prompt-Abschnitt 3 gegen Schaltplan und Wiki prüfen, `docs/hardware.md` mit Quellen. Offene Zweifel: Mikrofonpfad (ES8311 ist mono, "Dual-Mikrofon" spricht für einen zusätzlichen ES7210), RTC-Versorgung bei ausgeschaltetem Board, PSRAM-Modus, Flash-Modus, Ladegrenze (80 %) des AXP2101.

## Randbedingungen und Wissen
- Keine irreversiblen Aktionen ohne Zustimmung (siehe CLAUDE.md), insbesondere Flash löschen erst nach Backup.
- Code MIT, Assets CC BY 4.0, Commits als `steled <34886888+steled@users.noreply.github.com>`, Trailer `Co-Authored-By: Claude …`.
- CI: [ci.yml](../.github/workflows/ci.yml) mit Änderungsfilter, Renovate statt Dependabot (Secret `RENOVATE_TOKEN` gesetzt). Branch-Schutz erst mit Teams-Plan oder öffentlichem Repo wirksam.
- Private Vulnerability Reporting vermutlich erst bei öffentlichem Repo verfügbar ([SECURITY.md](../SECURITY.md)).
- Vor dem Öffentlich-Stellen des Repos den `IDEAS.md`-Hook entfernen (`.claude/settings.json`, `tools/claude-hooks/`; Wunsch des Nutzers, [backlog.md](backlog.md) #17).
- Markenregister-Prüfung bewusst zurückgestellt.
- Ideen des Nutzers und alle geplanten Erweiterungen: [backlog.md](backlog.md). Die Quelle `IDEAS.md` liegt lokal (nicht im Repo) und wird regelmäßig gelesen (CLAUDE.md Regel 10).
- Raspberry Pi vorhanden (Access Point für den Traffic-Test, Phase 3/11).
- Kein Docker auf `pc-old`; auf `pc-dev` vorhanden.
