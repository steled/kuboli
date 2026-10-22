# ADR 0004: Zielgruppe: Kinder ab ca. 5 Jahren

Status: akzeptiert (2026-10-09)

## Kontext
Das Gerät wird von einem Kind benutzt.

## Optionen
Erwachsene oder Kinder

## Entscheidung
Bedienung ohne Lesen (Symbole, große Touch-Flächen); Eltern-Menü hinter Langdruck; auf Wunsch zusätzlich hinter einer 4-stelligen PIN (Nutzer, 2026-10-21; Standard aus, 3 Fehlversuche sperren 1 min, Rücksetzen nur per USB mit `tools/pin-reset.py`). Das Eltern-Menü schließt nach 2 min ohne Berührung, damit ein vergessen offenes Menü kein Zugang ohne PIN ist (Nutzer, 2026-10-22).

## Konsequenzen
Kein Text als einziger Informationsträger; keine Werbung, Käufe oder Datenerhebung.
