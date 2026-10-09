# Toolchain, Build und CI (Phase 2)

## Ein Befehl für alles
```
tools/build.sh
```
Baut die Firmware im ESP-IDF-Container (v5.5.5, Image per Digest gepinnt in [tools/idf-image.env](../tools/idf-image.env)), erzeugt Größenbericht, führt das Netzwerk-Gate aus und erstellt die SBOM. Die CI ruft exakt dasselbe auf. Ergebnisse liegen in `firmware/build/`.

Host-Tests (ASan + UBSan, Warnungen als Fehler): `make -C tests test`.
Hooks lokal: `pre-commit install`.

Der Image-Digest steht zusätzlich in `.devcontainer/devcontainer.json`; beide Stellen gemeinsam ändern.

## CI-Gates ([ci.yml](../.github/workflows/ci.yml))
| Job | Prüft |
|---|---|
| pre-commit | clang-format, Zeilenenden, große Dateien, YAML, gitleaks (Arbeitsbaum) |
| host-tests | `pet_core`/`storage` mit ASan/UBSan |
| static-analysis | cppcheck, XML-Report als Artefakt |
| secret-scan | gitleaks über die gesamte Git-Historie |
| firmware | Release-Build mit `-Wall -Wextra -Werror` für eigene Komponenten, `idf.py size`, Flash-Budget-Warnung, Netzwerk-Gate, SBOM + Schwachstellenprüfung |
| release | nur bei Tag `v*`: Binärdateien, SBOM und `SHA256SUMS` als GitHub-Release |

Alle Actions per Commit-SHA gepinnt, `permissions: contents: read` (nur der Release-Job hat `write`). Dependabot aktualisiert Actions und pre-commit-Hooks per Pull Request.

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
- Status-Checks verlangen: `pre-commit`, `host-tests`, `static-analysis`, `secret-scan`, `firmware`
- Force-Push und Löschen verbieten
- Lineare Historie verlangen
Zusätzlich unter Settings → Code security: Dependabot alerts, Secret scanning mit Push Protection und Private Vulnerability Reporting aktivieren.
