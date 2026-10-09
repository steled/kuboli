# ADR 0003: Spielhärtegrad: sanft

Status: akzeptiert (2026-10-09)

## Kontext
Zielgruppe sind Kinder; ein virtuelles Haustier soll keinen Verlust-Stress erzeugen.

## Optionen
Klassisch (Tod/Weglaufen) oder sanft

## Entscheidung
Kuboli wird nur traurig oder müde. Es stirbt nie und läuft nie weg. Offline-Zeit wird gedeckelt (z. B. max. 8 h Bedürfnisverfall).

## Konsequenzen
Balancing-Tabelle in `pet_core` enthält die Obergrenze; Tests für Zeitsprünge nötig.
