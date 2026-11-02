# Balancing: Wochensimulation

Erzeugt mit `make -C tests sim SCENARIO=<normal|forgotten|weekend_off|late_breakfast>` (Quelltext `tools/pet_sim/pet_sim.c`, Kern und Werte laut [ADR 0015](adr/0015-spielkern-modell.md)). `./tests/build/pet_sim <szenario> --csv` liefert den Verlauf in 15-Minuten-Schritten.

Annahmen der Simulation:
- Ortszeit MESZ (UTC+2), Nachtruhe 19:30–07:00, Woche ab Montag 2026-10-19. Kuboli ist am Sonntagabend davor geschlüpft.
- **Werktag:** Kita oder Schule 07:45–13:00.
  - 07:10 Füttern, 07:12 Waschen, 07:15 Streicheln
  - 13:30 Füttern, 13:35 Spielen
  - 16:00 Spielen, 16:05 Streicheln
  - 18:30 Füttern, 18:35 Waschen
  - 19:00 Spielen, 19:15 Gute Nacht
- **Wochenende:**
  - 07:30 Füttern, 07:35 Spielen, 08:00 Waschen
  - 10:30 Spielen, 10:35 Streicheln
  - 12:15 Füttern
  - 14:00 Schütteln, 14:05 Spielen
  - 16:30 Füttern, 17:00 Spielen
  - 18:30 Füttern, 18:35 Waschen, 19:15 Gute Nacht
- **Mahlzeit:** Bei jedem Füttern gibt das Kind Äpfel, bis Kuboli den Kopf schüttelt (satt ab 90 %); Spalte „Aepfel“ zählt die Äpfel pro Tag.
- **Zähneputzen:** werktags 07:11, 18:40 und 19:05, am Wochenende 07:32, 18:40 und 19:05, jeweils nur, wenn es dran ist (nach der Nacht, nach 3 Äpfeln in 30 min, ab 30 min vor der Nachtruhe); Spalte „Zaehne“.
- **Wachsen** (seit 2026-10-21): Kuboli wird am 7. Tag nach dem Schlüpfen zum Kind und am 1. Monats-Geburtstag groß, aber erst, wenn das Kind die Geburtstagstorte antippt; die Simulation tippt beim ersten geplanten Kontakt des Tages („Tag 7: Kuboli wird Kind“). Die Stufe ändert die Bedürfnisse nicht.
- **Reaktion des Kindes:** Ist Kuboli bei einem geplanten Kontakt unter 40 % satt, gibt das Kind eine zusätzliche Mahlzeit (Spalte „Extra-Mahlzeit“).
- „Abgelehnt“ zählt Aktionen, die Kuboli ablehnt (satt, zu müde, Nachtruhe).

Stand 2026-10-22 (Nacht-Verfall: Sättigung −4,2 %/h, Sauberkeit −2 %/h; ein Apfel +25 %; Zähneputzen +20 %; Spielen −3 % Sauberkeit; am Wochenende 6 × Spielen, dann 30 min Pause, Mittagshunger):

## Szenario: normale Woche

Stunden pro Stimmung (nur wenn das Geraet an ist) und Tiefstwerte der Beduerfnisse in %.

| Tag | froehlich | zufrieden | hungrig | muede | gelangweilt | schmutzig | traurig | schlaeft | min Saett. | min Energie | min Spass | min Sauber | abgelehnt | Extra-Mahlzeit | Aepfel | Zaehne |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mo | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 32 | 36 | 44 | 33 | 1 | 0 | 8 | 3 |
| Di | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 |
| Mi | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 |
| Do | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 |
| Fr | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 |
| Sa | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 33 | 31 | 72 | 42 | 0 | 0 | 8 | 2 |
| So | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 33 | 31 | 72 | 42 | 0 | 0 | 8 | 2 |

Ende: Phase Kind, Alter 7.2 Tage, Stimmung schlaeft.

## Szenario: Mittwoch vergessen

Stunden pro Stimmung (nur wenn das Geraet an ist) und Tiefstwerte der Beduerfnisse in %.

| Tag | froehlich | zufrieden | hungrig | muede | gelangweilt | schmutzig | traurig | schlaeft | min Saett. | min Energie | min Spass | min Sauber | abgelehnt | Extra-Mahlzeit | Aepfel | Zaehne |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mo | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 32 | 36 | 44 | 33 | 1 | 0 | 8 | 3 |
| Di | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 |
| Mi | 0.0 | 0.8 | 2.0 | 0.0 | 0.0 | 0.0 | 9.7 | 11.5 | 0 | 50 | 0 | 15 | 0 | 0 | 0 | 0 |
| Do | 0.0 | 5.7 | 0.0 | 0.0 | 2.6 | 0.0 | 4.0 | 11.8 | 0 | 36 | 0 | 0 | 0 | 0 | 10 | 3 |
| Fr | 2.9 | 9.4 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 42 | 32 | 1 | 0 | 9 | 3 |
| Sa | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 33 | 31 | 72 | 42 | 0 | 0 | 8 | 2 |
| So | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 33 | 31 | 72 | 42 | 0 | 0 | 8 | 2 |

Ende: Phase Kind, Alter 7.2 Tage, Stimmung schlaeft.

## Szenario: Geraet Fr 19:00 bis Mo 07:00 aus

Stunden pro Stimmung (nur wenn das Geraet an ist) und Tiefstwerte der Beduerfnisse in %.

| Tag | froehlich | zufrieden | hungrig | muede | gelangweilt | schmutzig | traurig | schlaeft | min Saett. | min Energie | min Spass | min Sauber | abgelehnt | Extra-Mahlzeit | Aepfel | Zaehne |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mo | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 32 | 36 | 44 | 33 | 1 | 0 | 8 | 3 |
| Di | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 |
| Mi | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 |
| Do | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 |
| Fr | 3.0 | 9.0 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 7.0 | 37 | 42 | 46 | 32 | 1 | 0 | 9 | 2 |
| Sa | aus | | | | | | | | | | | | | | | |
| So | aus | | | | | | | | | | | | | | | |
| Mo+1 | 0.6 | 10.8 | 0.0 | 0.0 | 0.8 | 0.0 | 0.0 | 4.8 | 37 | 36 | 24 | 40 | 1 | 0 | 8 | 3 |

Ende: Phase Kind, Alter 6.7 Tage, Stimmung schlaeft.

Tag 7: Kuboli wird Kind (Torte angetippt)
## Szenario: spätes Frühstück am Wochenende (09:00)

Stunden pro Stimmung (nur wenn das Geraet an ist) und Tiefstwerte der Beduerfnisse in %.

| Tag | froehlich | zufrieden | hungrig | muede | gelangweilt | schmutzig | traurig | schlaeft | min Saett. | min Energie | min Spass | min Sauber | abgelehnt | Extra-Mahlzeit | Aepfel | Zaehne |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mo | 2.5 | 9.7 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 32 | 36 | 44 | 33 | 1 | 0 | 8 | 3 |
| Di | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 |
| Mi | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 |
| Do | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 |
| Fr | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 37 | 36 | 46 | 32 | 1 | 0 | 9 | 3 |
| Sa | 1.5 | 9.6 | 1.2 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 18 | 31 | 72 | 48 | 0 | 0 | 8 | 2 |
| So | 1.7 | 9.8 | 0.7 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 23 | 31 | 66 | 48 | 0 | 0 | 8 | 2 |

Ende: Phase Kind, Alter 7.2 Tage, Stimmung schlaeft.

Wochenende wie oben, aber Frühstück, Zähne und Spielen erst um 09:00 statt 07:30 (`SCENARIO=late_breakfast`). Sättigung Sa: 09:00 93 %, 10:30 68 %, 11:30 58 %, **12:00 50 %** (ohne Mittagshunger ~69 %). Die Stunde „hungrig“ liegt vor dem späten Frühstück.

## Bewertung
- **Mittagshunger am Wochenende** (Nutzer, 2026-10-22): Sa/So fällt von 10:30 bis 12:00 eine Linie von 100 % auf 50 %; liegt die Sättigung darüber, sinkt sie zusätzlich um bis zu 30 %/h, bis sie die Linie erreicht. Nach einem Frühstück bis etwa 07:00 ändert sich nichts (die drei Szenarien oben sind unverändert), nach einem späten Frühstück ist Kuboli um 12 Uhr trotzdem etwa halb satt. Werktags (Kind mittags nicht da), im Nickerchen und nachts gilt die Regel nicht.
- **Spielen macht schmutzig, Zähneputzen vor der Nachtruhe, mehr Spiel am Wochenende** (Nutzer, 2026-10-21): Spielen kostet 3 % Sauberkeit, die Zähne sind zusätzlich ab 30 min vor der Nachtruhe fällig, am Wochenende ruht Kuboli erst nach 6 × Spielen und nur 30 min. Tiefstwert der Sauberkeit werktags 32–33 % statt 37 %, am Wochenende 42 % statt 51 %; schmutzig wird Kuboli bei normaler Pflege nie, Zähneputzen 3 × am Tag. Das Spiel-Bedürfnis sinkt am Wochenende nicht schneller (Nutzer gefragt, Einschätzung: sonst würde Kuboli zu mehr Spielen drängen).
- **Zähneputzen** (2026-10-19): morgens und nach dem Abendessen fällig, +20 % Sauberkeit. Das Waschen um 07:12 lehnt Kuboli danach meist ab, weil es schon sauber genug ist (1 × abgelehnt pro Werktag). Tiefstwert der Sauberkeit 37–39 % statt 46 %, sonst unverändert.
- **Normale Pflege:** Kuboli ist über den Tag überwiegend zufrieden, etwa 3 h fröhlich, nie hungrig und nie traurig; abends ist es müde genug fürs Bett (Energie-Tiefstwert 31–36 %). Morgens um 07:00 ist es nur noch etwa 45 % satt (Wunsch des Nutzers, 2026-10-18). Ein Apfel gibt +25 %, eine Mahlzeit braucht also 2–3 Äpfel, aus ganz hungrig 4 (Wunsch des Nutzers: nicht schon nach zwei Äpfeln satt); das sind 8–9 Äpfel am Tag.
- **Nur stärkerer Nacht-Verfall ohne größere Mahlzeit** (verworfen): Mit einem einzelnen Füttern zu +50 % pro Mahlzeit war Kuboli in der normalen Woche bis 3 h am Tag hungrig und am Dienstag 1,7 h traurig.
- **Ein vergessener Tag:** Am Mittwoch ist Kuboli 9,7 h traurig (vor dem stärkeren Nacht-Verfall 8,3 h). Am Donnerstag ist es nur noch 4 h traurig, vor allem während das Kind in Kita oder Schule ist; die Sauberkeit erreicht dabei 0 %. Nach der Rückkehr reichen eine Extra-Mahlzeit und Spielen, ab Freitag ist alles normal. Möglich machen das der Trost-Bonus (Spaß +20 % bei Zuwendung für ein trauriges Kuboli, höchstens alle 2 h) und das stärkere Streicheln (+10 %).
- **Waschen ab 90 % abgelehnt** (wie Füttern): greift bei der normalen Pflege nie (0 abgelehnt).
- **Spielpause** (4 × Spielen in 30 min, dann 45 min kein Spielen): greift bei der normalen Pflege nie (0 abgelehnt), sie bremst nur Dauerspielen.
- **Gerät übers Wochenende aus:** Durch die 8-h-Obergrenze wacht Kuboli am Montag normal auf, ohne Traurigkeit. Das Alter wächst pro Ausschalten um höchstens 24 h, Kuboli wird also 1,5 Tage „später“ groß.

## Stern und Trösten (2026-11-02)
- Eine traurige Phase kostet den Stern erst nach 2 h am Stück (`sad_comfort_min = 120`, wache Minuten). Anlass: Tagebuch von Gerät 1, zwei Nachmittage hungrig, während das Kind nicht da war.
- Getröstete Tage: „getröstet (HH:MM)“ im Eltern-Tagebuch, mit den Bedürfnissen von damals.
