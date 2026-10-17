# Changelog

Alle Änderungen nach [SemVer](https://semver.org/).

## [Unreleased]
- Werkzeug: Claude-Code-Hooks (`.claude/settings.json`, `tools/claude-hooks/ideas.sh`) blenden die lokale `IDEAS.md` zu Sitzungsbeginn und nach Änderungen automatisch ein; `IDEAS.md` steht in `.gitignore`.
- Phase 6 (Erweiterungen): Arme mit Hand, vier abwechselnde Begrüßungen beim Hochheben (rechts/links winken, jubeln, Freudensprung); Spielpause: nach 4 × Spielen in 30 min ruht sich Kuboli 45 min aus (Sprechblase mit durchgestrichenem Ball, müder Ton, Ball-Knopf blass); Knappe Bedürfnisse einheitlich erkannt (Rundungsfehler behoben), Admin-Test „Bedürfnisse 25 %“ macht alle vier sofort knapp und löst den Ruf direkt aus, Blitz in der Denkblase zuletzt; Lautstärke im Eltern-Menü (Standard 60), Menüs halten den Bildschirm an; Admin-Seite hinter 5 Tipps auf die Eltern-Überschrift (Info, Testfunktionen); Aufnehm-Erkennung repariert; Eigenleben (umschauen, gähnen, hüpfen, zappeln), Begrüßung mit winkendem Arm beim Aufnehmen, sanftes Rufen bei knappem Bedürfnis; Streicheln und Kitzeln als Geste mit Herzchen, Streicheln füllt Spaß höchstens bis 50 %; Augen folgen der Neigung, Kuboli rutscht mit und reagiert auf Kopfstand; Eltern-Menü (Datum, Uhrzeit, Sommerzeit, Nachtruhe); automatische Sommer-/Winterzeit MEZ/MESZ.
- Phase 6: Oberfläche mit animiertem Kuboli, Bedürfnis-Symbolen und Knöpfen, Ausblenden bei Ruhe, Weckregel im Schlaf, Bildschirm-Aus, Nachtdimmung, Pixel-Shift; PC-Simulator; Bild-Pipeline; Zeichenpuffer im PSRAM; 31–49 FPS ([ADR 0016](docs/adr/0016-ui-architektur.md)).
- Phase 5: Spielkern `pet_core` mit Bedürfnissen, Lebensphasen, Stimmungen, Nachtruhe, Offline-Obergrenze, Trost-Bonus und Schlafregeln; Wochensimulation `tools/pet_sim` ([ADR 0015](docs/adr/0015-spielkern-modell.md), [balancing.md](docs/balancing.md)).
- Phase 4: Board-Treiber für I²C, AXP2101, Tasten, RTC, IMU (mit Schüttel-Erkennung), Display, Touch, Audio, TF-Karte; Diagnosemodus ([ADR 0013](docs/adr/0013-display-touch-treiber.md), [ADR 0014](docs/adr/0014-audio-codec-treiber.md)).
- Phase 3: Flash-Sicherung der Werks-Firmware, Analyse (xiaozhi, Cloud), Hardware-Referenz [hardware.md](docs/hardware.md); LVGL 9.5 ([ADR 0012](docs/adr/0012-lvgl-v9.md)).
- Repo-Gerüst, Logo, ADRs 0001–0011, Toolchain und CI (Phase 2).
