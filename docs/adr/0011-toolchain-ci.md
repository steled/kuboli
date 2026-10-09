# ADR 0011: Toolchain und CI

Status: akzeptiert (2026-10-09)

## Kontext
Builds müssen lokal und in der CI identisch und reproduzierbar sein (Arbeitsregel 6).

## Optionen
- GitHub-Job-Container mit dem IDF-Image
- `docker run` mit demselben Skript lokal und in der CI
- Eigenes Dockerfile

## Entscheidung
`tools/build.sh` startet das offizielle Image `espressif/idf` per Digest (v5.5.5) und führt `tools/container-build.sh` darin aus. Die CI ruft dasselbe Skript auf. Kein eigenes Dockerfile. Updates über Renovate (statt Dependabot, wie in den übrigen Repos). Gitleaks läuft als Binary mit geprüfter SHA-256, `gh release create` ersetzt eine Drittanbieter-Release-Action. Die SBOM-Schwachstellenprüfung ist zunächst nur berichtend.

## Konsequenzen
- Lokaler Build braucht Docker. Das Skript wurde bisher nicht ausgeführt, weil auf dem Entwicklungsrechner kein Docker installiert ist.
- `esp-idf-sbom` und die apt-Pakete in der CI sind nicht gehasht. Die Schwachstellenpolitik ist nach dem ersten echten Lauf festzulegen.
