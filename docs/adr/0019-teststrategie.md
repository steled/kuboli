# ADR 0019: Teststrategie – Fehler automatisch finden statt am Board

Status: akzeptiert (2026-10-21), Umsetzung in Schritten (siehe unten)

## Kontext
Der Nutzer (2026-10-21): Fehler wie diese soll er nicht jedes Mal selbst am Board finden müssen:
- der Partyhut dreht beim Umfallen nicht mit oder wird abgeschnitten,
- Umdrehen auf die Seite löst die falsche Reaktion aus,
- Konfetti stört das Waschen,
- der Schein bleibt nach dem Wachsen hell,
- der zweite PIN-Fehlversuch sieht aus wie „nichts passiert“.

„Das Testing muss wirklich besser werden, da ich nicht jedes Mal alles von vorne testen kann.“ Dazu: die Lebensstufen (Geschenk, Baby, Kind, groß) nicht vergessen; Tests möglichst lokal laufen lassen, um GitHub-Runner-Minuten zu sparen. Ist ein Stand lokal durchgelaufen, braucht ihn der Runner nicht zu wiederholen; sonst muss der Runner ihn prüfen.

Ursachen der durchgerutschten Fehler:
- Die Simulator-Szenen prüften Funktionen einzeln, nicht in Kombination, etwa Hut **und** Umfallen oder Waschen **während** Konfetti.
- Die Bilder musste jemand ansehen.
- Die Szenen liefen als eine lange Folge; ein früher Fehler verfälschte alle späteren.
- Der Simulator hatte 256 KB LVGL-Speicher, das Board 96 KB.
- LVGL-Warnungen ließen keinen Test fehlschlagen.

## Entscheidung
Tests sind die Quelle der Sicherheit, nicht das Ansehen von Bildern. Am Board bleibt nur, was der Simulator nicht kann: Touch-Gefühl, Lagesensor, Ton, Strom. Auch dafür kommt ein Selbsttest per USB (Schritt 9).

**Regel ab jetzt:**
- Für jeden gefundenen Fehler entsteht zuerst ein Test, der ohne die Korrektur fehlschlägt.
- Jede neue Prüfung wird per Gegenprobe gezeigt: Der alte Fehler wird absichtlich wieder eingebaut, und die Prüfung muss ihn finden.

### Schritte
1. **Test-Gerüst im Simulator** (umgesetzt 2026-10-21):
   - `kuboli_sim --test [NAME…]`.
   - Jeder Test (`SIM_TEST(name)` in `simulator/tests/*.c`) läuft in einem eigenen Prozess mit frischem LVGL und frischer Oberfläche, parallel auf allen Kernen.
   - `EXPECT()` meldet Datei und Zeile, ein Absturz zählt als Fehlschlag.
   - LVGL-Warnungen und -Fehler lassen den Test fehlschlagen.
   - Ereignisspur `ui_platform_t.trace` (z. B. `pin wrong 2`, `sound happy`), auf dem Board in der seriellen Ausgabe.
   - Zweite Bauart mit AddressSanitizer und UBSan (`-DKUBOLI_SIM_ASAN=ON`); LVGL läuft dabei auf `malloc`, damit der Sanitizer jedes Objekt sieht. Sie läuft ohne Bildvergleich (`--no-golden`), weil die Admin-Seite dann andere Speicherwerte zeigt.
   - **Dunkler Bildschirm wie am Board** (2026-10-22): Mit Stromsparen (Standard) hält das Board LVGL samt Uhr an (`lvgl_port_stop`), liest keine Berührung und ruft nur alle 30 s (5 s bei laufendem Timer) `ui_background_tick()`. Der Simulator macht es genauso; `sim_no_pause()` nur für Tests, die das ausdrücklich nicht wollen.
   - Fund: Die PIN-Sperre zählte LVGL-Zeit, die Minute lief im Dunkeln nicht weiter („Noch 27 s“ nach 2 min). Sie zählt jetzt Echtzeit; der kritische Akku wird im Dunkeln vom Hintergrund-Tick bemerkt, also bis zu 30 s später.
   - LVGL-Speicher wie auf dem Board: 96 KB im 32-Bit-Build (`-DKUBOLI_SIM_M32=ON`, nur Tests, ohne Fenster und zlib; braucht `gcc-multilib`), sonst doppelt so viel, weil 64-Bit-Zeiger die Objekte größer machen. Gemessen: Admin-Seite 52 KB Spitze im 32-Bit-Build gegen 81 KB im 64-Bit-Build; am Board waren es 45 KB mit Kinder-Menü (2026-10-19). Eigene Referenzdatei `golden-m32.txt`, weil die Admin-Seite den echten Speicher zeigt.
2. **Automatische Prüfungen bei jedem Bild** (umgesetzt 2026-10-21, `simulator/sim_check.c`):
   - Nichts Sichtbares wird von seinem Elternobjekt oder vom Bildschirmrand abgeschnitten. Das gilt nach der Regel von LVGL 9.6: Auch `overflow_visible` erlaubt nur den Zusatzrand `ext_draw_size`.
   - Kein Text überdeckt einen anderen Text oder ein Zeichen (Punkte, Symbole, Knöpfe).
   - Kein Knopf überdeckt einen anderen.
   - Verdecktes zählt nicht, also was hinter einer undurchsichtigen Fläche liegt. Was gerade ein- oder ausblendet, zählt erst, wenn es ganz da ist.
   - Gewollte Ausnahmen markiert die Oberfläche selbst: `ui_mark_free()` für Teile, die absichtlich hinausgehen (Konfetti, das rollende Gesicht im Salto), `ui_mark_overlay()` für Text absichtlich über einem Bild (Preis auf der Theme-Vorschau).
   - Gegenproben: alte Hut-Fehler (kein Platz unten, kein Platz seitlich), der lange PIN-Hinweis über den Punkten, der Sternezähler hinter der Sprechblase.
   - Erste Funde: Sternezähler und Akku-Symbol schauten hinter Sprechblasen hervor, die Schleife verschwand beim Auspacken, der Rauch der Kerze wurde abgeschnitten, „z Z“ berührte den Körper.
3. **Kubolis Teile hängen zusammen** (umgesetzt 2026-10-21, `simulator/sim_kuboli.c`): Für jede Kombination aus Stufe, Theme, Lage und Hut prüft der Test, wo die Teile liegen:
   - Hut auf dem Kopf, Locke beim Baby, Ohren am Körper,
   - Augen und Mund im Gesicht, zur Lage passend.
   - Gerechnet wird im Gesichtskoordinatensystem: Das Bild wird um Kubolis Drehung zurückgedreht, bei Bögen zählt der sichtbare Strich.
   - Gegenproben: Hut dreht nicht mit (492 Meldungen), Locke unter dem Hut versteckt (90).
   - Kontrast (Nutzer, 2026-10-22: „brauchen wir die Tests auch für die unterschiedlichen Farben?“): Im gerenderten Bild müssen sich die Augen vom Körper direkt daneben abheben, Kontrast nach WCAG mindestens 3:1, in jeder Farbe, Stufe, Stimmung und Lage. Gegenprobe: mittelbraunes Gesicht fällt durch (1,8–2,7).
4. **Kombinationen** (umgesetzt 2026-10-21, `simulator/tests/test_matrix.c`):
   - 3 Stufen × 7 Themes, je ein Test; dazu das Geschenk in allen Lagen.
   - Je 6 Zustände (froh, traurig, schlafend, jeweils mit und ohne Geburtstagshut) × 5 Lagen: aufrecht, rechts, Kopf, links, von links direkt nach rechts.
   - Die Lagen werden wie am Board durch Kippen erreicht.
   - Prüfungen aus 2 und 3 bei jedem Bild, zusammen 631 Bilder in etwa 4 s.
   - Fund: „z Z“ lag beim Hündchen auf dem Schlappohr.
5. **Bedienung unter Störungen** (umgesetzt 2026-10-21, `simulator/tests/test_interact.c`):
   - Gesten: Füttern, Waschen, Zähneputzen, Spielen, Streicheln, Eltern-Menü halten.
   - Störungen: Konfetti, Torte, Timer-Alarm, Sprechblase, wartender Stern, leerer Akku, Kopfstand.
   - Jede Geste muss unter jeder Störung wirken. Der Finger zielt dorthin, wo Mund und Körper gerade wirklich sind, auch im Kopfstand.
   - Waschen und Zähneputzen dürfen unter einer Störung höchstens ein Viertel mehr Rubbelbewegungen brauchen als in Ruhe.
   - Ergebnis über die Ereignisspur: `action feed ok`, `action wash ok`, `alarm off`, `grow tapped`.
   - Gewollte Ausnahmen: Streicheln während Weckton oder Torte schaltet den Wecker aus bzw. lässt Kuboli wachsen.
   - **Board-Zeit** (`sim_board_timing()`): Zeichnen kostet simulierte Zeit wie am Board, 650 ns je Pixel, gemessen mit dem Board-Selbsttest (Schritt 9, Teil 3; vorher 250 ns, geschätzt aus `docs/hardware.md`). Der Finger bewegt sich nach der Uhr, ein beschäftigtes Bild liest ihn also seltener ab.
   - Grenze: Der Konfetti-Fehler vom Board (Waschen klappte schlechter) ließ sich im Simulator auch ohne die Korrektur nicht nachstellen; Konfetti kostet im Modell nur ~13 % mehr Zeichenzeit. Die Ursache liegt vermutlich im Timing des echten Boards. Messen kann das erst der Board-Selbsttest (Schritt 9), der dort auch den Wert je Pixel bestimmt.
6. **„Alles wieder normal“** (umgesetzt 2026-10-21, `simulator/tests/test_restore.c`, `kuboli_snapshot()`): Nach jeder Reaktion und Animation müssen alle Objekte ihren Ausgangszustand haben (Größe, Lage, Farbe, Deckkraft, Sichtbarkeit). Das hätte den hellen Schein gefunden.
   - Jede der 16 Reaktionen läuft aus der Ruhe, mit allen Stufen, drei Themes (ohne Ohren, Spitzohren, Schlappohren) und vier Lagen.
   - Danach wartet der Test, bis keine endliche Animation mehr läuft, und vergleicht alles Sichtbare: Deckkraft, Farben, Größe, Drehung, Text und die Lage, solange nichts sie animiert.
   - Für „wie nie passiert“ entsteht der Vergleich in einer frischen Kopie des Tests (`fresh_snapshot()`, ein Fork). Ein Vergleich im selben Prozess fand den hellen Schein nicht, weil er dort auch beim Vergleichs-Kuboli blieb.
   - Zusätzlich bei jedem Bild: nichts bleibt verschoben, wenn keine Animation es mehr bewegt. Ausnahmen: gedrückte Knöpfe sinken ein, `ui_mark_offset()` für Kubolis Gleiten beim Kippen.
   - Funde: Der Sternezähler im Kinder-Menü blieb nach dem „Nein“-Wackeln 8 px links, das Geschenk nach dem Wackeln 7 px.
   - Gegenproben, Lehre daraus: Erst prüfen, dass die veränderte Firmware überhaupt baut; sonst testet man das alte Programm.
7. **Bildvergleich** (umgesetzt 2026-10-21): Jedes Szenenbild wird mit einem Referenzbild verglichen. Ungewollte Änderungen fallen auf; gewollte bestätigt man mit einer Gegenüberstellung vorher/nachher.
   - Im Repo steht nur ein Hash je Bild (`simulator/golden.txt`, FNV-1a über das, was der Bildschirm zeigt, 793 Bilder). Der Simulator ist deterministisch: zwei Läufe ergeben dieselben Bilder.
   - Weicht ein Bild ab, schlägt sein Test fehl. `tools/sim-golden-diff.sh [REF]` baut den alten Stand in einem Git-Worktree, rendert beide und schreibt für jedes geänderte Bild „alt | neu | Unterschied rot“.
   - Nach dem Ansehen: `kuboli_sim --test --update-golden`. Bei einem vollen Lauf fallen Einträge weg, zu denen kein Bild mehr entsteht.
   - Die PNGs sind jetzt mit zlib komprimiert (vorher 690 KB je Bild, ein voller Lauf 524 MB).
   - Offen: Ob der CI-Runner dieselben Hashes erzeugt, zeigt der nächste Lauf.
8. **Zufallstest** (umgesetzt 2026-10-22, `simulator/tests/test_monkey.c`, `tests/test_props.c`):
   - Tausende zufällige Berührungen, Kippbewegungen, Schütteln und Uhrzeiten über simulierte Wochen.
   - Geprüft wird: kein Absturz, kein dauerhaft „beschäftigtes“ Kuboli, kein wachsender Speicher, Menüs schließen.
   - Dazu Langzeittests des Spielkerns: Werte bleiben im Bereich, Stufen wachsen nur vorwärts.
   - Umgesetzt: 8 feste Zufallsfolgen mit je 400 Schritten und Zeitsprüngen bis 8 h, mit Board-Zeit. Nach jedem Schritt wird der Spielstand geprüft. Alle 25 Schritte kommt ein Kontrollpunkt: Bildschirm aus und an, Ruhe, Bild- und Kuboli-Prüfungen, Objektzahl und LVGL-Speicher. Im 32-Bit-Build stabil: 155 Objekte, ~30 KB.
   - Im Fehlerfall stehen die letzten 32 Schritte im Log, damit man den Fall nachstellen kann.
   - **Lagesensor wie am Board:** Der zuletzt eingestellte Wert wird dauerhaft mit 10 Hz gemeldet (`tilt_for()`), auch bei dunklem Bildschirm; seltener mit `sim_tilt_period()`. Vorher blieb Kuboli im Simulator zwischen „gekippt“ und „umgefallen“ stehen, weil keine Messwerte mehr kamen.
   - Fund: Die Restzeit des Eltern-Timers schaute oben hinter Sprechblasen hervor (wie der Sternezähler).
   - Spielkern (Host-Tests): 24 Läufe × 4000 zufällige Schritte mit Zeitsprüngen, auch rückwärts. Geprüft wird: Werte im Bereich, Stufe wächst nur vorwärts, nur freigeschaltete Themes, und jeder erreichte Zustand übersteht Speichern und Laden unverändert. Gegenprobe: eine zu strenge Ladeprüfung wird gefunden.
9. **Board-Selbsttest per USB:**
   - Ein Testprogramm spielt Berührungen und Lage über USB ein und prüft die Ereignisspur.
   - Für das zweite Gerät des Nutzers (das erste geht an ein Kind).
   - **Teil 1 umgesetzt (2026-11-01): Hardware-Prüfung.** Befehl `SELFTEST` im Entwickler-Build, `tools/selftest.py` auf dem PC. Geprüft werden die Startergebnisse von I²C, Display, Touch und Audio, Display-Übertragungen ohne Zeitüberschreitung, Lagesensor (Schwerkraft 850–1150 mg, Chiptemperatur), Uhr (läuft, hat ihre Zeit behalten, Jahr ab 2026), Akku (3300–4250 mV), Tasten (keine klemmt), PSRAM (8 MB), die sechs Partitionen und die TF-Karte (fehlt sie, „SKIP“). Die Bewertung liegt im hardware-unabhängigen Modul `selftest` mit Host-Tests an jeder Grenze; das Skript hat eigene Tests (`tools/tests/test-selftest.sh`). Am zweiten Gerät: alle bestanden. Der erste Lauf am Board fand einen Stapelüberlauf im USB-Task (die Prüfliste lag auf dem Stapel).
   - **Teil 2 umgesetzt (2026-11-01): Eingaben über USB.** Befehle im Entwickler-Build: `TAP x y`, `HOLD x y ms`, `DRAG x1 y1 x2 y2 ms` (ein Punkt alle 20 ms), `TILT x y z ms` (Lage in mg, ersetzt den Sensor so lange), `KEY n ms`, `SCREEN?` (Bildschirm, offene Ansicht `ui_view()`, Knöpfe sichtbar). Berührungen gehen über einen eigenen LVGL-Zeiger, denn der echte Touch liest nur auf den Interrupt des Controllers. Ihre Warteschlange gibt LVGL je Lesen ein Ereignis, damit ein kurzer Tap beim Zeichnen nicht verloren geht und schnelle Taps nicht zu einem langen Druck verschmelzen. `tools/selftest.py` spielt danach die Abläufe Aufwecken, Füttern, Kitzeln, Umfallen und Aufstehen durch und prüft die Ereignisspur. Jeder Ablauf beginnt wie bei einem Kind mit einer Taste und wartet, bis Kubolis Startansicht mit Knöpfen zu sehen ist; war etwas anderes offen, sagt der Bericht was. Am zweiten Gerät dreimal hintereinander alles bestanden.
     - Fund: Kuboli fiel am Board erst nach 1,7–3,6 s statt nach 1 s um. Die Eingabeschleife läuft mit ~40 statt 50 Hz, und ein Drittel bis die Hälfte der Lageproben ging verloren, weil das Zeichnen die Display-Sperre hielt; das Umfallen zählte aber Proben. Jetzt zählt die Zeit (`FALL_MS`, `FALL_HEAD_MS`, `STAND_MS`, `UPSIDE_MS`). Der Simulator kann die Proben seltener liefern (`sim_tilt_period()`); ein Test prüft die Zeiten mit 5 Proben je Sekunde.
   - **Teil 3 umgesetzt (2026-11-01): Bildrate und Zeichenzeit je Ablauf.** Im Entwickler-Build zählt `perf.c` an LVGLs Display-Ereignissen Bilder, Pixel, Zeit je Bild und die Zeit der Übergabe an das Panel (`PERF START`, `PERF?`). `tools/selftest.py` misst jeden Ablauf ab Kubolis Startansicht und zeigt Bildrate, Bildanteil, längstes Bild, Anteil der Zeit mit gehaltener Display-Sperre und ns je Pixel für Zeichnen und Übertragen. Ein Bild über 150 ms lässt den Ablauf scheitern (gemessen höchstens 101 ms; so lange warten Eingaben).
     - Gemessen am zweiten Gerät: 8–23 Bilder/s, Zeichnen 410–740 ns je Pixel, Übertragen ~150 ns, LVGL beschäftigt 56–86 % der Zeit. Die Schätzung im Simulator (250 ns je Pixel zusammen) war zu niedrig; jetzt 650 ns. Damit wirken weiterhin alle Gesten unter allen Störungen (Schritt 5); 62 Referenzbilder zeigen nur verschobene Animationsphasen.
   - **Erweitert (2026-11-01, Nutzer):** Abläufe „wash“ (Seife vom Knopf auf Kuboli, dann hin und her gerubbelt; neuer Befehl `RUB x0 y0 x y dx n ms`: vom Knopf zur Stelle, dort n Striche ±dx. Gerubbelt wird auf Mundhöhe, denn sind die Zähne fällig, liegt auf dem Knopf die Zahnbürste, und die will 3000 px am Mund) und „play“ (Ball-Knopf öffnet die Spielauswahl, das Kreuz schließt sie, danach wieder Kubolis Startansicht). Schläft Kuboli (Nachtruhe), meldet der Selbsttest alle Abläufe als SKIP mit Grund, denn Berührungen, Umfallen und Spiele bekommen dann absichtlich keine Antwort. I²C: Der Selbsttest scannt neu und nennt das Startergebnis nur. Nach einem Neustart in der Nacht schlief der Touch-Chip beim Start-Scan noch (Tiefschlaf nach 2 min Dunkelheit), das war ein Fehlalarm. Am Gerät nachgestellt und geprüft. Am Tag (2026-11-02) bestanden alle sieben Abläufe dreimal hintereinander. Dabei gefunden: Die USB-Befehlszeile ist auf 48 Zeichen begrenzt, der erste Wasch-Pfad war 150 lang (ein Skript-Test prüft jetzt jeden Befehl gegen die Grenze aus `usbcmd.c`); ein Schritt wartet bis 10 s, weil das Rubbeln 6 s dauert.
10. **Lokal zuerst** (umgesetzt 2026-10-22: `tools/test-all.sh`, `tools/push.sh`, `tools/ci-inputs.sh`):
    - `tools/test-all.sh` führt alle Prüfungen aus: Host-Tests, Fuzzing kurz, Simulator normal und mit Sanitizer, statische Analyse und Firmware-Build im gepinnten Container.
    - Bei Erfolg hängt das Skript an den Commit eine Git-Notiz mit einem Hash über die geprüften Eingaben je CI-Job.
    - Die CI überspringt Jobs, deren Eingaben-Hash lokal schon bestanden hat; fehlt die Notiz oder passt der Hash nicht, läuft der Job im Runner.
    - Schnelle Prüfungen (pre-commit, Secret-Scan) laufen immer. Ein Release baut immer im Runner.
    - Welche Dateien zu welchem Job gehören, steht nur in `tools/ci-inputs.sh` (CI und lokal). Die Pipeline selbst gehört zu jedem Job: Ändert sie sich, gilt kein altes lokales Ergebnis.
    - `tools/test-all.sh` verlangt einen sauberen Arbeitsbaum, damit das Ergebnis zum Commit gehört. Es führt die Jobs parallel aus, je mit eigenem Log. cppcheck läuft im gepinnten Ubuntu-26.04-Image wie auf dem Runner, Fuzzing im gepinnten Image von `tools/fuzz.sh`.
    - `tools/push.sh` pusht Commit und Notiz atomar und zeigt vorher, welche Jobs die CI überspringen wird.
    - Gesucht wird in den Notizen der letzten 30 Commits (seit 2026-10-22): Da der Hash genau die Dateien eines Jobs abdeckt, zählt auch das Ergebnis eines früheren Commits mit gleichem Inhalt, etwa nach einem reinen Doku-Commit.
    - Gleichwertigkeit geprüft: Der Simulator, mit gcc 15 auf Ubuntu 26.04 (wie der Runner) gebaut, ergibt dieselben 794 Bild-Hashes wie lokal mit gcc 13 auf Ubuntu 24.04.
11. **Abdeckung** (umgesetzt 2026-10-22, `tools/coverage.sh`): `gcov` über Simulator und Host-Tests zeigt Code, den kein Test erreicht; danach werden gezielt Tests geschrieben.
   - Die Testprozesse enden mit `_exit()`, deshalb schreiben sie ihre Zähler vorher selbst (`__gcov_dump`, Option `-DKUBOLI_SIM_COVERAGE=ON`).
   - Vorher hatte das Eltern-Menü 81 % Abdeckung. Ungetestet waren: Speichern (Uhr, Schaltjahr, Sommerzeit, Nachtruhe), Lautstärke, „Neues Kuboli“, PIN-Abbruch, PIN aus, Timer-Stopp, Admin-Aktionen. Dazu kamen: Start mit gespeichertem Spielstand, die Übergabe an die Speicherung, Kitzeln, die Löschtaste ⌫ im PIN-Feld, Flash-Fehler im Spielstand.
   - Jetzt: Oberfläche 97–99 %, Spielstand 100 %, Spielkern 99 %. Was übrig ist, sind Schutzabfragen (nicht initialisiert, Null-Zeiger, Zeiten vor 1970).
   - Hilfen für Menütests: `tap_text()` (tippt einen sichtbaren Knopf mit dieser Beschriftung echt an), `nth_shown()`, `set_roller()`, `SIM_TEST_BOOT` (Start mit gespeicherten Einstellungen und Spielstand wie nach einem Neustart).
   - Neue Prüfregel: Text in einem Knopf mit Rahmen hält mindestens 4 px Abstand zum Rahmen.
   - Funde:
     - Nach „Neues Kuboli“ stand noch die Sprechblase des alten Kuboli.
     - „z Z“ und die Denkblase wurden an der momentanen Körperposition ausgerichtet; bei einer Neuberechnung während des Wackelns lagen sie dauerhaft daneben.
     - „Abbrechen“ wurde vom Rahmen angeschnitten.
     - Der Hochheben-Zweig „im Kopfstand“ war unerreichbar und ist entfernt.
     - Das Eltern-Menü hielt den Bildschirm dauerhaft an; offen vergessen, kam ein Kind ohne PIN hinein. Es schließt jetzt nach 2 min ohne Berührung (Nutzer, 2026-10-22).

## Konsequenzen
- **Laufzeit:** Ein voller Simulator-Lauf dauert lokal etwa 1 s, mit Sanitizer etwa 3 s (16 Kerne).
- **Kosten in der Oberfläche:** zwei Markierungen (`ui_mark_free`, `ui_mark_overlay`, LVGL-Benutzerzustände ohne Stil) und der Trace-Rückruf, auf dem Board eine Logzeile je Ereignis.
- **Grenzen:**
  - Echtes Touch-Gefühl, Ton und Strom prüft nur das Board.
  - Der Simulator rechnet auf dem PC; Unterschiede im Timing des Boards (Last, Light Sleep) fängt erst der Board-Selbsttest.
