# Backlog: Erweiterungen und Ideen

Alle geplanten und vorgeschlagenen Erweiterungen mit Stand. Quelle sind die Gespräche mit dem Nutzer und seine lokale `IDEAS.md`, die nicht im Repo liegt (CLAUDE.md Regel 10). Der Phasenplan steht in [PROJEKT-PROMPT.md](PROJEKT-PROMPT.md), der aktuelle Stand in [STATUS.md](STATUS.md).

Stand: 2026-10-18 (IDEAS.md zuletzt gelesen: 2026-10-18, Änderungsstand 11:34).

## Erweiterungen von Phase 6 (vom Nutzer freigegeben)
| # | Erweiterung | Stand | Verweis |
|---|---|---|---|
| 1 | Automatische Sommer-/Winterzeit (MEZ/MESZ) | ✔ 2026-10-17 | `components/timeutil`, SoZV § 2 |
| 2 | Eltern-Menü: Datum, Uhrzeit, Sommerzeit, Nachtruhe | ✔ 2026-10-17 (Einstellungen bis Phase 7 nur im RAM) | `ui_parents.c` |
| 3 | Augen folgen der Neigung, Kuboli rutscht mit, Kopfstand-Reaktion | ✔ 2026-10-17 | `ui_input_tilt()` |
| 4 | Streicheln (Wischen, Herzchen) und Kitzeln (3 schnelle Tipps) | ✔ 2026-10-17 | Streicheln füllt Spaß höchstens bis 50 % ([ADR 0015](adr/0015-spielkern-modell.md)) |
| 5 | Eigenleben: umschauen, gähnen (abends, wenig Energie), hüpfen, zappeln; Begrüßung mit winkendem Arm beim Aufnehmen (nach ≥ 20 s Liegen und nur bei ausgeschaltetem Bildschirm, damit Kuboli beim Spielen nicht ständig grüßt; vom Nutzer so bestätigt) | ✔ 2026-10-17, Arm auf Idee des Nutzers | `idle_cb`, `ui_input_pickup()` |
| 6 | Sanftes Rufen nach Aufmerksamkeit: höchstens alle 2 h, nie nachts, ein leiser Ton (3/4 der eingestellten Lautstärke), Bildschirm bleibt aus, Begrüßung beim nächsten Einschalten | ✔ 2026-10-17 | `UI_SOUND_CALL` |
| 7 | Ausruhen nach zu viel Spielen: nach 4 × Spielen in 30 min lehnt Kuboli 45 min lang Spielen ab (Füttern, Waschen, Streicheln gehen weiter) | ✔ 2026-10-17, Idee des Nutzers | Spielkern `pet_play_resting()`, UI: Gähnen, Sprechblase „Ich muss mich ausruhen.“ mit durchgestrichenem Ball (für Kinder, die noch nicht lesen), müder absteigender Ton, Ball-Knopf blass ([ADR 0015](adr/0015-spielkern-modell.md)) |
| 8 | Füttern per Ziehen (Apfel zu Kuboli ziehen) | ✔ 2026-10-18: Apfel folgt dem Finger (1,75-fach vergrößert und über dem Finger, damit er sichtbar bleibt; Hinweis des Nutzers), der Knopf zeigt solange nur den leeren Ring, Kuboli reißt den Mund auf, frisst beim Loslassen über ihm; daneben fliegt der Apfel zurück; will Kuboli gerade nicht (satt, Nacht), schüttelt es den Kopf, sobald der Apfel über ihm ist, wie bei der Seife (Nutzer); Tippen füttert weiter | `feed_drag_cb()`, Szenen 05b/05c mit Prüfung im Simulator |
| 9 | Waschen durch Rubbeln (Schmutzflecken wegwischen, Seifenblasen) | ✔ 2026-10-18: Schmutzflecken erst, wenn Kuboli schmutzig wird (ab 70 % zart, deutlich ab 50 %, ab 10 % voll deckend); beim Rubbeln verblassen sie gleichmäßig über den ganzen Waschgang bis 100 %, damit jeder Strich sichtbar ist (beides Hinweise des Nutzers); Seife zu Kuboli ziehen und rubbeln: Blasen steigen auf, Flecken verblassen, Kuboli genießt mit geschlossenen Augen; 2000 px Wischweg waschen von 0 % auf 100 % (900 px fühlten sich zu schnell an, Nutzer), ganz sauber endet von selbst; beim Loslassen zählt das bisher Gerubbelte (Nutzer: Zwischenstand behalten, `pet_wash()`); Tippen wäscht weiter | `tool_drag_cb()`, `ui_kuboli_set_dirt()`, Szenen 05d–05f mit Prüfung |
| 10 | Schrift mit Umlauten (Latin-1) über die Asset-Pipeline | ✔ 2026-10-18 | Montserrat 14/24 mit Latin-1 und LVGL-Symbolen, `tools/assets/build_fonts.sh` ([ADR 0017](adr/0017-schrift-pipeline.md)) |
| 11 | Admin-Seite (5 × auf die Überschrift des Eltern-Menüs tippen): Info (Firmware, Akku, Speicher, Bedürfnisse, Stimmung), Bedürfnisse 25 % (alle sofort knapp, löst das sanfte Rufen direkt aus), +1 Stunde, +1 Tag Alter | ✔ 2026-10-17, Wunsch des Nutzers | **vor dem Release entscheiden**, ob die Werkzeuge bleiben |
| 12 | Begrüßung beim Aufnehmen repariert: Erkennung bleibt nach 20 s Ruhe scharf, bis eine klare Bewegung (> 150 mg) kommt | ✔ 2026-10-17 | `input_task` |
| 13 | Lautstärke im Eltern-Menü (0 = stumm bis 100, Zehnerschritte, Probeton), Standard 60 statt 90; Ruf-Ton immer bei 3/4 der Lautstärke | ✔ 2026-10-17, Wunsch des Nutzers | wird ab Phase 7 gespeichert |
| 14 | Eltern- und Admin-Menü halten den Bildschirm an | ✔ 2026-10-17, Wunsch des Nutzers | – |
| 29 | Eltern-Menü zuverlässig öffnen: 3 s auf die ganze Symbolleiste; die Balken schluckten den Druck (in LVGL standardmäßig anklickbar), und bei ausgeblendeten Knöpfen bekam die Einblend-Ebene den Druck | ✔ 2026-10-19, Hinweis des Nutzers | `hud_hold_cb()`, Prüfung im Simulator |
| 16 | Knappe Bedürfnisse einheitlich: Anzeige nutzt dieselbe Schwelle wie der Spielkern (vorher gerundete Prozent, Apfel blinkte bei 29,6 % nicht); Denkblase zeigt den Blitz zuletzt | ✔ 2026-10-17, Hinweis des Nutzers | `pet_need_low()`, `pet_need_to_show()` |
| 15 | Winken: eine erkennbare Hand am Arm (Fausthand mit Daumen und drei Fingerkuppen) | ✔ 2026-10-18 | `arm_up()` in `ui_kuboli.c` |
| 18 | Abwechslung beim Hochheben: andere Winkarten bzw. andere Begrüßungen (z. B. Hüpfen, Freudensprung, Herzchen), zufällig gewählt | ✔ 2026-10-18, Idee des Nutzers: rechts winken, links winken, mit beiden Armen jubeln, Freudensprung mit Herzchen; nie zweimal dieselbe hintereinander | `greet()` in `ui_kuboli.c`, Szenen 04f–04h |
| 19 | Begrüßung je nach Stimmung: zufrieden/fröhlich wie bisher (vier Varianten, fröhlicher Ton); bei knappem Bedürfnis langsames Winken links mit „Oh“-Gesicht, die Denkblase hüpft, Ruf-Ton; traurig nur ein müdes, halb gehobenes Winken mit traurigem Ton | ✔ 2026-10-18, Frage des Nutzers, Vorschlag freigegeben | `greet_react()`, Szenen 04i/04j |
| 28 | Timer (z. B. Tablet-Zeit): Eltern-Menü Seite 2 „Timer“, 5/10/15/20/30/45/60 min, Start bzw. Stopp mit Restzeit; oben Sanduhr mit Minuten (letzte Minute in Sekunden); bei Ablauf Bildschirm an, eigener Alarmton (auch in der Nachtruhe), Kuboli hält mit der rechten Hand einen Wecker neben dem Kopf hoch, staunt und hüpft, Sprechblase „Die Zeit ist um!“ bleibt stehen, Ruf alle 15 s wieder, bis jemand Kuboli antippt; dann Bestätigung „Timer aus!“ mit durchgestrichenem Wecker (Nutzer). Der Timer lebt nur im RAM (ein Neustart beendet ihn). Hintergrund-Takt bei dunklem Bildschirm nur bei laufendem Timer 5 s statt 30 s (Nutzer) | ✔ 2026-10-19, Idee und Entscheidungen des Nutzers | `timer_tick()` in `ui.c`, `UI_REACT_ALARM`, Symbole `alarm.svg`, `hourglass.svg`, Szenen 10g/10h, 12c |
| 27 | Geburtstag: am Schlüpftag selbst den ganzen Tag Partyhut (ohne Sprechblase, Nutzer); in den ersten 4 Wochen wöchentlich (Tag 7, 14, 21, 28; Nutzer), dann im ersten Jahr monatlich am Schlüpftag (fehlt der Tag: letzter Tag des Monats), danach jährlich; den ganzen Tag Partyhut (die Babylocke versteckt sich darunter), alle ~9 s Konfetti bei eingeschaltetem Bildschirm, beim ersten Einschalten des Tages Sprechblase mit Hut („Hurra! Heute bin ich 2 Wochen / 3 Monate alt!“, „Heute ist mein 1. Geburtstag!“), Hüpfer und fröhlicher Ton. Schlüpfzeit `hatch_utc` neu im Spielstand, bei älteren Spielständen aus dem Alter geschätzt und beim ersten Laden festgeschrieben (Fix: sonst wanderte die Schätzung beim Vorstellen der Uhr mit) | ✔ 2026-10-19, Idee und Entscheidungen des Nutzers | `birthday_tick()` in `ui.c`, `ui_kuboli_set_party()`, Symbol `partyhat.svg`, Szenen 07b–07d |
| 26 | Vor-Phase Geschenkpaket: Ein neues Kuboli (erster Start, „Neues Kuboli“) wartet in einem Paket, das immer wieder wackelt und den Deckel hebt („lasst mich raus!“); Antippen oder Hochheben: es wackelt ~2 s immer stärker, der Deckel fliegt weg, das Baby hüpft mit Herzchen heraus, winkt, sagt „Hallo, ich bin Kuboli!“ (Nutzer) und ist ~4 s allein zu sehen, erst dann erscheinen Leiste und Knöpfe (Nutzer). Im Paket vergeht für Kuboli keine Zeit (keine Bedürfnisse, kein Alter); Leiste und Knöpfe sind ausgeblendet. Bestehende Spielstände gelten als geschlüpft | ✔ 2026-10-19, Idee und Auswahl des Nutzers (Skizzen: Geschenkpaket, Lichtfunke, Bauklötzchen) | Spielkern `PET_ACTION_HATCH`, `unhatched`; `ui_kuboli_set_gift()`, `ui_kuboli_unwrap()`; Szenen 00a–00d |
| 25 | Umfallen (Fix 2026-10-19: Zurückdrehen vom Kopf löste die Kopfstand-Reaktion statt der Fall-Animation aus; die Babylocke wanderte bei jedem Neu-Layout, weil ihre Position aus noch nicht aktualisierten Koordinaten berechnet wurde): Steht Kuboli ~3 s auf einer Kante (links, rechts, Kopf; flach liegend zählt als aufrecht), plumpst es mit Kicherton um und sein Gesicht dreht sich in Vierteldrehungen auf den neuen Boden (Augen, Mund, Bäckchen, Glanz, Locke, Flecken); ~1 s aufrecht, und es steht wieder. Vorher gilt das bisherige Verhalten (Rutschen, Staunen auf dem Kopf). Umfallen animiert (Nutzer: „bessere Animation“): kurz zur neuen Kante kippen, dann Landung mit Squash & Stretch über Größe und Position, ohne Transform; Szenen 04n0/04n1. „Auf dem Kopf“ gilt aus Kubolis Sicht: von einer Seite direkt auf die andere gedreht, staunt es wie im Kopfstand (Nutzer). Nur das Gesicht wird umgelegt, keine echte Drehung (Speicher) | ✔ 2026-10-19, Idee des Nutzers | `place_part()`, `ui_kuboli_set_orient()`, Erkennung in `ui_input_tilt()`, Szenen 04m–04o |
| 24 | Akku kritisch: unter 10 % auf Akku schaltet sich der Bildschirm alle 10 min von selbst ein, Kuboli ruft leise, gähnt und sagt „Ich brauche ganz dringend Strom!“ (nie in der Nachtruhe); unter 20 % bleibt ein kleines rotes, pulsierendes Batteriesymbol oben stehen | ✔ 2026-10-19, Idee des Nutzers | `battery_critical()`, `battery_hud()` in `ui.c`, Szenen 10e/10f |
| 23 | Zähne putzen: fällig morgens und nach einer großen Mahlzeit; Seifen-Knopf und Denkblase zeigen die Zahnbürste; Tippen bittet „Putz mir die Zähne!“; Bürste am Mund hin und her schrubben (3000 px, 1,5-mal Waschen), Schaum, Grinsen, danach Strahlen; +20 % Sauberkeit; Fortschritt bleibt beim Loslassen | ✔ 2026-10-19, Entscheidungen des Nutzers | Spielkern `PET_ACTION_BRUSH`, `brush()` in `ui.c`, Symbol `toothbrush.svg`, Szenen 05k–05m |
| 22 | Füttern nach der Position des Apfels statt des Fingers: über Kuboli öffnet es den Mund, erreicht der Apfel den Mund (≤ 45 px), frisst es sofort, ohne Loslassen; Loslassen über Kuboli füttert weiter (nachsichtig für Kinder). Gilt auch für die Seife | ✔ 2026-10-19, Idee des Nutzers | `over_kuboli()`, `at_mouth()` in `ui.c`, Szenen 05b/05c, 05h/05i |
| 21 | Salto vor Freude als fünfte Begrüßung: Kuboli springt, das Gesicht rollt unten aus dem Körper und kommt oben wieder herein (Rolle vorwärts). Eine echte Drehung bräuchte einen Zwischenpuffer von ~185 KB, LVGL hat 64 KB | ✔ 2026-10-18, Idee des Nutzers | `salto()` in `ui_kuboli.c`, Szenen 04k/04l; Szenen 04f–04h legen die Variante jetzt fest (`ui_debug_next_greeting()`) |
| 20 | Baby sieht nach Baby aus (Kindchenschema): runderer Körper, größere und tiefer sitzende Augen, kleiner Mund, rosa Bäckchen, Haarlocke; Kind mit Bäckchen dazwischen, groß wie das Logo | ✔ 2026-10-18, Wunsch des Nutzers | `k_face[]` in `ui_kuboli.c`, Szenen 01/02/04; offener Mund beim Baby 1,5-fach (Nutzer: Mund beim Füttern kaum zu sehen), Szenen 05h/05i |
| 17 | Claude-Code-Hook, der `IDEAS.md` einblendet (`.claude/settings.json`, `tools/claude-hooks/`) | ✔ 2026-10-17, Wunsch des Nutzers | **vor dem Öffentlich-Stellen des Repos entfernen** (Nutzer) |

## Offen, Freigabe nötig (neu aus IDEAS.md, 2026-10-18)
| Idee | Notiz |
|---|---|
| Hunger zur Mittagszeit: Sättigung soll mittags höchstens noch etwa 50 % sein (Idee des Nutzers, 2026-10-19) | Geprüft mit der Wochensimulation (2026-10-19): Frühstück bis 99 % um 07:15, dann 12:00 52 %, 12:30 47 %, 13:15 39 %. Ist also schon so; Rückmeldung des Nutzers abwarten, ob es am Board anders wirkt (z. B. späteres Frühstück) |
| Umschreiben auf Rust? (Frage des Nutzers, 2026-10-19) | Einschätzung: nicht empfohlen. ESP-IDF in C ist entschieden ([ADR 0001](adr/0001-framework-esp-idf.md)); für den ESP32-S3 gibt es Rust (esp-rs: esp-idf-svc mit std oder esp-hal ohne std), aber keine ausgereifte LVGL-Anbindung, und Treiber für CO5300, CST9220, ES8311 und AXP2101 müssten neu entstehen oder über C-Bindings laufen. Das wäre ein Neuanfang von Phase 4–8 mit wenig Nutzen fürs Kind; die Sicherheitsziele (keine Speicherfehler im Parser) decken heute Tests, Sanitizer und Fuzzing ab. Denkbar wäre höchstens, einzelne Teile ohne Hardware (Spielkern, Spielstand-Parser) später in Rust zu prüfen; dann als eigene ADR |

## Nach Phase 7 (Spielstand nötig)
| Idee | Notiz |
|---|---|
| Schmutzig werden nachvollziehbar machen: heute sinkt Sauberkeit mit der Zeit und beim Essen (−1 % pro Apfel); Spielen könnte ebenfalls etwas schmutzig machen | Anmerkung des Nutzers zum Vorlesetext (2026-10-18); Balancing prüfen |
| Belohnungs-Sterne (z. B. ein Stern pro gut versorgtem Tag) | müssen Neustarts überleben |
| Themes für Kubolis Aussehen in einem Kinder-Menü, Wechsel nur eingeschränkt (z. B. mit Sternen freischalten, höchstens 1 × am Tag) | Idee des Nutzers |
| Hamster-Look | als Theme, nicht als Änderung des Grunddesigns (Logo ist ein Würfel) |
| Minispiel beim Spielen (z. B. Sterne fangen) | vom Nutzer zurückgestellt |

## Offene Frage: Urheber-Nachweis (Idee des Nutzers, 2026-10-18)
Eine nicht dokumentierte, nur für uns auflösbare Signatur im Code, die die Urheberschaft belegt, z. B. verschlüsselt oder als unauffälliger „Pseudo-Code“, den nur wir mit einer Chiffre entschlüsseln können (Nutzer, ergänzt 2026-10-18). Vor der Umsetzung als ADR klären:
- Ein geheimer Schlüssel darf nie ins Repo (CLAUDE.md Regel 7). Möglich wäre z. B. ein HMAC über Projektdaten mit einem Schlüssel außerhalb des Repos, oder signierte Commits/Tags und Releases.
- In einem öffentlichen Open-Source-Repo ist „versteckt“ nur bedingt möglich: Der Quelltext ist lesbar; nachweisbar ist vor allem, wer den Schlüssel besitzt.
- Rechtlich zählen vor allem Copyright-Hinweise, Lizenz und die Git-Historie.

## Zum Schluss: SBOM und Renovate (Wunsch des Nutzers, 2026-10-18)
Alle Abhängigkeiten in einer SBOM und alle von Renovate auf Updates überwacht. Bestandsaufnahme (Stand 2026-10-18):
| Abhängigkeit | SBOM | Renovate |
|---|---|---|
| ESP-IDF, Toolchain, IDF-Komponenten (LVGL, esp_lvgl_port, Treiber) | ✔ `esp-idf-sbom` → `firmware/build/kuboli.spdx` | ✘ kein Manager für `idf_component.yml` (eigener Datenquelle-Eintrag für die ESP Component Registry prüfen) |
| ESP-IDF-Image (`tools/idf-image.env`), `esp-idf-sbom` | – | ✔ eigene Regex-Manager |
| GitHub Actions, pre-commit-Hooks | – | ✔ |
| Schriften Montserrat/Font Awesome (in der Firmware) | ✘ | – (kommen mit LVGL) |
| Übernommener Waveshare-BSP-Code | ✘ | – |
| Node-Image in `tools/assets/build_fonts.sh` | – | ✘ |
| `lv_font_conv` (`tools/assets/fonts/package.json`) | – | vermutlich ✔ (npm), prüfen |
| Python-Pakete `tools/assets/requirements.txt` | – | vermutlich ✔ (pip_requirements), prüfen |
| LVGL-Archiv im Simulator (`simulator/CMakeLists.txt`, URL + SHA-256) | – | ✘, muss zur Firmware-Version passen |
| `pre-commit==3.6.2` in der CI, apt-Pakete der CI (ungepinnt) | – | ✘ |

## Dokumentation (Ideen des Nutzers, 2026-10-17)
| Idee | Notiz |
|---|---|
| Begleittext zum Vorlesen: Eltern stellen ihren Kindern Kuboli vor (wer es ist, was es kann, wie man es pflegt, Schlafen und Nachtruhe) | ✔ Entwurf 2026-10-18: [vorlesetext.md](vorlesetext.md), mit Hinweis „noch in Arbeit“; bei jeder Verhaltensänderung mitpflegen |
| README.md aufpeppen (Bilder aus dem Simulator, kurze Feature-Übersicht, Bedienung) | ✔ 2026-10-18: README und README.en mit 9 Simulator-Bildern (`docs/images/`, erzeugt mit `tools/assets/readme_shots.py SZENEN`), Funktionen, Bauen, Stand, Sicherheit; bei Änderungen der Oberfläche Bilder neu erzeugen |
| Demo zum Ausprobieren, sonst Screenshots in der README (Idee des Nutzers) | möglich: Simulator als WebAssembly (LVGL läuft mit Emscripten) im Browser; Aufwand prüfen, Screenshots als Rückfallebene |

## Spätere Phasen
| Idee | Phase | Notiz |
|---|---|---|
| ✔ 2026-10-18 (CPU 1–6 % statt ~36 %, [power.md](power.md)): Bei ausgeschaltetem Bildschirm nicht weiterzeichnen: LVGL rendert die Animationen (z. B. pulsierende Symbole knapper Bedürfnisse) weiter, gemessen 30 FPS bei ~36 % CPU mit Bildschirm aus (2026-10-18) | 8 | Rendering pausieren (z. B. LVGL-Timer/Refresh anhalten), Spielkern-Takt weiterlaufen lassen |
| ✔ 2026-10-18 Akku-Hinweis: Kuboli zeigt kindgerecht, dass es aufgeladen werden muss, und wann es wieder vom Strom darf | 8 | Idee des Nutzers (2026-10-18). Sprechblase mit gezeichneter Batterie: ≤ 20 % „Ich brauche Strom!“ (rot, beim Einschalten des Bildschirms, höchstens alle 30 min, Hysterese bis 25 %), Kabel ein „Danke, ich lade!“ mit Blitz, Laden fertig „Ich bin voll! Das Kabel darf ab.“; Einstecken und Laden-fertig schalten den Bildschirm ein (Laden fertig nicht während der Nachtruhe, dann beim nächsten Einschalten; Nutzer); Szenen 10b–10d |
| ✔ 2026-10-18 (Uhr über USB: `tools/set-clock.py`, Befehl `TIME`, [power.md](power.md)) Uhr automatisch stellen: ohne Netz (ADR 0007) gibt es keine Zeitquelle. Die Uhr geht nur verloren, wenn der Akku abgezogen oder ganz leer ist (RTC hängt an RTCLDO des AXP2101, [hardware.md](hardware.md)). Möglich: Uhr über USB vom PC stellen (kleines Host-Skript über die serielle Schnittstelle, kein Netzwerk) und der Akku-Hinweis, bevor der Akku leer ist | 8 | Frage des Nutzers (2026-10-18) |
| ✔ 2026-10-19 (4,1 V, siehe Akkupflege) Laden nur bis ca. 80 % (Akkuschutz) | 8 | AXP2101 REG 0x64 kann 4,0/4,1 V ([hardware.md](hardware.md)) |
| Akkupflege: Frage des Nutzers (2026-10-18), ob z. B. einmal im Monat auf 100 % geladen werden sollte. Für die Lebensdauer eines LiPo sind volle Zyklen nicht nötig: am schonendsten sind mittlere Ladestände (etwa 20–80 %), keine Tiefentladung, keine Wärme. Ein gelegentliches Volladen kann aber der Ladestandsanzeige (Fuel Gauge) helfen, sich neu abzugleichen. Möglicher Plan: Ladegrenze 80 % im Alltag, im Eltern-Menü „einmal voll laden“; Datenblatt geprüft (2026-10-18): Die Fuel Gauge lernt „automatisch“, ohne Angabe, ob sie volle Ladungen braucht ([hardware.md](hardware.md)) | 8 | Quelle (2026-10-18): Battery University, „How to Prolong Lithium-based Batteries“ (BU-808, Abschrift: https://www.elfa.nl/wp-content/uploads/2023/08/How-to-prolong-lithium-based-batteries.pdf): 4,20 V/Zelle etwa 300–500 Zyklen, 4,10 V etwa 600–1.000; je 70 mV weniger Ladespannung etwa 10 % weniger Kapazität; Wärme über 30 °C bei vollem Akku besonders schädlich; eine volle Ladung stellt die volle Kapazität wieder her. Schätzwerte, keine Herstellerangabe für diese Zelle. ✔ 2026-10-19 **Ladegrenze 4,1 V** (REG 0x64, ca. 14 % weniger Kapazität, etwa doppelte Lebensdauer), bei jedem Start gesetzt und geprüft; „einmal voll laden“ entfällt, weil nicht nötig |
| Eigene kindgerechte Klänge statt Pieptöne | 9 | Pegel ≤ −12 dBFS (ADR 0014) |
| „Good morning“ / „Good night“ per Mikrofon (englisch, weil einfacher), Mikrofon nur auf Tastendruck 5–10 s | 13 | wirkt wie der Mond-Knopf (Schlafregel ADR 0015) |
| Antwort mit kindlicher Stimme („Gute Nacht“ müde, „Guten Morgen“ fröhlich) | 9/13 | Stimme braucht saubere Quelle (eigene Aufnahme oder lizenziertes lokales TTS) |
| Englische Variante (Texte umschaltbar, Schrift mit den nötigen Zeichen) | später | Idee des Nutzers (2026-10-18); Texte dafür an einer Stelle sammeln, Schrift-Pipeline ([ADR 0017](adr/0017-schrift-pipeline.md)) kann weitere Zeichen erzeugen |
| Zwei Kuboli über ein gemeinsames WLAN verbinden | 10 (entfällt vorerst) | widerspricht ADR 0007 (kein Netzwerk), bräuchte eigene Entscheidung |

## Erledigte Ideen
| Idee | Stand |
|---|---|
| Mampfen animieren: Kauen beim Füttern (Mund auf und zu, ein paar Krümel) | ✔ 2026-10-18: dreimal kauen, vier apfelrote Krümel fallen; `chew()` in `ui_kuboli.c`, Szenen 05i/05j |
| Spielstand komplett zurücksetzen (neues Kuboli), mit Sicherheitsabfrage | ✔ 2026-10-18 mit Phase 7: Eltern-Menü Seite 2 „Neues Kuboli …“, Einstellungen bleiben ([ADR 0018](adr/0018-spielstand-format.md)) |
| Nachts stärker sinkende Bedürfnisse (Issue des Nutzers: morgens etwa 50 % weniger satt, etwas schmutziger) | ✔ 2026-10-18: nachts Sättigung −4,2 %/h, Sauberkeit −2 %/h, dazu ein Apfel +25 % statt +50 % (eine Mahlzeit braucht meist 2–3 Äpfel; Nutzer: +65 % machte schon nach zwei Äpfeln satt), damit die normale Woche stabil bleibt ([ADR 0015](adr/0015-spielkern-modell.md), [balancing.md](balancing.md)) |
| Freuen beim Hochheben, obwohl Bedürfnisse knapp sind? | ✔ als #19 (Begrüßung je nach Stimmung) |
| Bei zu starkem Schütteln kurz verwirrt | ✔ Phase 5/6 (`PET_ACTION_SHAKE_HARD`, Schwelle 3000 mg vorläufig) |
