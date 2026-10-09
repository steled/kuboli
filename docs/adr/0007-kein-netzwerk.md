# ADR 0007: Kein Netzwerk im Standard-Build

Status: akzeptiert (2026-10-09)

## Kontext
Privatsphäre und Kindersicherheit haben Vorrang.

## Optionen
Netzwerk optional oder gar nicht

## Entscheidung
WLAN, BT und lwIP werden nicht einkompiliert; per CI-Netzwerk-Gate nachgewiesen. Phase 10 entfällt; spätere Option nur NTP in separatem Build.

## Konsequenzen
Zeit nur über RTC; Gerät wird per USB geflasht.
