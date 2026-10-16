# Projektstatus und Übergabe

Stand: 2026-10-16. Zweck: Eine neue Claude-Code-Sitzung (z. B. auf dem Laptop `pc-dev`) liest zuerst [CLAUDE.md](../CLAUDE.md), diese Datei und [PROJEKT-PROMPT.md](PROJEKT-PROMPT.md).

## Wo wir stehen
- **Phase 0, 1, 2 abgeschlossen** (ADRs 0001–0011, Repo, Logo, Toolchain, CI grün auf GitHub: https://github.com/steled/kuboli, privat).
- **Phase 3 ist freigegeben**, wird auf `pc-dev` durchgeführt (Board ist angekommen, Akku verbaut).
- Zuvor auf dem Entwicklungsrechner `pc-old` offen geblieben: lokaler Docker-Build (`tools/build.sh`) nie ausgeführt; die CI hat den Build bestätigt.

## Nächster Schritt: Phase 3
1. Board anschließen, Port bestimmen. **Nur lesen:** 16 MB Flash mit `esptool read_flash` sichern, SHA-256 notieren, Image **außerhalb** des Repos ablegen (Urheberrecht Waveshare). Wiederherstellung dokumentieren und einmal testen.
2. Werks-Firmware statisch analysieren (`strings`: URLs, Hosts, IPs, Zertifikate). Dynamische Analyse (isoliertes Test-WLAN, Traffic-Mitschnitt, Raspberry Pi als Access Point) **nur mit ausdrücklicher Zustimmung**.
3. Hardware-Fakten aus Prompt-Abschnitt 3 gegen Schaltplan und Wiki prüfen, `docs/hardware.md` mit Quellen. Offene Zweifel: Mikrofonpfad (ES8311 ist mono, "Dual-Mikrofon" spricht für einen zusätzlichen ES7210), RTC-Versorgung bei ausgeschaltetem Board, PSRAM-Modus, Flash-Modus, Ladegrenze (80 %) des AXP2101.

## Randbedingungen und Wissen
- Keine irreversiblen Aktionen ohne Zustimmung (siehe CLAUDE.md), insbesondere Flash löschen erst nach Backup.
- Code MIT, Assets CC BY 4.0, Commits als `steled <34886888+steled@users.noreply.github.com>`, Trailer `Co-Authored-By: Claude …`.
- CI: [ci.yml](../.github/workflows/ci.yml) mit Änderungsfilter, Renovate statt Dependabot (Secret `RENOVATE_TOKEN` gesetzt). Branch-Schutz erst mit Teams-Plan oder öffentlichem Repo wirksam.
- Private Vulnerability Reporting vermutlich erst bei öffentlichem Repo verfügbar ([SECURITY.md](../SECURITY.md)).
- Markenregister-Prüfung bewusst zurückgestellt.
- Ideen des Nutzers: Batterieschutz (laden bis 80 %, Phase 8), Mikrofon nur auf Tastendruck für 5–10 s (Phase 13). Siehe `IDEAS.md` (lokal, nicht im Repo).
- Raspberry Pi vorhanden (Access Point für den Traffic-Test, Phase 3/11).
- Kein Docker auf `pc-old`; auf `pc-dev` einrichten.
