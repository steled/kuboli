# ADR 0015: Zustandsmodell des Spielkerns

Status: akzeptiert (2026-10-17; Rahmen und Zahlen vom Nutzer bestätigt)

## Kontext
Phase 5 verlangt ein plattformunabhängiges, deterministisches Zustandsmodell mit Bedürfnissen, Lebensphasen, Stimmungen und Ereignissen. Die Zeit wird von außen in UTC übergeben. Rahmen: sanfter Härtegrad mit höchstens 8 h Offline-Verfall ([ADR 0003](0003-haertegrad-sanft.md)), Kinder ab 5 ([ADR 0004](0004-zielgruppe-kinder.md)), Interaktionen laut Projekt-Prompt (Füttern, Spielen, Streicheln, Schütteln, später „Gute Nacht“/„Guten Morgen“) und die Idee des Nutzers, dass starkes Schütteln Kuboli kurz verwirrt.

Vom Nutzer am 2026-10-17 entschieden:
- **Pflegeaufwand 3–4-mal am Tag.** Ein Bedürfnis sinkt in etwa 4–6 h von voll auf „braucht etwas“.
- **Lebensphasen über etwa 2 Wochen:** Baby ab Tag 0, Kind ab Tag 2, Groß ab Tag 14. Danach bleibt Kuboli groß, ohne Altern und ohne Tod.
- **Nachtruhe 19:30–07:00 Ortszeit**, später im Eltern-Menü änderbar.

## Optionen
- Gleitkomma-Modell mit Zeitschritten variabler Länge
- **Ganzzahl-Modell mit Minutenschritten**

## Entscheidung
Ganzzahl-Modell mit Minutenschritten:
- **Bedürfnisse:** Sättigung, Energie, Spaß und Sauberkeit, jeweils 0…100 000 (= 0…100 %). Ganzzahlen machen das Ergebnis auf Host und Gerät bitgleich.
- **Zeit:** Der Kern rechnet in ganzen Minuten. Angebrochene Sekunden bleiben für den nächsten Aufruf stehen.
  - Offline-Zeit: Bedürfnisse ändern sich über höchstens **8 h**, das Alter wächst pro Sprung um höchstens **24 h**.
  - Geht die Uhr zurück, ändert sich nichts. Der Kern übernimmt die neue Zeit als Bezug.
- **Ortszeit:** Nur das Nachtruhe-Fenster braucht Ortszeit. Es wird über einen UTC-Offset in Minuten berechnet, der als Parameter übergeben wird. Sommerzeit kennt der Kern nicht, das regelt später die Einstellung (Eltern-Menü).
- **Schlaf:**
  - Im Nachtruhe-Fenster schläft Kuboli immer.
  - Tagsüber schläft es nach „Gute Nacht“ oder bei Energie 0. Geänderte Weckregel (Nutzer, 2026-10-17; vorher wachte Kuboli in jedem Fall bei voller Energie auf, bei vollem Blitz also schon nach einer Minute):

    | Wie eingeschlafen | tagsüber | nachts / am Morgen |
    |---|---|---|
    | mit „Gute Nacht“ (Mond) | schläft, bis es geweckt wird (Mond oder Schütteln) | wacht um 07:00 auf |
    | aus Erschöpfung | wacht bei 100 % Energie auf | wacht frühestens um 07:00 auf |
  - Nachts lehnt Kuboli Füttern, Spielen und Aufwecken ab. Streicheln geht leise.
- **Stimmung** wird aus dem Zustand abgeleitet und nicht gespeichert. Priorität:
  1. verwirrt
  2. schläft
  3. traurig (mindestens zwei Bedürfnisse unter 30 % oder eines unter 10 %)
  4. das niedrigste Bedürfnis unter 30 %: hungrig, müde, gelangweilt oder schmutzig
  5. fröhlich (alle Bedürfnisse ab 70 %)
  6. zufrieden
- **Denkblase:** zeigt das niedrigste knappe Bedürfnis, den Blitz (Energie) aber nur, wenn sonst nichts knapp ist, weil Schlafen am langsamsten hilft (Nutzer, 2026-10-17). „Knapp“ ist überall dieselbe Schwelle (`pet_need_low()`).
- **Verwirrt:** Starkes Schütteln macht Kuboli für 10 s verwirrt (Idee des Nutzers). Das ist ohne Strafe.
- Alle Zahlen stehen in **einer Balancing-Tabelle** (`pet_balance.c`).

| Parameter | Wach | Nachtruhe/Schlaf |
|---|---|---|
| Sättigung | −10 %/h | −4,2 %/h |
| Energie | −4 %/h | +12 %/h |
| Spaß | −8 %/h | 0 |
| Sauberkeit | −4,2 %/h | −2 %/h |

| Aktion | Wirkung | Abgelehnt, wenn |
|---|---|---|
| Füttern (ein Apfel) | Sättigung +25 %, Sauberkeit −1 % | Sättigung ≥ 90 % (satt), Nachtruhe |
| Spielen | Spaß +40 %, Energie −5 %, Sättigung −5 % | Energie < 10 % (zu müde), Nachtruhe, Spielpause (s. u.) |
| Waschen | Sauberkeit = 100 % (Rubbeln: anteilig) | Sauberkeit ≥ 90 % (schon sauber), Nachtruhe |
| Streicheln | Spaß +10 %, aber nie über 50 % (Nutzer, 2026-10-17: Streicheln macht zufrieden, Spielen macht fröhlich; gilt auch für den Trost-Bonus beim Streicheln). Die UI zählt Streicheln höchstens alle 3 s. | nie (nachts ohne Aufwecken) |
| Schütteln | weckt aus dem Tagschlaf, Spaß +3 % | Nachtruhe (keine Wirkung) |
| Starkes Schütteln | verwirrt für 10 s | – |
| Gute Nacht | schläft ein, bis es geweckt wird (tagsüber) bzw. bis 07:00 | – |
| Guten Morgen | wacht auf | Nachtruhe |
| Zähne putzen | Sauberkeit +20 %, Zähne sauber | Nachtruhe, nicht fällig (schon geputzt) |

**Wachsen als Szene** (Nutzer, 2026-10-21): Die Stufe ist kein reines Alter mehr, sondern ein Feld im Zustand (`grown` = Stufe + 1). Fällig wird das Wachsen nach dem lokalen Kalender ab dem Schlüpfdatum: Kind am 7. Tag (Wochen-Geburtstag), groß am 1. Monats-Geburtstag (fehlt der Tag im Monat: der letzte Tag); `pet_stage_due()`. Kuboli wächst erst mit `pet_grow()`, wenn das Kind in der Oberfläche die Geburtstagstorte antippt, jeweils eine Stufe. Ältere Spielstände ohne das Feld bekommen beim ersten `pet_advance()` die Stufe nach der alten Altersregel (Kind ab 2 Tagen, groß ab 14 Tagen, `legacy_stage_s`), damit ein bestehendes Kuboli nicht schrumpft. `PET_EVENT_STAGE_CHANGED` wird nicht mehr ausgelöst.

**Belohnungs-Sterne und Themes** (Nutzer, 2026-10-19): Ein Tag gilt als gut versorgt, wenn Kuboli wach nie traurig war (`day_sad`), mindestens einmal versorgt wurde (`day_cared`: Füttern, Spielen, Waschen, Streicheln, Zähneputzen mit Erfolg) und zu Beginn der Nachtruhe kein Bedürfnis knapp (< 30 %) ist. Dann wartet ein Stern (`star_pending`, höchstens 7), bis das Kind ihn morgens antippt (`pet_claim_star()`, Zähler `stars`). Themes kosten Sterne (`theme_price` in `pet_balance.c`: Hamster 4, Kätzchen 6, Hündchen 6, Blau/Grün/Lila je 2); `pet_unlock_theme()` zieht den Preis ab und setzt das Bit in `themes` (bleibt freigeschaltet), sonst `PET_RESULT_NO_STARS`. `pet_select_theme()` wechselt höchstens einmal je lokalem Kalendertag (`theme_day`), sonst `PET_RESULT_TOMORROW`. API-Version 5.

**Stern-Tagebuch** (2026-10-29, Nutzer: „in den letzten Tagen gab es keinen Stern“): Zu Beginn der Nachtruhe schreibt `end_of_day()` das Urteil des Tages vorne in `diary[PET_DIARY_DAYS]` (7 Abende, neuester zuerst): `PET_DIARY_STAR`, sonst die Gründe `SAD`, `UNCARED`, `LOW` oder `FULL` (verdient, aber 7 Sterne offen). Beim ersten Traurigsein des Tages merkt sich der Kern Uhrzeit und Bedürfnisse (`day_sad_min`, `day_sad_needs`). So lässt sich ohne Raten sehen, woran ein Stern scheiterte; die Regel selbst ist unverändert. Eltern sehen das Tagebuch im Eltern-Menü (Seite 2, Stern-Knopf), wir über `STATE`. Ob sie gelockert wird, entscheidet der Nutzer nach ein paar Tagen Tagebuch.

**Trösten zählt** (Nutzer, 2026-11-02, nach dem Tagebuch von Gerät 1: am 30. und 31.10. war Kuboli nachmittags traurig vor Hunger, das Kind vermutlich nicht da, der Stern war weg): Eine traurige Phase kostet den Stern erst, wenn sie 2 h am Stück dauert (`sad_comfort_min`, gezählt in wachen Minuten; ein Nickerchen pausiert, die Nachtruhe beendet sie). Wird Kuboli vorher wieder froh, bleibt der Stern, und das Tagebuch vermerkt ihn als „getröstet (HH:MM)“ (`PET_DIARY_STAR | PET_DIARY_SAD`, keine neue Flagge: ältere Firmware liest es weiter). Kostet eine Phase den Stern, nennt das Tagebuch ihren Beginn. Spielstand: Byte 127 (bisher reserviert) hält `sad_run_min` (Bit 0–6) und `day_sad_long` (Bit 7); ältere Stände lesen 0.

**Vor-Phase Geschenkpaket** (Nutzer, 2026-10-19): `pet_init()` legt ein neues Kuboli „ins Paket“ (`unhatched`). Bis `PET_ACTION_HATCH` vergeht dafür keine Zeit (`pet_advance()` setzt nur `last_utc`), alle anderen Aktionen ergeben `PET_RESULT_INVALID`; mit dem Auspacken beginnt das Leben (Alter 0, in der Nachtruhe schläft es gleich). API-Version 4.

**Zähneputzen** (Nutzer, 2026-10-18/19): fällig am Ende der Nachtruhe und nach einer großen Mahlzeit (3 Äpfel in 30 min), bis geputzt wird (`teeth_due`, `meal_apples`, `meal_window_utc` im Zustand, API-Version 3). Kein eigener Balken: Es zählt zur Sauberkeit. Die UI zeigt die Zahnbürste im Seifen-Knopf und in der Denkblase; geputzt wird durch Schrubben am Mund (1,5-mal so lang wie Waschen). Seit 2026-10-21 (Nutzer) zusätzlich fällig ab 30 min vor der Nachtruhe (`teeth_before_night_min`). Seit 2026-10-24 gilt dafür das ganze Fenster einmal pro Abend (`teeth_eve`), nicht nur die erste Minute: Wurde die Nachtruhe am Abend umgestellt, fiel das Zähneputzen sonst aus (Board-Test des Nutzers).

**Teilweises Waschen** (`pet_wash()`, backlog #9): Rubbeln mit der Seife wäscht anteilig; die UI übergibt den Zuwachs an Sauberkeit. Es gelten die Regeln von Waschen (nachts und im Nickerchen abgelehnt, Trost-Bonus).

**Schon sauber** (Nutzer, 2026-10-18): Waschen wird wie Füttern ab 90 % abgelehnt (`PET_RESULT_FULL`, `pet_is_clean()`), beim Tippen wie beim Ziehen der Seife. Vorher ging Waschen immer.

**Spielpause** (Idee des Nutzers, 2026-10-17: Kinder sollen nicht zu lange vor Kuboli sitzen): Das vierte Spielen innerhalb von 30 min wird noch angenommen, danach lehnt Kuboli 45 min lang Spielen ab (Ergebnis `PET_RESULT_RESTING`, der Nutzer wollte mindestens 30 min). Füttern, Waschen und Streicheln gehen weiter. Das Zeitfenster beginnt mit dem ersten Spielen; geht die Uhr zurück, beginnt ein neues Fenster. Zustand: `play_window_utc`, `play_count`, `play_rest_until_utc`. Am Wochenende (Samstag, Sonntag nach Ortszeit, Nutzer 2026-10-21) erst nach 6 × Spielen und nur 30 min Pause; der Spaß sinkt dabei nicht schneller. Spielen kostet seit 2026-10-21 3 % Sauberkeit (`play_hygiene`).

**Mittagshunger am Wochenende** (Nutzer, 2026-10-22): Sa/So zwischen 10:30 und 12:00 (Ortszeit) fällt eine Linie von 100 % auf 50 % Sättigung; wach und darüber sinkt die Sättigung zusätzlich um bis zu 30 %/h (`lunch_*` in `pet_balance.c`), bis sie die Linie erreicht. Ein spätes Frühstück macht so trotzdem mittags Hunger, ein frühes ändert nichts. Tests: `test_lunch_hunger`.

**Nickerchen** (Nutzer, 2026-10-21): Schläft Kuboli tagsüber (Mond-Knopf oder vor Erschöpfung), lehnt es Füttern, Waschen, Zähneputzen und Spielen ab (`PET_RESULT_NAPPING`, auch `pet_wash()`), statt davon aufzuwachen. Geweckt wird nur mit „Guten Morgen“ (Mond-Knopf); Streicheln bleibt erlaubt und weckt nicht. Die Oberfläche zeigt „Pssst, ich schlafe.“ mit dem Mond, ohne Kopfschütteln und ohne Ton.

**Trost-Bonus** (Wunsch des Nutzers, 2026-10-17): Zuwendung (Füttern, Spielen, Waschen, Streicheln) für ein trauriges Kuboli gibt zusätzlich Spaß +20 %, höchstens einmal in 2 h. „Traurig“ bezieht sich dabei auf die Bedürfnisse, auch wenn Kuboli gerade schläft.

## Konsequenzen
- Die Zahlen sind mit der Wochensimulation (`tools/pet_sim`, Ergebnisse in [balancing.md](../balancing.md)) abgestimmt. Die ersten Startwerte (Sättigung −12 %/h bei Füttern +35 %, Spaß −9 %/h bei Spielen +30 %, Energie −6 %/h bei Spielen −8 %) ließen Kuboli trotz normaler Pflege 6–9 h am Tag traurig werden und wurden deshalb angepasst. Änderungen betreffen nur die Balancing-Tabelle. Nacht-Verfall angehoben (Nutzer, 2026-10-18: nach 12 h Schlaf soll Kuboli morgens deutlich hungriger sein): Sättigung nachts −4,2 %/h statt −1 %/h, Sauberkeit −2 %/h statt −1 %/h; damit die normale Woche stabil bleibt, besteht eine Mahlzeit aus mehreren Äpfeln: ein Apfel gibt +25 % statt +50 % und kleckert −1 % statt −3 % Sauberkeit, gefüttert wird bis Kuboli satt ist (meist 2–3 Äpfel, Wunsch des Nutzers). Nur die Nachtwerte zu ändern machte Kuboli in der normalen Woche hungrig und zeitweise traurig.
- Ein Bedürfnis kann auf 0 sinken. Das macht Kuboli traurig, mehr passiert nicht.
- Die Schwelle für „starkes Schütteln“ legt die Firmware fest (Messwerte in [hardware.md](../hardware.md)). Der Kern bekommt nur die Aktion.
- Der Spielstand (Phase 7) speichert `pet_state_t`. Felder mit fester Breite erleichtern die Versionierung.
