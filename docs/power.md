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
| 2026-10-19 | **Erster Entladetest über Nacht** (Stromsparen an, Bildschirm insgesamt ~1 min an): 18.10. 20:26 → 19.10. 06:41 (10,25 h) von 91 % auf 16 % (4,05 → 3,60 V) | **≈ 73 mA im Mittel** (75 % × 1000 mAh / 10,25 h; Ladestandsanzeige springt zwischen 52 % und 23 %), Ziel ~5 mA; so hält Kuboli nur etwa 13 h | [M] `KUBOPWR.CSV` |
| 2026-10-19 | Ursache per `CONFIG_PM_PROFILING` (`esp_pm_dump_locks`): Der I2S-Treiber hält die Sperre `APB_FREQ_MAX` **100 % der Zeit**, solange der Kanal aktiviert ist; der Chip war nie im Light Sleep (APB_MAX 93 %, CPU_MAX 6 %). Fix: Audio nur während einer Tonfolge offen (`board_audio_idle()` schließt I2S, Codec und Verstärker) | Sperre danach nur noch beim Start 23 ms; Verbrauch: zweiter Messlauf folgt | [M] USB-Befehl `PM` |
| 2026-10-19 | Kurztest auf Akku nach dem Fix (61 min, kaum Bildschirm) | Chip **~12 % wach, ~88 % im Light Sleep** (vorher 0 %); Ladestand 19 → 16 % (3,65 → 3,60 V), grob ~30 mA, bei niedrigem Ladestand ungenau. Vermutung: im Schlaf ziehen noch Display, Touch, Sensoren; Messlauf über Nacht folgt | [M] `PM`, `EVENTS` |
| 2026-10-19/20 | Nachttest #2 (vollgeladen bis 4,1 V, Akku-Log nicht aktiv: Einschalten löste einen Watchdog-Neustart aus, siehe CHANGELOG) | 8,7 h auf Akku, Ladestand 95 → 71 % (3,89 V): **~28 mA im Mittel** (1 % ≈ 10 mAh, Anzeige des Ladechips grob); Chip ~97 % im Light Sleep (`PM`: CPU_MAX 2,4 %, APB_MIN 0,4 %). Der Rest kommt von Verbrauchern, die im Schlaf weiterlaufen (Display im Sleep-Modus, Touch, IMU mit 10 Hz, Codec, TF-Karte); Ziel ~5 mA | [M] `PM`, `EVENTS` |
| 2026-10-20 | Tiefschlaf nach 30 min Dunkelheit (Nutzer; zuerst 10 min): Panel per Treiber in Deep Standby (`esp_lcd_panel_disp_sleep`, Aufwachen mit Reset und Init), Touch-Controller schläft (`0xD101`/`0xD105`, Wecken per Reset), Touch-Interrupt nicht mehr Weckquelle; Wecken per Taste oder Hochheben. Ziel: herausfinden, ob Display-Modul oder Touch die ~25 mA ziehen. Datenblatt IMU: Beschleunigungssensor 0,134 mA (125 Hz) bzw. 0,03–0,055 mA (Low Power) – die IMU ist es nicht [QMI] Tab. 15 | Ein-/Ausschlafen am Board ohne Fehler; Verbrauch: Nachttest #3 folgt | [M] `DEEP`, `EVENTS` |
| 2026-10-20 | Watchdog-Neustarts beim Umschalten des Akku-Logs (am Kabel und auf Akku). Core Dump: `taskLVGL` in `wait_for_flushing()` (lv_refr.c:1500), einer reinen Warteschleife auf das Ende der Display-Übertragung; das Fertig-Signal des SPI-Transfers kam nie. Abhilfe: eigene `flush_wait_cb` mit Pausen und 500 ms Zeitlimit, Zähler auf der Admin-Seite. Ursache laut Konsole: `spi_master: Failed to allocate priv TX buffer` – ohne `psram_dma_direct` kopiert der SPI-Treiber jedes Bild aus dem PSRAM in internes DMA-RAM; mit eingebundener TF-Karte reichte das nicht mehr. Fix: `io_cfg.flags.psram_dma_direct = 1` | Neustart vorher in wenigen Versuchen reproduzierbar; mit Zeitlimit: Bildfehler, 24→122 Timeouts; mit Fix: Test folgt | [M] Core Dump |
| 2026-10-19 | Töne: Audio vor jedem Ton zu öffnen gab ein „Pop“ und schnitt kurze Töne ab (Nutzer). Jetzt 40 ms Stille nach dem Öffnen, Audio schließt erst 2 s nach dem letzten Ton | Töne wieder in Ordnung (Nutzer) | [M] Nutzer |

## Akku-Protokoll für Entladetests
Admin-Seite → „Akku-Log“ schaltet das Protokoll ein oder aus (nach jedem Neustart aus). Es schreibt alle 5 min eine Zeile nach `KUBOPWR.CSV` auf der TF-Karte, mit Synchronisierung, damit die letzte Zeile erhalten bleibt, wenn der Akku leer ist. Spalten: `utc, uptime_s, vbat_mv, battery_pct, vbus, direction, screen_on_total_s, pmu_ok`. Der Status steht auf der Admin-Seite. Ablauf eines Tests: voll laden, USB abziehen, Protokoll einschalten, liegen lassen bis der Akku leer ist (oder bis zu einem vereinbarten Stand), Karte am PC auslesen. Aus dem Abfall des Ladestands ergibt sich der mittlere Strom: 1 % ≈ 10 mAh.

## Ereignisspeicher (Tests auf Akku)
Ohne USB gibt es keine Konsole. Die Firmware merkt sich deshalb die letzten 24 Ereignisse (Bildschirm an/aus mit Panel-Dauer, Hochheben mit Ergebnis, Tasten bei dunklem Bildschirm, USB an/ab mit Akkustand) und gibt sie 20 s und 60 s nach dem Wiedereinstecken von USB auf der Konsole aus (`power: last events`).

## Uhr über USB stellen
Ohne Netz (ADR 0007) hat Kuboli keine Zeitquelle. Am PC mit USB-Kabel: `tools/set-clock.py` setzt die Uhr auf die Zeit des PCs (UTC), `tools/set-clock.py --query` zeigt sie nur an. Die Firmware liest über den USB-Serial-JTAG-Treiber Textzeilen: `TIME <Unix-Sekunden>` (nur 2026–2099, sonst `ERR`) und `TIME?`; Antworten als Logzeile `usbcmd: OK …`. Eingaben vom Kabel gelten als nicht vertrauenswürdig: nur druckbare Zeichen, höchstens 47 pro Zeile, Zahl streng geprüft (getestet 2026-10-18 mit Fehleingaben). Erster Lauf: Die Board-Uhr ging 8 s nach. Offen: prüfen, ob der USB-Treiber den Light Sleep auf Akku beeinflusst (Messlauf).

## Diagnose über USB
**Core Dump** (2026-10-20): Ein Absturz oder Watchdog-Neustart schreibt den Zustand aller Tasks beider Kerne in die Partition `coredump` (0x420000, 128 KB, ELF-Format). Auslesen: `esptool read-flash 0x420000 0x20000 core.bin`, dann im IDF-Container `esp-coredump info_corefile -t raw -c core.bin kuboli.elf` mit der **passenden** ELF-Datei des geflashten Stands. Grund: Ein Watchdog trat nur auf Akku auf (ohne Konsole), und die eigene Notiz erfasst nur den Kern des Watchdog-Interrupts.

`tools/set-clock.py` öffnet die Schnittstelle ohne Reset; dieselbe Funktion nutzen kleine Befehle der Firmware (`usbcmd.c`): `PM` gibt die Zeit wach / im Light Sleep seit dem Start und alle Stromspar-Sperren aus (`CONFIG_PM_PROFILING`), `EVENTS` den Ereignisspeicher, `LOG` die Datei `KUBOPWR.CSV` von der TF-Karte, `DEEP` löst den Tiefschlaf aus, sobald der Bildschirm dunkel ist (sonst nach 30 min). Ablauf eines Tests auf Akku: USB ab, warten, USB an, dann `PM`/`EVENTS`/`LOG` abfragen.

Hinweis (2026-10-19): Der Spielkern-Takt bei dunklem Bildschirm läuft nur, solange der Eltern-Timer läuft oder klingelt, alle 5 s statt alle 30 s (`BG_TICK_TIMER_MS` in `main/power.c`, Wunsch des Nutzers).

Hinweis zum Mitlesen der Konsole: Das Öffnen der USB-Schnittstelle unter Linux setzt DTR und RTS; nimmt ein Programm DTR vor RTS zurück (pyserial), startet der ESP32-S3 neu (`reset reason: USB`). Zum Mitlesen ohne Neustart erst RTS, dann DTR zurücknehmen (2026-10-18).
