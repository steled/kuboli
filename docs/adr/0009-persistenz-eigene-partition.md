# ADR 0009: Persistenz: eigene Partition, A/B-Slots mit CRC

Status: akzeptiert (2026-10-09)

## Kontext
Spielstand muss Stromausfall und Firmware-Updates überstehen.

## Optionen
NVS oder eigene Partition

## Entscheidung
Eigene Partition mit zwei Slots (A/B), Versionsnummer und CRC, atomares Schreiben.

## Konsequenzen
Eigener Parser, der gefuzzt wird (Phase 7); Migrationslogik nötig.
