# ADR 0016: UI-Architektur, Figur und Simulator

Status: akzeptiert (2026-10-17)

## Kontext
Phase 6 verlangt:
- Entwicklung zuerst im PC-Simulator
- eine reproduzierbare Bild-Pipeline (`assets/` → `tools/` → C-Arrays)
- AMOLED-Regeln: dunkler Hintergrund, kein Einbrennen, Bildschirm-Aus, Nachtmodus
- große Touch-Flächen und Bedienung ohne Lesen
- Schnittstellen für Bildschirm-Aus und Wecken, damit Phase 8 (Energie) ohne Nacharbeit anschließt

Randbedingungen:
- Display 480 × 480 mit abgerundeten Ecken (Radius > 20 px, [hardware.md](../hardware.md))
- LVGL 9.5 ([ADR 0012](0012-lvgl-v9.md))
- Spielkern `pet_core` ([ADR 0015](0015-spielkern-modell.md))

Vom Nutzer am 2026-10-17 entschieden:
- **Figur aus Formen, live animiert.** Kuboli wird wie das Logo (`branding/kuboli-symbol.svg`) aus LVGL-Objekten aufgebaut: abgerundeter Würfel mit Verlauf, Glanzlicht, Augen, Mund. Blinzeln, Atmen, Ausdrücke und Größe je Lebensphase sind Animationen, keine Bildfolgen.
- **Hauptbildschirm mit Knopfleiste unten:** vier runde Knöpfe (Füttern, Spielen, Waschen, Schlafen), 88 px groß, außerhalb der Ecken. Jeder Knopf trägt die Farbe des Bedürfnisses, das er füllt. Der Mond ist deshalb gelb wie der Blitz, denn Schlafen lädt Energie (Nutzer, 2026-10-17).
- **Bedürfnisse doppelt angezeigt:**
  - oben vier Symbole mit Füllstand (Apfel, Blitz, Stern, Tropfen), unter 30 % pulsieren sie sanft
  - zusätzlich zeigt Kuboli ein knappes Bedürfnis mit dem Gesicht und einer Denkblase mit dem Symbol

## Optionen (Technik)
- UI direkt gegen die Board-Treiber schreiben
- **UI als eigene Komponente `ui` mit schmaler Plattform-Schnittstelle**, die auf dem Board und im Simulator gleich läuft

## Entscheidung
- **`components/ui`** enthält Screens, Figur und Animationen. Die Komponente hängt nur von LVGL und `pet_core` ab, nicht von ESP-IDF.
  - Die Plattform übergibt eine Struktur `ui_platform_t` mit Rückrufen: Helligkeit setzen, Display ein/aus, aktuelle UTC-Zeit, Ton abspielen. Ergänzung 2026-10-21: optional `trace` meldet Oberflächen-Ereignisse als Textzeile („pin wrong 2“); auf dem Board stehen sie in der seriellen Ausgabe (später Board-Selbsttest), im Simulator prüfen die Szenen sie.
  - Board und Simulator implementieren diese Rückrufe jeweils selbst.
  - Texte für das Kind (Sprechblase, z. B. „Ich muss mich ausruhen.“) kommen nie allein: Ein Symbol (z. B. der durchgestrichene Ball), Kubolis Gesicht und ein Ton tragen dieselbe Botschaft, damit Kinder, die noch nicht lesen, sie verstehen (Nutzer, 2026-10-17).
  - Bildschirm-Aus und Wecken laufen über `ui_set_screen_on()` und einen Inaktivitäts-Timer in `ui`. Phase 8 setzt hier an, zum Beispiel mit Light-Sleep.
- **Simulator** in `simulator/`:
  - CMake-Projekt für den Host mit LVGL 9.5.0 aus dem Git-Tag `v9.5.0`, festgelegt auf den Commit-Hash.
  - Zwei Modi: ein **SDL-Fenster** für die Entwicklung und ein **kopfloser Modus**, der festgelegte Szenen als Bilddateien rendert. Letzterer liefert reproduzierbare Screenshots, auch in der CI. Ein virtueller Finger spielt dort auch Gesten nach (z. B. Apfel zu Kuboli ziehen); die Szenen prüfen das Ergebnis im Spielkern und schlagen in der CI fehl, wenn es nicht stimmt.
- **Bild-Pipeline** für Symbole:
  - SVG in `assets/icons/` wird mit `tools/assets/build_icons.py` gerendert, in einer venv mit festgelegten Versionen von `cairosvg`, `pypng` und `lz4`.
  - LVGLs eigener Konverter `scripts/LVGLImage.py` aus LVGL 9.5.0 macht daraus C-Arrays in `components/ui/assets/`.
  - Die erzeugten Dateien werden eingecheckt, damit der Firmware-Build die Pipeline nicht braucht. Die CI erzeugt sie neu und prüft, dass nichts abweicht.
- **AMOLED-Regeln:**
  - Hintergrund schwarz.
  - Der Bildschirm geht nach 30 s ohne Berührung aus, **während Kuboli schläft nach 10 s** (Nutzer, 2026-10-17).
  - Wecken: Ist Kuboli wach, wecken Berührung, Schütteln oder eine Taste. **Schläft Kuboli (Nacht oder Mittagsschlaf), weckt nur eine Taste** (Nutzer, 2026-10-17). Die weckende Berührung löst nie eine Aktion aus.
  - **Bedienelemente blenden aus** (Nutzer, 2026-10-17): Nach 8 s ohne Berührung blenden Knöpfe und Füllbalken aus, nur Kuboli bleibt. Ein knappes Bedürfnis bleibt als pulsierendes Symbol stehen. Ein Tipp blendet sie wieder ein, ohne Aktion.
  - Statische helle Flächen werden vermieden: Kuboli atmet und bewegt sich leicht, die Knöpfe sind dunkel mit farbigem Rand.
  - Nachtmodus während der Nachtruhe: Helligkeit 20 %, Kuboli schläft.
- **Themes und Kinder-Menü** (Nutzer, 2026-10-19): Ein Theme tauscht nur die Farben des Körpers oder setzt Teile dazu, die wie das Gesicht aus LVGL-Formen bestehen (runde Ohren, Hamsterbacken, Zähnchen, Nase, Schnurrhaare, Schlappohren, Zunge). Spitze Ohren zeichnet ein eigener Rückruf als Dreiecke (`lv_draw_triangle`), damit alle Ohren beim Umfallen mit dem Gesicht drehen, ohne Transformation (die bräuchte eine Ebene, mehr als LVGLs 64-KB-Heap). Das Kinder-Menü (`ui_kids.c`) öffnet sich über den Sterne-Zähler oben in der Mitte; Batterie und Sanduhr stehen links und rechts daneben. Es zeigt jedes Theme als kleines Standbild (`ui_kuboli_preview()`), gesperrte unter einem dunklen Schleier mit Preis. Ein verdienter Stern wartet groß über Kuboli auf einer eigenen Ebene über der Einblende-Ebene, damit schon der erste Tipp zählt. Speicher: Das offene Menü belegt im Simulator (64 Bit) etwa 26 KB zusätzlich auf dem LVGL-Heap. Am Board lief der 64-KB-Heap beim ersten Test voll: abgerundet beschnittene Kacheln (`clip_corner`) brauchen je eine eigene Zwischenebene, LVGL wartete endlos auf Speicher und der Watchdog startete neu. Seitdem keine `clip_corner`-Kacheln mehr und LVGL-Heap 96 KB (`sdkconfig.defaults`, kostet 32 KB von rund 190 KB freiem internem RAM); die Admin-Seite zeigt Belegung und Spitze.
- **Eltern-Menü** hinter einem Langdruck von 3 s ([ADR 0004](0004-zielgruppe-kinder.md)). Umsetzung in Phase 6 nur als Platzhalter, Inhalte folgen später (Uhrzeit, UTC-Offset, Nachtruhe).

**Nachtrag 2026-10-24 (Nachtlicht):** Die Plattform hat einen optionalen Rückruf `set_still(ctx, still)`. Die UI meldet damit ein stehendes Bild bei leuchtendem Panel. Die Firmware behandelt das wie den dunklen Bildschirm (LVGL pausiert, Chip darf schlafen), der Simulator ebenso. Während des stehenden Bildes liest LVGL keine Touches; Eingaben kommen nur über die Tasten. Der Hintergrund-Takt ruft `ui_background_tick()` weiter auf.

## Konsequenzen
- Neue Host-Abhängigkeiten auf dem Entwicklungsrechner und in der CI: `cmake`, `ninja-build`, `libsdl2-dev`, `libcairo2`.
- Die Figur kostet kaum Flash. Die Symbole kosten einige KB je Größe.
- Die Bildwiederholrate wird auf dem Board gemessen (LVGL-Performance-Monitor) und berichtet.
- `ui` darf keine IDF-Header einbinden. Das stellt der Simulator-Build sicher.
