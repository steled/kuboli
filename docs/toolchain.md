# Toolchain, Build und CI (Phase 2)

## Ein Befehl für alles
```
tools/build.sh
```
Baut die Firmware im ESP-IDF-Container (5.5.x, Image per Digest gepinnt in [tools/idf-image.env](../tools/idf-image.env)), erzeugt Größenbericht, führt das Netzwerk-Gate aus und erstellt die SBOM. Die CI ruft exakt dasselbe auf. Ergebnisse liegen in `firmware/build/`.

Host-Tests (ASan + UBSan, Warnungen als Fehler): `make -C tests test`.
Hooks lokal: `pre-commit install` (installiert auch den `commit-msg`-Hook für Conventional Commits, [ADR 0022](adr/0022-versionen-releases.md)).

Der Image-Digest steht zusätzlich in `.devcontainer/devcontainer.json`; beide Stellen gemeinsam ändern.

## CI-Gates ([ci.yml](../.github/workflows/ci.yml))
| Job | Prüft |
|---|---|
| pre-commit | clang-format, Zeilenenden, große Dateien, YAML, gitleaks (Arbeitsbaum) |
| host-tests | `pet_core`/`storage` mit ASan/UBSan |
| static-analysis | cppcheck, XML-Report als Artefakt |
| secret-scan | gitleaks über die gesamte Git-Historie |
| firmware | Release-Build mit `-Wall -Wextra -Werror` für eigene Komponenten, `idf.py size`, Flash-Budget-Warnung, Netzwerk-Gate, SBOM + Schwachstellenprüfung |
| changes | Filter: Docs, Branding, Assets, ADRs und Renovate-Konfiguration überspringen host-tests, static-analysis und firmware (pre-commit und secret-scan laufen immer; Tags und manuelle Läufe immer komplett). Übersprungene Jobs zählen bei Pflicht-Checks als erfüllt |
| release | nur bei Tag `v*`: Binärdateien, SBOM und `SHA256SUMS` als GitHub-Release |

Alle Actions per Commit-SHA gepinnt, `permissions: contents: read` (nur der Release-Job hat `write`). Renovate aktualisiert Abhängigkeiten per Pull Request (siehe unten).

## Netzwerk-Gate
[tools/network-gate.sh](../tools/network-gate.sh) schlägt fehl bei Symbolen aus WLAN/BT/lwIP/HTTP/MQTT/TLS sowie bei URLs, Hostnamen und IP-Adressen in `strings`. Erlaubte Treffer stehen mit Begründung in [network-gate-allowlist.txt](../tools/network-gate-allowlist.txt). Versionsstrings wie `5.5.5.1` können als IP-Adresse gewertet werden; die Allowlist wird nach dem ersten echten Build geprüft und ergänzt.

## USB-Zugriff aus WSL2 (usbipd-win)
Windows (Administrator-PowerShell), Board per USB-C anschließen:
```
winget install usbipd
usbipd list
usbipd bind --busid <BUSID>
usbipd attach --wsl --busid <BUSID>
```
In WSL erscheint `/dev/ttyACM0` bzw. `/dev/ttyUSB0`. Beim Flashen im Container Gerät durchreichen (`--device /dev/ttyACM0`). Bei erneutem Anstecken oder Reset des Boards (Bootloader-Modus wechselt die USB-ID) muss `attach` ggf. wiederholt werden.

## Branch-Schutz für `main` (bitte im GitHub-Repo einrichten)
Settings → Rules → Rulesets (oder Branches) für `main`:
- Pull Request vor dem Merge verlangen
- Status-Checks verlangen (Jobnamen inklusive Emoji): `🧹 pre-commit`, `🧪 host-tests`, `🔍 static-analysis`, `🔐 secret-scan`, `🔧 firmware`
- Force-Push und Löschen verbieten
- Lineare Historie verlangen
Zusätzlich unter Settings → Code security: Dependabot alerts (nur Meldungen), Secret scanning mit Push Protection und Private Vulnerability Reporting aktivieren.

## Abhängigkeits-Updates (Renovate)
Wie in den anderen Repos: self-hosted Renovate über [renovate.yaml](../.github/workflows/renovate.yaml) (freitags 02:00 UTC), Konfiguration in [renovate.json](../renovate.json) mit dem Preset `steled/renovate-config`. Das Repo-Secret `RENOVATE_TOKEN` (Bot-Token) muss gesetzt sein. Renovate pflegt GitHub Actions (SHA-Pins), pre-commit-Hooks (per eigenem Regex-Manager, weil SHA-gepinnt), das IDF-Image (nur 5.5.x, siehe ADR 0001) und `esp-idf-sbom`. Das gitleaks-Binary in der CI (Version plus SHA-256) wird bewusst von Hand aktualisiert.

## Docker in WSL2 installieren
Auf dem Entwicklungsrechner fehlt Docker. Zwei Wege: Docker Desktop mit WSL-Integration (Lizenzbedingungen für Firmenrechner beachten) oder Docker Engine direkt in WSL:
```
curl -fsSL https://get.docker.com | sudo sh
sudo usermod -aG docker $USER   # danach WSL neu starten (wsl --shutdown)
```
Ohne systemd in WSL den Dienst mit `sudo service docker start` starten oder in `/etc/wsl.conf` `[boot]` `systemd=true` setzen.
