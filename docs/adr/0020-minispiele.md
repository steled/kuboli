# ADR 0020: Minispiele hinter dem Ball-Knopf

Status: akzeptiert (2026-10-22), Umsetzung Spiel für Spiel; Verstecken umgesetzt (2026-10-22)

## Kontext
Der Nutzer (IDEAS.md, 2026-10-21): „Spielen erweitern, nicht nur den Ball antippen.“ Bisher löste ein Tipp auf den Ball-Knopf sofort „Spielen“ aus (Spaß +40 %). Vorgaben aus früheren Entscheidungen:
- Spielpausen nach mehreren Runden, damit Kinder nicht zu lange vor Kuboli sitzen ([ADR 0015](0015-spielkern-modell.md)).
- Bedienung ohne Lesen ([ADR 0004](0004-zielgruppe-kinder.md)).
- Tests haben Vorrang, Testfälle stehen vor dem Code ([ADR 0019](0019-teststrategie.md)).

Entwurf mit Skizzen: Artifact „Kubolis Spielecke“ (2026-10-22).

## Entscheidung (Nutzer, 2026-10-22)
- **Drei Spiele**, in dieser Reihenfolge umgesetzt und je einzeln am Board ausprobiert:
  1. **Verstecken:** Kuboli versteckt sich hinter einem von drei Büschen. Ab Runde 3 tauschen zwei Büsche den Platz, in Runde 5 zweimal. 5 Runden. Daneben getippt ist kein Fehler: Kuboli schaut aus dem richtigen Busch.
  2. **Ball werfen:** Ball wegschnippen, er prallt an den Rändern ab, Kuboli fängt und bringt ihn. 5 Würfe.
  3. **Herzen fangen:** Herzen statt Sterne, damit nichts mit den Belohnungs-Sternen verwechselt wird. 30 s. Kuboli rutscht beim Kippen und folgt zugleich dem Finger.
- **Auswahl:** Der Ball-Knopf öffnet die Auswahl mit großen Bild-Kacheln ohne Text, ✕ schließt.
- **Wenn „Spielen“ gerade nicht geht** (Nachtruhe, Nickerchen, zu müde, Spielpause), öffnet sich keine Auswahl. Kuboli sagt es wie bisher.
- **Belohnung:**
  - Ein beendetes Spiel zählt einmal „Spielen“, mit denselben Werten und derselben Spielpause wie bisher.
  - Abgebrochen (✕, Bildschirm aus, Weckton, kritischer Akku) zählt es nur, wenn schon eine Runde gespielt war.
- **Logik und Oberfläche getrennt:**
  - Die Spielregeln liegen hardwareunabhängig in `components/minigame` und sind mit Host-Tests geprüft, mit festen Zufallszahlen.
  - Die Oberfläche (`ui_games.c`) zeichnet nur, mit einem eigenen kleinen Kuboli (`ui_kuboli_preview`, gleiche Stufe und gleiches Theme). Das Haupt-Kuboli bleibt unberührt.
- Die Objekte eines Spiels entstehen beim Start und werden beim Ende vollständig gelöscht.

## Testplan (vor dem Code)
- **Host:**
  - Verstecken: Kuboli wird durch jeden Tausch richtig verfolgt, Tauschzahl je Runde, Treffer und Daneben, Ende nach 5 Runden.
  - Ball werfen: bleibt im Bild und kommt zur Ruhe.
  - Herzen fangen: Herzen fallen nur sichtbar, Fangen wird richtig erkannt.
- **Simulator:**
  - Jedes Spiel einmal ganz mit echten Gesten.
  - Unterbrechungen: Bildschirm aus, Weckton, kritischer Akku, ✕, Hochheben.
  - „Nicht jetzt“ (Nachtruhe, Nickerchen, müde, Spielpause) und die Spielpause nach 4 Spielen (Wochenende 6).
  - Jedes Spiel × Stufe × Theme mit den automatischen Bildprüfungen.
  - Speicher im 32-Bit-Build: Spitze unter 80 KB, danach so viele Objekte wie vorher.
  - Board-Zeit: gezeichnete Fläche je Bild im Schnitt unter einem Viertel des Bildschirms.
  - Der Zufallstest spielt mit.
- **Board:** Nach jedem Spiel ein kurzer Rundgang; der Board-Selbsttest folgt mit dem zweiten Gerät.

## Umsetzung Verstecken (2026-10-22)
- **Logik:** `components/minigame/hide.c` mit Host-Tests (`tests/test_games.c`): Rundenplan, Verfolgung durch jeden Tausch, Treffer und Daneben, Verteilung über die drei Büsche. Die Tests fanden einen schiefen Zufall: Bei nahen Startwerten wählte Kuboli zu oft denselben Busch; der Startwert wird jetzt gemischt.
- **Oberfläche:** `ui_games.c`, Büsche aus Kreisen und eine kleine Figur (`ui_kuboli_preview`, 64 px).
  - Ein Tipp zählt erst, wenn Kuboli versteckt ist und alle Tausche gezeigt sind.
  - Hinweis nach 10 s ohne Tipp.
  - Ohne Partyhut: Er würde über den Busch ragen und das Versteck verraten.
- **Nicht jetzt:** Klingelt der Eltern-Timer, öffnet der Ball keine Spiele, Kuboli zeigt den Wecker erneut.
- **Simulator-Tests** (`simulator/tests/test_hide.c`):
  - ganzes Spiel mit echten Tipps,
  - alles daneben,
  - Pixelvergleich „Kuboli unsichtbar“ (Bild mit und ohne Kuboli identisch, in allen Stufen und Themes),
  - Unterbrechungen: ✕, Bildschirm aus, Weckton, kritischer Akku,
  - Hochheben und Kippen im Spiel,
  - Nachtruhe, Nickerchen, müde, Spielpause nach 4 Spielen,
  - Hinweis,
  - Speicher und Zeichnen,
  - der Zufallstest spielt mit.
- **Messwerte:** im 32-Bit-Build höchstens 35,8 KB LVGL-Speicher im Spiel, 9,8 % des Bildschirms je Bild neu gezeichnet.
- **Gegenproben:** Tipp vor dem Verstecken, kein Hinweis, kein Tausch in der Logik.

## Konsequenzen
- **Neu:** ein Bedienschritt (die Auswahl) vor dem Spielen. Ein schnelles „Spielen“ auf einen Tipp gibt es nicht mehr.
- **Speicher:** Spiele kosten LVGL-Speicher nur, solange sie laufen. Gemessen wird im 32-Bit-Test.
