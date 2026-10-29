# ADR 0007: Kein Netzwerk im Standard-Build

Status: akzeptiert (2026-10-09)

## Kontext
Privatsphäre und Kindersicherheit haben Vorrang.

## Optionen
Netzwerk optional oder gar nicht

## Entscheidung
WLAN, BT und lwIP werden nicht einkompiliert; per CI-Netzwerk-Gate nachgewiesen. Seit 2026-10-29 prüft dasselbe Gate auch die Mikrofon-Sperre ([ADR 0024](0024-mikrofon-sperre.md)) und hat eigene Tests (`tools/tests/test-network-gate.sh`); ein Lesefehler von `objcopy` ließ die URL-Suche vorher still aus. Phase 10 entfällt; spätere Option nur NTP in separatem Build.

## Konsequenzen
Zeit nur über RTC; Gerät wird per USB geflasht.
