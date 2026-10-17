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
- „Abgelehnt“ zählt Aktionen, die Kuboli ablehnt (satt, zu müde, Nachtruhe).

Stand 2026-10-17:

## Szenario: normale Woche

Stunden pro Stimmung (nur wenn das Geraet an ist) und Tiefstwerte der Beduerfnisse in %.

| Tag | froehlich | zufrieden | hungrig | muede | gelangweilt | schmutzig | traurig | schlaeft | min Saett. | min Energie | min Spass | min Sauber | abgelehnt |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mo | 3.1 | 8.7 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 49 | 46 | 0 |
| Di | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 50 | 46 | 0 |
| Mi | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 50 | 46 | 0 |
| Do | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 50 | 46 | 0 |
| Fr | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 50 | 46 | 0 |
| Sa | 2.2 | 10.0 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 40 | 31 | 73 | 47 | 0 |
| So | 3.0 | 9.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 43 | 31 | 73 | 47 | 0 |

Ende: Phase Kind, Alter 7.2 Tage, Stimmung schlaeft.

## Szenario: Mittwoch vergessen

Stunden pro Stimmung (nur wenn das Geraet an ist) und Tiefstwerte der Beduerfnisse in %.

| Tag | froehlich | zufrieden | hungrig | muede | gelangweilt | schmutzig | traurig | schlaeft | min Saett. | min Energie | min Spass | min Sauber | abgelehnt |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mo | 3.1 | 8.7 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 49 | 46 | 0 |
| Di | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 50 | 46 | 0 |
| Mi | 0.0 | 2.2 | 2.0 | 0.0 | 0.0 | 0.0 | 8.3 | 11.5 | 0 | 50 | 0 | 28 | 0 |
| Do | 0.0 | 2.0 | 0.5 | 0.0 | 0.1 | 0.0 | 9.6 | 11.8 | 0 | 36 | 0 | 17 | 0 |
| Fr | 0.4 | 7.2 | 3.6 | 0.0 | 0.0 | 0.0 | 1.0 | 11.8 | 0 | 36 | 32 | 46 | 0 |
| Sa | 0.1 | 8.6 | 3.6 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 13 | 31 | 73 | 47 | 0 |
| So | 2.6 | 9.6 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 43 | 31 | 73 | 47 | 0 |

Ende: Phase Kind, Alter 7.2 Tage, Stimmung schlaeft.

## Szenario: Geraet Fr 19:00 bis Mo 07:00 aus

Stunden pro Stimmung (nur wenn das Geraet an ist) und Tiefstwerte der Beduerfnisse in %.

| Tag | froehlich | zufrieden | hungrig | muede | gelangweilt | schmutzig | traurig | schlaeft | min Saett. | min Energie | min Spass | min Sauber | abgelehnt |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mo | 3.1 | 8.7 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 49 | 46 | 0 |
| Di | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 50 | 46 | 0 |
| Mi | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 50 | 46 | 0 |
| Do | 3.0 | 8.9 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 11.8 | 27 | 36 | 50 | 46 | 0 |
| Fr | 3.0 | 8.6 | 0.3 | 0.0 | 0.0 | 0.0 | 0.0 | 7.0 | 27 | 42 | 50 | 46 | 0 |
| Sa | aus | | | | | | | | | | | | |
| So | aus | | | | | | | | | | | | |
| Mo+1 | 1.3 | 10.5 | 0.3 | 0.0 | 0.1 | 0.0 | 0.0 | 4.8 | 27 | 36 | 29 | 46 | 0 |

Ende: Phase Kind, Alter 6.7 Tage, Stimmung schlaeft.

## Bewertung
- **Normale Pflege:** Kuboli ist über den Tag überwiegend zufrieden, etwa 3 h fröhlich und nie traurig. Vor dem Mittagessen ist es kurz hungrig (0,3 h), abends müde genug fürs Bett (Energie-Tiefstwert 31–36 %).
- **Ein vergessener Tag:** Am Mittwoch ist Kuboli 8 h traurig. Am Donnerstag bleibt es trotz normaler Pflege noch vormittags traurig (9,6 h), weil Spaß von 0 nur durch Streicheln (+5 %) bis zum Spielen am Mittag steigt. Ab Freitag ist alles wieder normal. Offen: Soll die Erholung schneller gehen? Siehe Phasenbericht.
- **Gerät übers Wochenende aus:** Durch die 8-h-Obergrenze wacht Kuboli am Montag normal auf, ohne Traurigkeit. Das Alter wächst pro Ausschalten um höchstens 24 h, Kuboli wird also 1,5 Tage „später“ groß.
