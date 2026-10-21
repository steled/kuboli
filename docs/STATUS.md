# Projektstatus und Übergabe

Stand: 2026-10-19. Zweck: Eine neue Claude-Code-Sitzung (z. B. auf dem Laptop `pc-dev`) liest zuerst [CLAUDE.md](../CLAUDE.md), diese Datei und [PROJEKT-PROMPT.md](PROJEKT-PROMPT.md).

## Nächste Sitzung: hier weitermachen
**Stand 2026-10-21:** Board läuft mit Stand `aa839cb`. Seit 2026-10-19 dazu: Sterne und Themes, LVGL 9.6, Fixes für Akku-Log (Display-DMA in kleinen Stücken statt Kopie ganzer Bilder), Eltern-Menü per Langdruck auf der ganzen Leiste, Partyhut (dreht mit, im Kopfstand und auf der Seite ganz sichtbar), Tiefschlaf nach 30 min, **Wachsen als Szene mit Geburtstagstorte** (Kind am 7. Tag, groß am 1. Monats-Geburtstag, nach Antippen; am Board getestet). Diagnose: Core Dump in Partition `coredump`, Watchdog-Notiz und Rücksprung-Adressen auf der Admin-Seite (`CRASH` über USB). CI läuft nur noch für betroffene Bereiche (Runner-Minuten, Free Tier).

Als Nächstes:
1. **Stromverbrauch senken (Phase 8):** Nachttest #2: ~28 mA; Nachttest #3 mit Tiefschlaf (Panel Deep Standby, Touch schläft): **~22 mA**. Tagesläufe 2026-10-21: ALDO1 aus und unbenutzte PMU-Ausgänge aus bringen nichts Messbares (Akku-Log zu ungenau, ±3 mA; Testbefehle `ALDO1 0/1`, `RAILS 0`). Ziel ~5 mA, es bleiben ~20 mA. **Warten auf den USB-Strommesser** (RD Tech TC66C, 0,01 mA Auflösung, vom Nutzer bestellt 2026-10-21): dann Testmodus „Light Sleep auch am Kabel“ einbauen und Verbraucher einzeln messen (Display-Modul, Touch, TF-Karte, PSRAM, IMU-Abfrage).
2. **Themes und Belohnungs-Sterne:** umgesetzt (2026-10-19, Spielkern, Spielstand 116 Byte, Stern zum Antippen, Kinder-Menü, sechs Themes; Simulator-Szenen `40-*`, `41-*` mit Prüfungen). Am Board getestet (2026-10-19): Stern abholen, Freischalten, „Erst morgen wieder“; LVGL-Heap 96 KB, Spitze 45 KB.
3. **Renovate:** Alle PRs erledigt (2026-10-20): LVGL 9.6.0 über PR #17 (Setter je Flagge, Heap als `CONFIG_LV_MEM_SIZE`, am Board getestet), esp_codec_dev 2.0.0-beta5 (#14) abgelehnt, Vorabversionen ausgeschlossen; erneuter Renovate-Lauf ohne Funde. CI räumt vor dem Firmware-Build Platz frei (Runner-Platte lief voll). Offen: Lockfile-Automatik für IDF-Komponenten (backlog).

Arbeitsweise am Board: Konsole immer ohne Reset lesen (erst RTS, dann DTR zurücknehmen; Skript-Muster in `tools/set-clock.py`), nach jedem Ab-/Anstecken usbipd neu anhängen (BUSID wechselt). Simulator-Szenen nach UI-Änderungen laufen lassen (`~/kuboli-sim-build/kuboli_sim --scenes DIR`), sie enthalten Prüfungen (Füttern, Zähne, Auspacken, Timer, Eltern-Menü).

Denkblase geklärt (2026-10-18): Der Nutzer wünscht, dass sie erst erscheint, wenn ein Bedürfnis kritisch wird, der Blitz immer zuletzt und sonst das kritischste zuerst. Das ist die bestehende Regel (`pet_need_to_show()`, Schwelle „knapp“ 30 %, die Blase erscheint nur in einer Bedürfnis-Stimmung); keine Änderung.

Board-Stand: Firmware `aa839cb` ist geflasht (2026-10-21). Spielstand und Einstellungen bleiben über Neustart und Flashen erhalten (Partition `save` wird von `write-flash @flash_args` nicht überschrieben).

## Wo wir stehen
- **Phase 0, 1, 2, 3 abgeschlossen** (ADRs 0001–0017, Repo, Logo, Toolchain, CI grün auf GitHub: https://github.com/steled/kuboli, privat).
- **Phase 4 abgeschlossen** (2026-10-16), **Phase 5 abgeschlossen** (2026-10-17, Spielkern, [ADR 0015](adr/0015-spielkern-modell.md), [balancing.md](balancing.md)), **Phase 6 abgeschlossen** (2026-10-18, Oberfläche, [ADR 0016](adr/0016-ui-architektur.md), Schrift [ADR 0017](adr/0017-schrift-pipeline.md)) einschließlich aller freigegebenen Erweiterungen; Freigabe von Phase 7 steht aus. Die Werks-Firmware ist durch Kuboli ersetzt (Backup und Restore siehe [flash-restore.md](flash-restore.md)). LVGL 9.5 per [ADR 0012](adr/0012-lvgl-v9.md).
- **`pc-dev` eingerichtet** (2026-10-16) nach [setup-wsl.md](setup-wsl.md): WSL Ubuntu 24.04 mit systemd, Docker, gh, pre-commit (Hook aktiv), usbipd-win. Repo liegt inzwischen im WSL-Dateisystem unter `~/repos/kuboli` (vorher NTFS `/mnt/c/Users/<user>/repositories/kuboli`). Nach dem Umzug fehlten die Ausführungsrechte der Skripte; behoben mit `core.fileMode=true` und den Modi aus Git (2026-10-18).
- **Erster lokaler Build grün** (`tools/build.sh` auf `pc-dev`): `kuboli.bin` 180.720 B (Budget 3 MB, App-Partition 4 MB), DIRAM 54.831 / 341.760 B (16 %), IRAM 16.384 / 16.384 B, Bootloader 20.464 B; Network-Gate OK; SBOM-Check 0 CVEs. Host-Tests grün.
- **Board erreichbar** über usbipd (BUSID 2-5, `303a:1001`, Windows COMx, WSL `/dev/ttyACM0`). `esptool` v5.4.0 in `~/.venvs/esptool` (außerhalb des Repos). `flash-id` (nur lesend): ESP32-S3 (QFN56) rev v0.2, Embedded PSRAM 8 MB (AP_3v3), Flash 16 MB (Hersteller-ID 0x20, Device 0x4018), Flash-Typ laut eFuse quad, 3,3 V, Quarz 40 MHz, USB-Serial/JTAG. Noch nicht in `docs/hardware.md` übernommen (Quellenabgleich offen).

## Phase 4 (abgeschlossen)
Fertig in `firmware/components/board/` (Messwerte in [hardware.md](hardware.md)), Ausgabe auf dem Diagnosebildschirm und der seriellen Konsole:
- TF-Karte: SDMMC 1-Bit, lesen und Schreibtest bestanden, Formatieren abgeschaltet.
- Display CO5300 + LVGL 9.5 mit Diagnosebildschirm (Live-Werte, Rand-Test, Tastenzähler), Touch CST9220 (Ausrichtung geprüft), Audio ES8311 + NS4150B ([ADR 0014](adr/0014-audio-codec-treiber.md), Testton auf KEY3, Lautstärke per BOOT, Standard 90).
- I²C-Bus und Scan (alle 6 Geräte), AXP2101 nur lesend (Spannung, Ladezustand, Ein-/Ausschaltquelle, Tastenzeiten), Tasten (PWR ist HIGH-aktiv), RTC PCF85063A (Test „läuft bei ausgeschaltetem Board“ bestanden), IMU QMI8658A plus hardwareunabhängige Schüttel-Erkennung (`components/gesture`, Host-Tests).
- Abschluss: App 676.448 B (22 % von 3 MB), DIRAM statisch 140.523 B (41,1 %), dazu zur Laufzeit 2 × 46 KB LVGL-Puffer im internen DMA-RAM.

Offene Punkte aus Phase 4 (Details in [hardware.md](hardware.md)): Radius der Display-Ecken (Phase 6), Schalldruckmessung, Akkustecker GH1.25 oder MX1.25 prüfen, Fuel-Gauge-Sprünge und Einschaltverhalten beobachten (Phase 8), Gangabweichung der RTC (Langzeittest), CPU-Takt 160 MHz und Flash im DIO-Modus bewerten, freien Heap zur Laufzeit messen, LVGL-Puffer ins PSRAM prüfen (Phase 6).

## Phase 7 (abgeschlossen 2026-10-18)
- Format, Slots und Schreibregeln: [ADR 0018](adr/0018-spielstand-format.md). Code: `components/storage/save.c` (hardwareunabhängig), `main/persist.c` (Partition `save`, Speicher-Task), RTC-Plausibilität in `clock_init()`, Task-Watchdog mit Panic-Neustart, Zurücksetzen im Eltern-Menü (Szene `12b-eltern-neues-kuboli`).
- Tests: `tests/test_save.c` (Format, Bitfehler, Kürzungen, Wertebereiche, Migration durch angehängte Felder, Überlauf der Folgenummer, Stromausfall nach jeder Byte-Operation). Zeilenabdeckung `save.c` 97 %.
- Fuzzing: `make -C tests fuzz` (clang nötig) bzw. `tools/fuzz.sh [Sekunden]` im gepinnten Ubuntu-Container; vereinbarte Dauer lokal 10 min, CI 120 s. Lauf 2026-10-18: 600 s, 38,7 Mio. Eingaben (64.000/s), clang 18.1.3, **keine Funde**.
- Board: App 947.520 B, DIRAM 150.315 B (44,0 %), IRAM 16.384 B (voll). Laden nach Neustart und nach erneutem Flashen geprüft (seriell: `persist: load: ok`).
- Praxistest des Nutzers bestanden (2026-10-18): nach Ausschalten per PWR ist Kuboli unverändert, Einstellungen bleiben, „Neues Kuboli …“ mit Nein und Ja funktioniert.
- Phasenbericht (2026-10-18), DoD erfüllt: Stromausfall beim Schreiben simuliert (nach jeder Byte-Operation, immer alter oder neuer Stand), Fuzzer 10 min ohne Funde. Speicher gegenüber Phase 6: App 939.424 → 947.520 B (+8 KB), DIRAM 147.871 → 150.315 B. CI vollständig grün (neuer Job `fuzz`).
- Lokales `firmware/sdkconfig` neu erzeugt, damit neue `sdkconfig.defaults` greifen (alte Datei liegt nicht im Repo; sie enthielt zusätzlich `CONFIG_LV_FONT_MONTSERRAT_24`, das seit ADR 0017 nicht mehr gebraucht wird).

## Phase 6 (abgeschlossen 2026-10-18)
- `components/ui`: animierter Kuboli aus Formen, Bedürfnis-Symbole mit Füllstand, vier Aktionsknöpfe, Denkblase, Ausblenden bei Ruhe, Weckregel (schläft Kuboli, weckt nur eine Taste), Bildschirm-Aus 30 s bzw. 10 s im Schlaf, Nachtdimmung, Pixel-Shift. Diagnosemodus: KEY3 beim Start halten.
- PC-Simulator `simulator/` (SDL-Fenster und kopflose Szenen als PNG), Bild-Pipeline `tools/assets/`, beides in der CI.
- Board (2026-10-18, Stand `4cd7feb`): App 939.424 B (`0xe55a0`, 22 % von 4 MB), DIRAM 147.871 B (43,3 %), IRAM 16.384 B (voll, wie bisher). Bildrate bei Bedienung Median 33 FPS, CPU-Median 14 % ([hardware.md](hardware.md)). Bekannt für Phase 8: LVGL zeichnet bei ausgeschaltetem Bildschirm weiter.
- Simulator auf `pc-dev` bauen: `cmake -S simulator -B ~/kuboli-sim-build -G Ninja && cmake --build ~/kuboli-sim-build`; Szenen: `~/kuboli-sim-build/kuboli_sim --scenes DIR` (Ordner am 2026-10-18 für `~/repos/kuboli` neu angelegt, kompletter Build 7 s). Icon-Pipeline: venv `~/.venvs/kuboli-assets` aus `tools/assets/requirements.txt`.
- Schrift mit Umlauten über `tools/assets/build_fonts.sh` (lv_font_conv im Docker-Container, [ADR 0017](adr/0017-schrift-pipeline.md)); nach neuen Schriftdateien den Simulator neu konfigurieren (`cmake -S simulator ...`), weil die Assets per Glob eingebunden sind.
- Offen: Schwelle für „zu starkes Schütteln“ (3000 mg) vorläufig, Spielstand geht beim Neustart verloren (Phase 7).
- Phasenbericht (2026-10-18), DoD „alle Kern-Screens im Simulator und auf dem Board, FPS gemessen“ erfüllt: Kuboli mit Stimmungen und Lebensphasen, Bedürfnis-Symbole, Aktionen (Tippen und Ziehen), Denk- und Sprechblase, Schlaf/Nachtruhe, Eltern- und Admin-Menü, Diagnosemodus; Simulator-Szenen in der CI. Speicher gegenüber Phase 4: App 676.448 → 939.424 B (+263 KB, vor allem Schriften und Symbole), DIRAM 140.523 → 147.871 B; Host-Tests grün. AMOLED-Regeln umgesetzt (dunkler Hintergrund, Ausblenden, Bildschirm-Aus, Nachtdimmung, Pixel-Shift). Übergabe an Phase 8: Rendering bei ausgeschaltetem Bildschirm pausieren.

Erweiterungen von Phase 6 (Stand in [backlog.md](backlog.md)): erledigt sind Zeitumstellung, Eltern-Menü, Neigung/Kopfstand, Streicheln/Kitzeln, Eigenleben mit Winken und sanftem Rufen, Spielpause (#7), Hand beim Winken und abwechselnde Begrüßungen (#15, #18), Umlaut-Schrift (#10), Füttern per Ziehen (#8), Waschen durch Rubbeln mit Zwischenstand und Schmutzflecken (#9), Begrüßung je nach Stimmung (#19); dazu Fixes: weißer Bildschirm beim Start mit gehaltener Taste, Uhr ging beim Speichern des Eltern-Menüs nach, Waschen ab 90 % abgelehnt wie Füttern, Apfel und Seife werden gleich abgelehnt. Alle freigegebenen Erweiterungen sind umgesetzt.

Offen: Renovate-Unterstützung für den IDF Component Manager klären; bis dahin IDF-Komponenten pro Phase manuell auf Updates prüfen.

Werkzeuge auf `pc-dev`: Flashen mit `~/.venvs/esptool/bin/esptool --chip esp32s3 --port /dev/ttyACM0 write-flash @flash_args` in `firmware/build`. Reißt die WSL-Verbindung ab (`/dev/ttyACM0` fehlt, passiert bei jedem Aus-/Einschalten des Boards), neu verbinden; die BUSID wechselt (2-5 oder 1-5): `usbipd.exe attach --wsl --busid $(usbipd.exe list | awk '/303a:1001/{print $1}')`. Nach jedem Push den CI-Lauf abwarten (`gh run watch <id> --exit-status`).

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
