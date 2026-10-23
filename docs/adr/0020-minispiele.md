# ADR 0020: Minispiele hinter dem Ball-Knopf

Status: akzeptiert (2026-10-22), Umsetzung Spiel für Spiel; alle drei Spiele umgesetzt (2026-10-22)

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
  3. **Herzen fangen:** Herzen statt Sterne, damit nichts mit den Belohnungs-Sternen verwechselt wird. 30 s. Kuboli rutscht beim Kippen und folgt zugleich dem Finger (seit 2026-10-23: Wischen irgendwo, siehe unten).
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

## Umsetzung Ball werfen (2026-10-22)
- **Logik:** `components/minigame/ball.c`, Festkomma in 1/16 px, intern Schritte von höchstens 10 ms.
  - Spielfeld zwischen Punkteanzeige und ✕.
  - Abprallen mit 80 % Schwung, Reibung, Kuboli läuft hinterher (280 px/s) und fängt den Ball, sobald er langsam ist.
  - Höchstgeschwindigkeit begrenzt. Ein Tipp ohne Bewegung ist kein Wurf.
  - Nach 15 s ohne Wurf schubst Kuboli den Ball selbst an. Das ist nur ein Hinweis („komm, spiel!“): Kuboli holt ihn zurück, aber es gibt keinen Punkt (Nutzer nach dem Board-Test, 2026-10-22).
  - Ablauf ohne Sprünge (Nutzer, 2026-10-23: „sieht unsauber aus“):
    - Kuboli wartet links neben dem Ball (64 px), geht bis zur Berührung (60 px) und schubst ihn von sich weg (350 px/s, etwas zufällig nach oben oder unten).
    - Den eigenen Schubs lässt er ausrollen, erst dann holt er ihn.
    - Kuboli läuft nie in den Ball hinein: Er läuft auf Berührungsabstand und weicht zurück, wenn der Ball auf ihn zurollt.
    - Gefangen wird frühestens 0,4 s nach Wurf oder Schubs.
    - Der gefangene Ball gleitet an Kubolis Seite (500 px/s); daheim sind beide genau an ihrem Platz.
    - Der Hüpfer landet weich statt auf null zu springen.
  - Host-Tests: fünf Würfe in alle Richtungen bei 50 Startwerten, Ball bleibt im Feld, jeder Wurf wird einmal gefangen und in 12 s zurückgebracht, Abprallen (Gegenprobe: Ball klebt am Rand), große Zeitschritte, Anschubsen.
  - Dazu: keine Sprünge je 20 ms, Schubs erst an der Berührung und von Kuboli weg, Mindestabstand beim Hinterherlaufen, Ausrollen vor dem Holen. Gegenproben: Ball springt zu Kuboli, Schubs aus der Ferne, Schubs zu Kuboli hin, Kuboli läuft zur Ballmitte, sofortiges Fangen.
- **Oberfläche:** Der Ball folgt dem Finger, die Wurfgeschwindigkeit ergibt sich aus den letzten 100 ms der Bewegung, Kuboli hüpft beim Laufen. Ein Bildtakt von 20 ms treibt die Logik; Pausen über 100 ms (dunkler Bildschirm) zählen nicht als Flugzeit.
- **Simulator-Tests** (`simulator/tests/test_ball.c`):
  - ganzes Spiel mit echten Wischbewegungen,
  - Tippen ohne Wurf, Anschubsen,
  - jedes Bild (20 ms) über drei Würfe und einen Schubs: kein Sprung von Ball oder Kuboli, kein Sprung im Stand (Gegenproben: Hüpfer springt auf null, Ball springt zu Kuboli),
  - harte Würfe in alle Ecken in allen Stufen und allen 7 Themes mit Bildprüfung im Flug,
  - Abbruch im Flug, Bildschirm aus mit dem Ball in der Hand, Weckton,
  - Speicher und Zeichnen,
  - der Zufallstest wirft mit.
- **Messwerte:** höchstens 35,0 KB LVGL-Speicher im 32-Bit-Build, 7,4 % des Bildschirms je Bild neu gezeichnet.
- **Simulator:** Der virtuelle Finger bleibt wie beim echten Touchpanel im Bildschirm; ein Wisch über den Rand hinaus ergab LVGL-Warnungen.

## Umsetzung Herzen fangen (2026-10-22)
- **Logik:** `components/minigame/catch.c`.
  - 30 s, alle 2,5 s ein Herz (etwa 12), nach 10 und 20 s schneller.
  - Kuboli folgte dem Finger (500 px/s), seit 2026-10-23 dem Wischen (siehe unten); ohne Finger rutscht er mit der Neigung (bis 450 px/s, kleine Neigung unter 120 mg zählt nicht).
  - Fangbreite 44 px um Kubolis Mitte, seit 2026-10-23 72 px beim doppelt so großen Kuboli.
  - Host-Tests: perfekter Spieler fängt alle, Leerlauf, Kippen bis an die Ränder, Finger vor Neigung, Fangbreite (Gegenprobe: zu enge Breite).
- **Oberfläche:** Herz-Zähler und schrumpfender Zeitbalken oben. Finger überall auf dem Feld.
  - Während eines Spiels geht die Neigung nur ans Spiel: Das große Kuboli fällt nicht um.
  - Kippen hält den Bildschirm an, solange es Kuboli wirklich bewegt. Liegt das Gerät auf der Seite und Kuboli klebt am Rand, geht der Bildschirm wie sonst aus (Fund des Zufallstests).
  - Gezählt wird das Spiel ab einem gefangenen Herz oder 10 s Spielzeit.
- **Simulator-Tests** (`simulator/tests/test_catch.c`):
  - mit dem Finger 12 von 12,
  - nur mit Kippen 12 von 12, der Bildschirm bleibt an, das große Kuboli fällt nicht um,
  - Leerlauf, früher Abbruch,
  - alle Stufen und alle 7 Themes,
  - Weckton, kritischer Akku, Speicher.
- **Messwerte:** höchstens 36,4 KB LVGL-Speicher im 32-Bit-Build, 2,9 % des Bildschirms je Bild neu gezeichnet.

## Nach dem Board-Test (2026-10-23)
- **Anschubsen:** „Sieht sauberer aus, aber eher als ob er den Ball vor sich her schiebt.“
  - Jetzt ein kurzer Tipp mit 600 px/s: Kuboli bleibt stehen und schaut dem Ball nach. Erst wenn der Ball liegt, holt er ihn.
  - Rollt der Ball auf ihn zurück, weicht er aus.
  - Tests:
    - Kuboli rührt sich nicht, solange der Ball fern ist.
    - Der Ball rollt mindestens 150 px weit und kommt mindestens 120 px von Kuboli weg.
    - Ausweichen bei einem zurückrollenden Ball.
  - Gegenproben: Mitlaufen beim eigenen Schubs, kein Ausweichen.
- **Vergessenes Spiel:** „Springt scheinbar auf den Hauptschirm zurück und geht dann aus.“
  - Jetzt geht zuerst der Bildschirm aus; das schließt das Spiel wie bisher beim Ausschalten.
  - Test: Zu keinem Zeitpunkt ist der Hauptschirm bei eingeschaltetem Bildschirm zu sehen.
- **Herzen fangen:** „Kuboli könnte etwas kleiner sein, sein Gesicht sieht etwas tot aus, die Augen sind komplett schwarz.“
  - Größe und Fang:
    - Körper 112 px.
    - Mitte bei y 312.
    - Fangbreite 64 px.
  - Der Spiel-Kuboli (`ui_kuboli_preview`, auch im Kinder-Menü) hat jetzt wie der große einen weißen Glanzpunkt in jedem Auge und den Lichtschimmer oben auf dem Körper.
  - Test: weiße Glanzpunkte in beiden Augen, in allen Stufen und Themes bei Ball werfen und Herzen fangen.
  - Von der Seite soll man ein Herz „noch etwas länger fangen können, statt dass es zu früh durchfällt“ (Nutzer).
    - Gefangen wird, solange die Herzmitte zwischen Kopf und Unterkante des Körpers ist (vorher nur bis zur Körpermitte).
    - Verpasste Herzen fallen hinter Kuboli vorbei, nicht durch ihn hindurch.
    - Test: Seitlich wird ein Herz am Kopf und kurz vor der Unterkante gefangen, darunter nicht mehr.
    - Gegenproben: Fenster nur auf Kopfhöhe, Fenster zu lang.
  - Messwerte: 36,8 KB LVGL-Speicher im 32-Bit-Build, 8,9 % des Bildschirms je Bild.

## Herzen fangen: größer und Wischen überall (2026-10-23)
- **Nutzer:** „Kuboli ist zu klein, er wird durch den Finger komplett verdeckt, auch bei einem Kind.“ Gewählt: „Größer + Wischen überall“.
- **Größe:** Kuboli ist in diesem Spiel doppelt so groß (Körper 128 px statt 64).
  - Seine Mitte bleibt zwischen x 96 und 384, damit die ganze Figur mit Ohren im Bild bleibt. Herzen fallen weiter zwischen x 54 und 426, alle bleiben erreichbar.
  - Kubolis Mitte liegt bei y 304. Der Körper endet über dem ✕.
  - Gefangen wird ein Herz, wenn es den Kopf erreicht; die Fangbreite ist 72 px um die Mitte (halber Körper plus etwas Herz).
- **Steuerung:**
  - Ein Wisch irgendwo auf dem Bildschirm bewegt Kuboli um dieselbe Strecke zur Seite, auch ein Wisch auf Kuboli selbst. Mitlaufen geht bis 1200 px/s, also ohne Sprung.
  - Am Rand verfällt der Rest des Wischs, damit Kuboli beim Zurückwischen sofort mitkommt.
  - Ein Tipp ohne Wisch schickt Kuboli dorthin (500 px/s). Eine neue Berührung hält ihn an.
  - Solange ein Finger liegt, wartet die Neigung.
- **✕:** Ein Wisch, der auf ✕ beginnt, bewegt Kuboli und beendet das Spiel nicht. Das gilt für alle Spiele: Nur ein Tipp (unter 16 px Bewegung) schließt.
- **Tests:**
  - Host:
    - Wisch in Teilen, ohne Sprung.
    - Rand ohne Rest.
    - Tippen und Anhalten.
    - Finger vor Neigung, auch ohne Bewegung.
    - Fangen genau am Kopf.
    - Erreichbarkeit und Platz am Bildschirm.
    - Fangbreite.
    - Perfekter Spieler mit Wischen.
  - Gegenproben:
    - Sprung beim Wischen.
    - Rest am Rand bleibt.
    - Neigung trotz Finger.
    - Tippen nicht angehalten.
    - Fanglinie zu tief oder zu hoch.
  - Simulator:
    - Wischen oberhalb von Kuboli, 12 von 12.
    - Größe und Abstand zu ✕.
    - Tippen.
    - Wisch vom ✕: Kuboli läuft schon während des Wischens mit, das Spiel bleibt offen.
    - Kurzes Rutschen auf ✕ schließt nicht, ein Tipp schließt.
    - Alle Stufen und Themes an beiden Rändern.
  - Gegenproben (Simulator): ✕ schließt nach einem Wisch, Wisch vom ✕ nicht weitergegeben, Tippen ohne Wirkung.
- **Messwerte:** 12 von 12 per Wischen und per Kippen; 36,4 KB LVGL-Speicher im 32-Bit-Build (unverändert); 10,6 % des Bildschirms je Bild neu gezeichnet (vorher 2,9 %, Grenze 25 %).

## Bildschirm im Spiel (2026-10-23)
- Nutzer (2026-10-22): „Während des Spielens sollte der Bildschirm nicht ausgehen.“
- **Regel:**
  - Solange ein Spiel läuft, gilt die Abschaltung nach 30 s nicht. Das gilt auch ohne Berührung, z. B. wenn Kuboli den Ball anschubst oder Herzen fallen.
  - Ein vergessenes Spiel endet nach 2 min ohne Eingabe (`UI_GAME_IDLE_MS`) wie mit ✕: Es zählt, wenn eine Runde gespielt war. Danach geht der Bildschirm aus, wie beim Eltern-Menü.
  - Die Spielauswahl allein ist kein Spiel: Dort geht der Bildschirm wie sonst nach 30 s aus.
  - Herzen fangen dauert nur 30 s und endet von selbst.
- **Nachtruhe während eines Spiels:**
  - Das Spiel wird nicht abgebrochen.
  - Endet es in der Nachtruhe, schüttelt Kuboli nicht den Kopf (vorher: „Nein“ nach einem gespielten Spiel). Es ist dann einfach Nacht; Spaß wird nachts nicht gutgeschrieben.
- **Tests** (`simulator/tests/test_game_screen.c`):
  - Verstecken und Ball werfen bleiben ohne Berührung an.
  - Eine Berührung startet die 2 min neu.
  - Vergessen endet das Spiel, gezählt, Bildschirm aus, Kuboli zurück, keine Objekte übrig.
  - Ganz ungespielt endet es ohne Zählung.
  - Herzen fangen läuft die vollen 30 s.
  - Die Auswahl geht nach 30 s aus.
  - Ein Spiel läuft in die Nacht.
- Ältere Tests hielten den Bildschirm mit Tipps oder Tasten an; das ist entfernt, damit sie das neue Verhalten mitprüfen. Der Zufallstest wartet an seinen Kontrollpunkten bei laufendem Spiel die 2 min ab.
- **Gegenproben:** kein Ende nach 2 min, Auswahl zählt als Spiel, ohne Nacht-Ausnahme.

## Alle Themes in allen Spielen (2026-10-23)
- Nutzer: „die 7 Themes in den Tests für die Spiele mit aufnehmen“.
- Alle drei Spiele laufen in den Tests für jede Stufe mit jedem Theme. Jedes Mal wird geprüft, dass der Spiel-Kuboli Stufe und Theme des großen trägt (`expect_game_look`) und dass wirklich ein Spiel läuft.
- **Fund:** Nach 4 Spielen griff die Spielpause, und die Bildprüfungen bei Ball werfen und Herzen fangen liefen ohne Spiel weiter (nur 4 von 9 Kombinationen waren wirklich geprüft). `pet_with()` setzt die Spielpause jetzt zurück.
- **Gegenproben:** falsches Theme im Spiel, Spielpause nicht zurückgesetzt.

## Konsequenzen
- **Neu:** ein Bedienschritt (die Auswahl) vor dem Spielen. Ein schnelles „Spielen“ auf einen Tipp gibt es nicht mehr.
- **Speicher:** Spiele kosten LVGL-Speicher nur, solange sie laufen. Gemessen wird im 32-Bit-Test.
