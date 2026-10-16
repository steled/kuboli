# ADR 0001: Framework: ESP-IDF 5.5.x (gepinnt)

Status: akzeptiert (2026-10-09)

## Kontext
Das Board wird von Waveshare mit Arduino- und ESP-IDF-Beispielen unterstützt. Laut Waveshare-Repo sind die ESP-IDF-Projekte mit v5.5.5 und v6.0.2 getestet (Quelle: github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16). Stand 2026-10-09 ist v6.0.2 die jüngste stabile Version, v5.5.5 (17.07.2026) der neueste Stand der 5.x-Linie.

## Optionen
- Arduino
- ESP-IDF v6.0.2
- ESP-IDF v5.5.5

## Entscheidung
ESP-IDF **5.5.x**, per Tag und Image-Digest gepinnt (Start: v5.5.5; Patch-Updates übernimmt Renovate, aktuell v5.5.6, siehe `tools/idf-image.env`). v5.5 ist langjährig unterstützt, von Waveshare getestet und passt zu LVGL 8.4 (ADR 0002); v6.0 bringt Breaking Changes ohne Nutzen für dieses Projekt.

## Konsequenzen
Wechsel auf v6.x erfordert einen eigenen ADR. Die Version ist im Devcontainer und in der CI identisch zu pinnen (Phase 2). Vor Phase 2 prüfen, ob `esp-idf-sbom` und das Docker-Image für v5.5.5 verfügbar sind.
