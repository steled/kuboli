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

**Nachtrag 2026-10-20:** Lockfile `firmware/dependencies.lock`: Die CI prüft nach dem Build, dass er zu den Manifesten passt (`git diff --exit-code`). Für Renovate-PRs erzeugt der Workflow „Lockfile“ ihn im gepinnten IDF-Container neu (`tools/update-lockfile.sh`) und committet als Renovate-Bot (Token `RENOVATE_TOKEN`, nur auf `renovate/*`-Branches dieses Repos). Der Firmware-Job räumt vor dem Build ungenutzte Runner-Werkzeuge weg, weil das IDF-Image entpackt ~15 GB belegt.

**Nachtrag 2026-10-20 (Runner-Minuten):** Das Repo ist privat und nutzt die kostenlosen Actions-Minuten. Gemessen: ein voller CI-Lauf ~23 min (Firmware ~10–11, Simulator 3–4, Fuzzing 3, pre-commit 2, Rest je ~1), der Lockfile-Workflow ~7 min. Deshalb: Filter je Job im Job `changes` (Änderungen an der CI selbst, Tags und manuelle Läufe starten alles), `concurrency` mit Abbruch älterer Läufe, und Pushes werden gebündelt statt nach jedem Fix.

**Nachtrag 2026-10-21:** Pushes und PRs, die nur Markdown-Dateien oder `docs/` ändern, starten keinen CI-Lauf mehr (`paths-ignore`); Leerzeichen und Geheimnisse prüft der lokale pre-commit-Hook vor jedem Commit. Enthält ein Push auch andere Dateien, läuft die CI wie gewohnt; Tags laufen immer.

**Nachtrag 2026-11-01 (Renovate bündeln):** Unsere Pushes kosten dank lokaler Vorprüfung (ADR 0019 Schritt 10) nur noch ~4 Runner-Minuten. Volle Läufe (~25 min) kamen vor allem von Renovate: Der wöchentliche Lauf öffnete je Update einen PR, jeder mit vollem CI-Lauf (zuletzt drei an einem Tag). Jetzt landen alle kleinen Updates (minor, patch, Digests) eines Laufs in einem PR „weekly dependencies“ (Nutzer: „wenn möglich zusammenfassen“). ESP-IDF und LVGL bleiben eigene PRs, weil sie einen Board-Test brauchen. Release-Tags bauen weiter alles im Runner.
