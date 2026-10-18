# Energie: Ziele und Messungen (Phase 8)

Stand: 2026-10-18. Messwerte folgen in Phase 8; dieses Dokument ist die DoD-Datei der Phase ([PROJEKT-PROMPT.md](PROJEKT-PROMPT.md)).

## Akku
LiPo 3,7 V, 1000 mAh laut Etikett, Stecker MX1.25 ([hardware.md](hardware.md)). Mit Ladegrenze ca. 80 % (Akkuschutz, Backlog) bleiben grob 800 mAh nutzbar, ohne Grenze grob 950 mAh.

## Ziele (mit dem Nutzer abgestimmt)
- **Laden alle 2–3 Tage** (Nutzer, 2026-10-18, Variante b): mindestens 3 Tage pro Ladung bei üblicher Nutzung.
- „Übliche Nutzung“: Annahme bitte bestätigen (siehe unten).

## Überschlag (vor der Messung, nur zur Einordnung)
3 Tage = 72 h mit ca. 800 mAh erlauben im Mittel etwa 11 mA. Wenn der Bildschirm im Betrieb etwa 150 mA braucht (Schätzung, wird gemessen) und eine Stunde am Tag an ist, kostet das 150 mAh pro Tag, über 3 Tage 450 mAh. Für die übrigen 69 h bleiben etwa 350 mAh, also **rund 5 mA in Bereitschaft**. Das ist nur mit Schlafmodus (Light Sleep) und angehaltener Anzeige erreichbar; heute zeichnet LVGL auch bei ausgeschaltetem Bildschirm weiter.
