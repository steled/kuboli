# Projektstatus und Übergabe

Stand: 2026-10-16. Zweck: Eine neue Claude-Code-Sitzung (z. B. auf dem Laptop `pc-dev`) liest zuerst [CLAUDE.md](../CLAUDE.md), diese Datei und [PROJEKT-PROMPT.md](PROJEKT-PROMPT.md).

## Wo wir stehen
- **Phase 0, 1, 2 abgeschlossen** (ADRs 0001–0011, Repo, Logo, Toolchain, CI grün auf GitHub: https://github.com/steled/kuboli, privat).
- **Phase 3 ist freigegeben**, wird auf `pc-dev` durchgeführt (Board ist angekommen, Akku verbaut).
- **`pc-dev` eingerichtet** (2026-10-16) nach [setup-wsl.md](setup-wsl.md): WSL Ubuntu 24.04 mit systemd, Docker, gh, pre-commit (Hook aktiv), usbipd-win. Abweichung: Repo liegt auf NTFS (`/mnt/c/Users/<user>/repositories/kuboli`, `~/repositories` ist ein Symlink dorthin), nicht im WSL-Dateisystem; funktioniert, ist aber langsamer.
- **Erster lokaler Build grün** (`tools/build.sh` auf `pc-dev`): `kuboli.bin` 180.720 B (Budget 3 MB, App-Partition 4 MB), DIRAM 54.831 / 341.760 B (16 %), IRAM 16.384 / 16.384 B, Bootloader 20.464 B; Network-Gate OK; SBOM-Check 0 CVEs. Host-Tests grün.
- **Board erreichbar** über usbipd (BUSID 2-5, `303a:1001`, Windows COMx, WSL `/dev/ttyACM0`). `esptool` v5.4.0 in `~/.venvs/esptool` (außerhalb des Repos). `flash-id` (nur lesend): ESP32-S3 (QFN56) rev v0.2, Embedded PSRAM 8 MB (AP_3v3), Flash 16 MB (Hersteller-ID 0x20, Device 0x4018), Flash-Typ laut eFuse quad, 3,3 V, Quarz 40 MHz, USB-Serial/JTAG. Noch nicht in `docs/hardware.md` übernommen (Quellenabgleich offen).

## Nächster Schritt: Phase 3
1. ~~Board anschließen, Port bestimmen. 16 MB Flash sichern.~~ Erledigt 2026-10-16: zweimal mit `esptool read-flash 0 ALL` gelesen, beide identisch, SHA-256 `0f1dafad34e60825d421c546d8d0b111fa5807206073ff1ddb959aff4cee6b8b`, abgelegt auf `pc-dev` unter `~/kuboli-backup/` (außerhalb des Repos, Urheberrecht Waveshare). Zweite Kopie liegt vorerst ebenfalls auf `pc-dev`. Wiederherstellung in [flash-restore.md](flash-restore.md) dokumentiert und mit Zustimmung einmal getestet (zurückgeschrieben, Hash verifiziert, erneut gelesen: identisch).
2. ~~Werks-Firmware statisch analysieren~~ Erledigt, siehe [factory-firmware.md](factory-firmware.md): aktiv bootet xiaozhi 2.2.4 (Cloud-Sprachassistent, OTA `api.tenclass.net`), keine WLAN-Zugangsdaten in NVS. Board bis zum Ersetzen der Firmware kein WLAN geben. Ursprünglicher Auftrag: Werks-Firmware statisch analysieren (`strings`: URLs, Hosts, IPs, Zertifikate). Dynamische Analyse (isoliertes Test-WLAN, Traffic-Mitschnitt, Raspberry Pi als Access Point) **nur mit ausdrücklicher Zustimmung**.
3. ~~Hardware-Fakten prüfen~~ Erledigt, siehe [hardware.md](hardware.md). Wichtigste Abweichungen: Mikrofone nur am ES7210, AXP-IRQ an keinem GPIO, kein RTC-Backup (Uhr läuft nur mit Akku), Akkustecker laut Schaltplan GH1.25, ESP-IDF-Beispiele nutzen LVGL 9 (ADR 0002 neu bewerten). Ursprünglicher Auftrag: Hardware-Fakten aus Prompt-Abschnitt 3 gegen Schaltplan und Wiki prüfen, `docs/hardware.md` mit Quellen. Offene Zweifel: Mikrofonpfad (ES8311 ist mono, "Dual-Mikrofon" spricht für einen zusätzlichen ES7210), RTC-Versorgung bei ausgeschaltetem Board, PSRAM-Modus, Flash-Modus, Ladegrenze (80 %) des AXP2101.

## Randbedingungen und Wissen
- Keine irreversiblen Aktionen ohne Zustimmung (siehe CLAUDE.md), insbesondere Flash löschen erst nach Backup.
- Code MIT, Assets CC BY 4.0, Commits als `steled <34886888+steled@users.noreply.github.com>`, Trailer `Co-Authored-By: Claude …`.
- CI: [ci.yml](../.github/workflows/ci.yml) mit Änderungsfilter, Renovate statt Dependabot (Secret `RENOVATE_TOKEN` gesetzt). Branch-Schutz erst mit Teams-Plan oder öffentlichem Repo wirksam.
- Private Vulnerability Reporting vermutlich erst bei öffentlichem Repo verfügbar ([SECURITY.md](../SECURITY.md)).
- Markenregister-Prüfung bewusst zurückgestellt.
- Ideen des Nutzers: Batterieschutz (laden bis 80 %, Phase 8), Mikrofon nur auf Tastendruck für 5–10 s (Phase 13). Siehe `IDEAS.md` (lokal, nicht im Repo).
- Raspberry Pi vorhanden (Access Point für den Traffic-Test, Phase 3/11).
- Kein Docker auf `pc-old`; auf `pc-dev` vorhanden.
