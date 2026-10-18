# Energie: Ziele und Messungen (Phase 8)

Stand: 2026-10-18. Messwerte folgen in Phase 8; dieses Dokument ist die DoD-Datei der Phase ([PROJEKT-PROMPT.md](PROJEKT-PROMPT.md)).

## Akku
LiPo 3,7 V, 1000 mAh laut Etikett, Stecker MX1.25 ([hardware.md](hardware.md)). Mit Ladegrenze ca. 80 % (Akkuschutz, Backlog) bleiben grob 800 mAh nutzbar, ohne Grenze grob 950 mAh.

## Ziele (mit dem Nutzer abgestimmt)
- **Laden alle 2–3 Tage** (Nutzer, 2026-10-18, Variante b): mindestens 3 Tage pro Ladung bei üblicher Nutzung.
- **Übliche Nutzung:** etwa 1 h Bildschirm an pro Tag, verteilt auf viele kurze Runden; sonst liegt Kuboli mit dunklem Bildschirm da (Nutzer, 2026-10-18: Kuboli ist ein Haustier mit Aufgaben, kein vollwertiges Spielzeug).
- Messung ohne Strommessgerät (der Nutzer hat keins): Entladetests mit Protokoll von Akkuspannung und Ladestand; der AXP2101 hat keine Strommessung (Datenblatt §6.10, [hardware.md](hardware.md)).

## Überschlag (vor der Messung, nur zur Einordnung)
3 Tage = 72 h mit ca. 800 mAh erlauben im Mittel etwa 11 mA. Wenn der Bildschirm im Betrieb etwa 150 mA braucht (Schätzung, wird gemessen) und eine Stunde am Tag an ist, kostet das 150 mAh pro Tag, über 3 Tage 450 mAh. Für die übrigen 69 h bleiben etwa 350 mAh, also **rund 5 mA in Bereitschaft**. Das ist nur mit Schlafmodus (Light Sleep) und angehaltener Anzeige erreichbar; bis 2026-10-18 zeichnete LVGL auch bei ausgeschaltetem Bildschirm weiter.

## Schritte und Messungen
| Datum | Schritt | Messung | Quelle |
|---|---|---|---|
| 2026-10-18 | Vorher: Bildschirm aus, LVGL zeichnet weiter | ~30 FPS, CPU ~36 % | [M] LVGL-sysmon (Phase 6) |
| 2026-10-18 | Bei dunklem Bildschirm wird nichts mehr gezeichnet (`lv_display_enable_invalidation()`); Animationen und Spielkern laufen weiter, beim Einschalten wird alles einmal neu gezeichnet | 0 Neuzeichnungen, CPU 1–6 % (vorher 32–51 % mit Bildschirm an) | [M] LVGL-sysmon, Board |
| 2026-10-18 | Stromsparen (Admin-Seite, Standard an): LVGL bei dunklem Bildschirm angehalten (`lvgl_port_stop()`, Spielkern-Tick alle 30 s aus `power_task`, LVGL-Zeit aus `esp_timer`), Takt 80–240 MHz (bei Bildschirm an fest 240 MHz per PM-Lock), automatischer Light Sleep nur auf Akku (mit USB würde die Konsole abreißen), Sensoren bei dunklem Bildschirm 10 Hz statt 50 Hz, Touch-INT (GPIO 11) weckt aus dem Light Sleep, Panel im Schlafmodus | Wecken per Tippen, Taste und Hochheben auf Akku und mit USB funktioniert (Nutzer); Verbrauch: Messlauf folgt | [M] Nutzer, Ereignisspeicher |
| 2026-10-18 | Panel-Schlaf: `esp_lcd_panel_disp_sleep()` des Treibers schickt das Panel in Deep Standby, Aufwachen mit Reset und Init dauerte **1.367 ms** (Begrüßung lief bei dunklem Panel, Nutzer: „kein Winken“). Jetzt normales Sleep In/Out (0x10/0x11) | Einschalten **117 ms**, Ausschalten 0–1 ms | [M] Ereignisspeicher |
| 2026-10-18 | Akku-Hinweise in der Sprechblase; Ladechip-Abfrage alle 2 s statt 5 s; Einstecken von USB schaltet den Bildschirm ein (Nutzer). Fund: Die LVGL-Task (7168 B Stack, Vorgabe von esp_lvgl_port) lief beim Zeichnen der Batterie über und Kuboli startete in einer Schleife neu; jetzt 12288 B | Stack-Rest der LVGL-Task 4,9–5,9 KB (Spitze ~7,4 KB); Hinweise am Board gesehen (Nutzer) | [M] Ereignisspeicher |

Hinweis zum Mitlesen der Konsole: Das Öffnen der USB-Schnittstelle unter Linux setzt DTR und RTS; nimmt ein Programm DTR vor RTS zurück (pyserial), startet der ESP32-S3 neu (`reset reason: USB`). Zum Mitlesen ohne Neustart erst RTS, dann DTR zurücknehmen (2026-10-18).

## Uhr über USB stellen
Ohne Netz (ADR 0007) hat Kuboli keine Zeitquelle. Am PC mit USB-Kabel: `tools/set-clock.py` setzt die Uhr auf die Zeit des PCs (UTC), `tools/set-clock.py --query` zeigt sie nur an. Die Firmware liest über den USB-Serial-JTAG-Treiber Textzeilen: `TIME <Unix-Sekunden>` (nur 2026–2099, sonst `ERR`) und `TIME?`; Antworten als Logzeile `usbcmd: OK …`. Eingaben vom Kabel gelten als nicht vertrauenswürdig: nur druckbare Zeichen, höchstens 47 pro Zeile, Zahl streng geprüft (getestet 2026-10-18 mit Fehleingaben). Erster Lauf: Die Board-Uhr ging 8 s nach. Offen: prüfen, ob der USB-Treiber den Light Sleep auf Akku beeinflusst (Messlauf).
