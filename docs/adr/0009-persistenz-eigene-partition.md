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

**Nachtrag 2026-10-20:** Hinter `save` (0x410000) liegt jetzt die Partition `coredump` (0x420000, 128 KB) für Absturzdiagnosen. Lage und Größe von `save` bleiben unverändert; ein Flashen der neuen Partitionstabelle lässt den Spielstand stehen (am Board geprüft: `persist: load: ok`).
