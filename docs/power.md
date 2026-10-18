# Energie: Ziele und Messungen (Phase 8)

Stand: 2026-10-18. Messwerte folgen in Phase 8; dieses Dokument ist die DoD-Datei der Phase ([PROJEKT-PROMPT.md](PROJEKT-PROMPT.md)).

## Akku
LiPo 3,7 V, 1000 mAh laut Etikett, Stecker MX1.25 ([hardware.md](hardware.md)). Mit Ladegrenze ca. 80 % (Akkuschutz, Backlog) bleiben grob 800 mAh nutzbar, ohne Grenze grob 950 mAh.

## Ziele (mit dem Nutzer abgestimmt)
- **Laden alle 2–3 Tage** (Nutzer, 2026-10-18, Variante b): mindestens 3 Tage pro Ladung bei üblicher Nutzung.
- **Übliche Nutzung:** etwa 1 h Bildschirm an pro Tag, verteilt auf viele kurze Runden; sonst liegt Kuboli mit dunklem Bildschirm da (Nutzer, 2026-10-18: Kuboli ist ein Haustier mit Aufgaben, kein vollwertiges Spielzeug).
- Messung ohne Strommessgerät (der Nutzer hat keins): Entladetests mit Protokoll von Akkuspannung und Ladestand; der AXP2101 hat vermutlich keine Strommessung (im Datenblatt zu prüfen).

## Überschlag (vor der Messung, nur zur Einordnung)
3 Tage = 72 h mit ca. 800 mAh erlauben im Mittel etwa 11 mA. Wenn der Bildschirm im Betrieb etwa 150 mA braucht (Schätzung, wird gemessen) und eine Stunde am Tag an ist, kostet das 150 mAh pro Tag, über 3 Tage 450 mAh. Für die übrigen 69 h bleiben etwa 350 mAh, also **rund 5 mA in Bereitschaft**. Das ist nur mit Schlafmodus (Light Sleep) und angehaltener Anzeige erreichbar; bis 2026-10-18 zeichnete LVGL auch bei ausgeschaltetem Bildschirm weiter.

## Schritte und Messungen
| Datum | Schritt | Messung | Quelle |
|---|---|---|---|
| 2026-10-18 | Vorher: Bildschirm aus, LVGL zeichnet weiter | ~30 FPS, CPU ~36 % | [M] LVGL-sysmon (Phase 6) |
| 2026-10-18 | Bei dunklem Bildschirm wird nichts mehr gezeichnet (`lv_display_enable_invalidation()`); Animationen und Spielkern laufen weiter, beim Einschalten wird alles einmal neu gezeichnet | 0 Neuzeichnungen, CPU 1–6 % (vorher 32–51 % mit Bildschirm an) | [M] LVGL-sysmon, Board |

## Akku-Protokoll für Entladetests
Admin-Seite → „Akku-Log“ schaltet das Protokoll ein oder aus (nach jedem Neustart aus). Es schreibt alle 5 min eine Zeile nach `KUBOPWR.CSV` auf der TF-Karte, mit Synchronisierung, damit die letzte Zeile erhalten bleibt, wenn der Akku leer ist. Spalten: `utc, uptime_s, vbat_mv, battery_pct, vbus, direction, screen_on_total_s, pmu_ok`. Der Status steht auf der Admin-Seite. Ablauf eines Tests: voll laden, USB abziehen, Protokoll einschalten, liegen lassen bis der Akku leer ist (oder bis zu einem vereinbarten Stand), Karte am PC auslesen. Aus dem Abfall des Ladestands ergibt sich der mittlere Strom: 1 % ≈ 10 mAh.
