# ADR 0018: Spielstand: Format, Schreibregeln und Robustheit

Status: akzeptiert (2026-10-18)

## Kontext
Phase 7 verlangt, dass Kuboli und die Einstellungen Neustarts, leere Akkus und Firmware-Updates überstehen. [ADR 0009](0009-persistenz-eigene-partition.md) legt eine eigene Partition mit zwei Slots (A/B), Versionsnummer und CRC fest. Offen waren das Format, wann geschrieben wird (Flash-Verschleiß), der Umgang mit einer falschen Uhr nach Stromverlust und Watchdog/Brownout.

## Optionen
- **Format:** `pet_state_t` als Speicherabbild (`memcpy`) oder feldweise kodiert (Little Endian). Ein Abbild hängt von Compiler, Ausrichtung und Füllbytes ab und lässt sich schlecht migrieren.
- **Schreiben:** bei jeder Änderung, in festen Abständen oder ereignisgesteuert mit Drossel.
- **Slots:** zwei Sektoren (A/B) oder ein Ring aus vielen Sektoren (mehr Verschleißausgleich, mehr Code).

## Entscheidung
- **Partition `save`** (Typ `data`, Subtyp `0x40`) bei `0x410000`, 8 KB = zwei Sektoren zu 4 KB, ein Slot je Sektor ([partitions.csv](../../firmware/partitions.csv)). App und NVS bleiben unverändert, ein Flashen der Firmware überschreibt den Spielstand nicht.
- **Datensatz** (`components/storage/save.c`, hardwareunabhängig): 16 Byte Kopf (Magic `KBSV`, Format-Version, Nutzdatenlänge, Folgenummer, CRC-32 über Kopf und Nutzdaten) und 84 Byte Nutzdaten v1 (Bedürfnisse, Zeitstempel, Schlaf- und Spielzustand, Einstellungen, Speicherzeit), feldweise Little Endian.
- **Prüfen beim Laden:** Datensätze sind nicht vertrauenswürdig. Länge, Version, CRC und jeder Wertebereich (Bedürfnisse 0–100 %, Flags 0/1, Nachtruhe < 24 h, Lautstärke ≤ 100, UTC-Versatz −12 h bis +14 h, Alter ≥ 0) werden geprüft; ein ungültiger Slot zählt als leer.
- **Auswahl:** Gültiger Slot mit der höheren Folgenummer (Serienzahl-Vergleich, auch über den 32-Bit-Überlauf). Ist der neueste Slot beschädigt, gilt der ältere.
- **Atomar schreiben:** Immer in den anderen Slot: Sektor löschen, Nutzdaten schreiben, **zuletzt den Kopf**, dann zurücklesen und prüfen. Bis der Kopf vollständig ist, bleibt der alte Datensatz gültig.
- **Migration:** Die Format-Version ist die Hauptversion. Neue Felder werden angehängt; längere Nutzdaten werden akzeptiert und der unbekannte Rest ignoriert, kürzere abgelehnt. Bei einer unvereinbaren Änderung steigt die Version, und der Decoder bekommt einen Zweig `v1 → aktuell`. Eine unbekannte, neuere Version (Firmware zurückgespielt) gilt als leer: Kuboli startet neu. Das ist bewusst einfach gehalten.
- **Schreibregeln (Firmware, `main/persist.c`):** Einstellungen sofort. Der Spielstand wird als „geändert“ markiert, wenn die UI eine Aktion oder ein Ereignis meldet (`state_changed`), nicht beim bloßen Verfall: Der Verfall wird beim nächsten Start aus `last_utc` nachgerechnet. Geschrieben wird, sobald der Bildschirm ausgeht (Ende einer Spielrunde), beim Drücken der PWR-Taste (langes Drücken schaltet nach 4 s aus) oder spätestens 5 min nach der Änderung; höchstens alle 10 s (außer Einstellungen und PWR). Eigene Task mit niedriger Priorität.
- **Verschleiß:** Bei etwa 30 Spielrunden am Tag sind das ungefähr 15 Löschvorgänge pro Sektor und Tag. Bei 100.000 Zyklen pro Sektor reicht das über 15 Jahre. Die 100.000 Zyklen stammen aus dem Datenblatt des Schwesterchips XM25QH128A (typischer Wert); für den verbauten XM25QH128D ist der Wert noch nicht belegt ([hardware.md](../hardware.md)). Deshalb bleibt es bei zwei Slots, kein Ring.
- **Uhr nach Stromverlust:** Ist die RTC ungültig (OS-Flag), unplausibel (vor 2026) oder mehr als 1 h hinter der letzten Speicherzeit, setzt die Firmware sie auf die spätere von Speicherzeit und Build-Zeit. Kuboli macht dort weiter, wo es war, statt mit einer Fantasiezeit zu rechnen; die Eltern stellen die Uhr dann im Eltern-Menü. Eine Uhr, die weit vorgeht, begrenzt der Spielkern ohnehin (8 h Verfall, 24 h Alter, [ADR 0003](0003-haertegrad-sanft.md)).
- **Watchdog:** Task-Watchdog (5 s) mit Panic-Neustart (`CONFIG_ESP_TASK_WDT_PANIC`), überwacht die Idle-Tasks und die Eingabe-Task; Interrupt-Watchdog wie im IDF-Standard. Nach einem Neustart wird der letzte Spielstand geladen.
- **Brownout:** IDF-Standard (Erkennung an, Stufe 7, Neustart). Der Grund des letzten Neustarts steht auf der Admin-Seite.
- **Zurücksetzen:** Im Eltern-Menü (Seite 2, „Neues Kuboli …“, mit Sicherheitsabfrage) beginnt ein neues Kuboli; die Einstellungen bleiben.

**Erweiterung 2026-10-19:** An die Nutzdaten wurden die Zahn-Felder angehängt (96 statt 84 Byte, Version bleibt 1): Datensätze mit 84 Byte werden weiter gelesen, die neuen Felder sind dann 0. Getestet in `tests/test_save.c`. Ebenfalls 2026-10-19: Byte 86 (bisher reserviert) ist `unhatched` (Vor-Phase Geschenkpaket); in älteren Datensätzen 0, ein bestehendes Kuboli gilt also als geschlüpft. Danach angehängt: `hatch_utc` (Bytes 96–103, Nutzdaten 104 Byte) für den Geburtstag; fehlt es (ältere Datensätze), wird es aus `last_utc - age_s` geschätzt (`pet_hatch_utc()`). Ebenfalls 2026-10-19 für Sterne und Themes angehängt (Nutzdaten 116 Byte): `stars` u16 (104), `themes` u16 (106, Bit je freigeschaltetem Theme), `theme`, `star_pending`, `day_sad`, `day_cared` u8 (108–111), `theme_day` i32 (112, lokaler Tag des letzten Theme-Wechsels). Ältere Datensätze lesen alles als 0 (klassisches Aussehen, keine Sterne). Abgelehnt werden unbekannte Theme-Bits, ein gewähltes, aber nicht freigeschaltetes Theme, mehr als 7 wartende Sterne und Tagesmerker > 1.

## Konsequenzen
- Tests auf dem Host (`tests/test_save.c`): jede Kürzung und jeder einzelne Bitfehler werden erkannt, Werte außerhalb des Bereichs abgelehnt. Bei angehängten Feldern bleibt das Format lesbar, Folgenummern dürfen überlaufen. Für den Stromausfall wird nach jeder möglichen Anzahl Byte-Operationen eines Schreibvorgangs abgeschaltet (NOR-Modell: Löschen setzt 0xFF, Schreiben löscht nur Bits). Danach lädt immer der alte oder der neue Datensatz, und Speichern funktioniert wieder.
- Fuzzing mit libFuzzer (`tests/fuzz/fuzz_save.c`, ASan/UBSan): beliebige Slot-Inhalte, dazu derselbe Inhalt mit passender CRC, damit auch die Wertprüfung erreicht wird. Der Startkorpus besteht aus gültigen Datensätzen. In der CI läuft der Fuzzer 120 s, lokal 10 min mit `tools/fuzz.sh`.
- Der UI-Zustand, der nicht im Spielkern liegt (z. B. letzter Ruf), wird nicht gespeichert; nach einem Neustart darf Kuboli einmal früher rufen.
- Flash-Schreibvorgänge halten den Cache kurz an. Gespeichert wird deshalb bevorzugt bei ausgeschaltetem Bildschirm.
