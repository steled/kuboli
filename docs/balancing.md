# Balancing: Wochensimulation

Erzeugt mit `make -C tests sim SCENARIO=<normal|forgotten|weekend_off>` (Quelltext `tools/pet_sim/pet_sim.c`, Kern und Werte laut [ADR 0015](adr/0015-spielkern-modell.md)). `./tests/build/pet_sim <szenario> --csv` liefert den Verlauf in 15-Minuten-Schritten.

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
- **Reaktion des Kindes:** Ist Kuboli bei einem geplanten Kontakt unter 40 % satt, füttert das Kind zusätzlich (Spalte „Extra-Mahlzeit“).
- „Abgelehnt“ zählt Aktionen, die Kuboli ablehnt (satt, zu müde, Nachtruhe).

Stand 2026-10-17 (Streicheln füllt den Spaß höchstens bis 50 %):

## Szenario: normale Woche

Stunden pro Stimmung (nur wenn das Geraet an ist) und Tiefstwerte der Beduerfnisse in %.

| Tag | froehlich | zufrieden | hungrig | muede | gelangweilt | schmutzig | traurig | schlaeft | min Saett. | min Energie | min Spass | min Sauber | abgelehnt | Extra-Mahlzeit |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mo | 3.1 | 8.7 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 44 | 46 | 0 | 0 |
| Di | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 46 | 46 | 0 | 0 |
| Mi | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 46 | 46 | 0 | 0 |
| Do | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 46 | 46 | 0 | 0 |
| Fr | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 46 | 46 | 0 | 0 |
| Sa | 2.2 | 10.0 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 40 | 31 | 72 | 47 | 0 | 0 |
| So | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 43 | 31 | 72 | 47 | 0 | 0 |

Ende: Phase Kind, Alter 7.2 Tage, Stimmung schlaeft.

## Szenario: Mittwoch vergessen

Stunden pro Stimmung (nur wenn das Geraet an ist) und Tiefstwerte der Beduerfnisse in %.

| Tag | froehlich | zufrieden | hungrig | muede | gelangweilt | schmutzig | traurig | schlaeft | min Saett. | min Energie | min Spass | min Sauber | abgelehnt | Extra-Mahlzeit |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mo | 3.1 | 8.7 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 44 | 46 | 0 | 0 |
| Di | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 46 | 46 | 0 | 0 |
| Mi | 0.0 | 2.2 | 2.0 | 0.0 | 0.0 | 0.0 | 8.3 | 11.5 | 0 | 50 | 0 | 28 | 0 | 0 |
| Do | 0.0 | 4.7 | 1.0 | 0.0 | 2.0 | 0.0 | 4.5 | 11.8 | 0 | 36 | 0 | 17 | 0 | 1 |
| Fr | 2.9 | 9.0 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 42 | 46 | 0 | 0 |
| Sa | 2.2 | 10.0 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 40 | 31 | 72 | 47 | 0 | 0 |
| So | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 43 | 31 | 72 | 47 | 0 | 0 |

Ende: Phase Kind, Alter 7.2 Tage, Stimmung schlaeft.

## Szenario: Geraet Fr 19:00 bis Mo 07:00 aus

Stunden pro Stimmung (nur wenn das Geraet an ist) und Tiefstwerte der Beduerfnisse in %.

| Tag | froehlich | zufrieden | hungrig | muede | gelangweilt | schmutzig | traurig | schlaeft | min Saett. | min Energie | min Spass | min Sauber | abgelehnt | Extra-Mahlzeit |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mo | 3.1 | 8.7 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 44 | 46 | 0 | 0 |
| Di | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 46 | 46 | 0 | 0 |
| Mi | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 46 | 46 | 0 | 0 |
| Do | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 46 | 46 | 0 | 0 |
| Fr | 3.0 | 8.6 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 7.0 | 27 | 42 | 46 | 46 | 0 | 0 |
| Sa | aus | | | | | | | | | | | | | |
| So | aus | | | | | | | | | | | | | |
| Mo+1 | 0.6 | 10.5 | 0.3 | 0.0 | 0.8 | 0.0 | 0.0 | 4.8 | 27 | 36 | 24 | 46 | 0 | 0 |

Ende: Phase Kind, Alter 6.7 Tage, Stimmung schlaeft.

## Bewertung
- **Normale Pflege:** Kuboli ist über den Tag überwiegend zufrieden, etwa 3 h fröhlich und nie traurig. Vor dem Mittagessen ist es kurz hungrig (0,3 h), abends müde genug fürs Bett (Energie-Tiefstwert 31–36 %).
- **Ein vergessener Tag:** Am Mittwoch ist Kuboli 8,3 h traurig. Am Donnerstag ist es nur noch 09:15–13:15 traurig, also während das Kind in Kita oder Schule ist. Nach der Rückkehr reichen eine Extra-Mahlzeit und Spielen, ab Freitag ist alles normal. Möglich machen das der Trost-Bonus (Spaß +20 % bei Zuwendung für ein trauriges Kuboli, höchstens alle 2 h) und das stärkere Streicheln (+10 %).
- **Waschen ab 90 % abgelehnt** (wie Füttern): greift bei der normalen Pflege nie (0 abgelehnt).
- **Spielpause** (4 × Spielen in 30 min, dann 45 min kein Spielen): greift bei der normalen Pflege nie (0 abgelehnt), sie bremst nur Dauerspielen.
- **Gerät übers Wochenende aus:** Durch die 8-h-Obergrenze wacht Kuboli am Montag normal auf, ohne Traurigkeit. Das Alter wächst pro Ausschalten um höchstens 24 h, Kuboli wird also 1,5 Tage „später“ groß.
