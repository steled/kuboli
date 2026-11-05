# ADR 0022: Versionen und Releases

Status: akzeptiert (2026-10-24)

## Kontext
- Der Nutzer (2026-10-24): „Wir sollten noch SemVer-Commits und -Builds einbauen“, nach dem Vorbild von [steled/shopping-list](https://github.com/steled/shopping-list).
- Dort gibt es drei Bausteine:
  - Commitlint prüft Conventional Commits.
  - `auto-release` berechnet bei jedem Push auf `main` die nächste Version aus den Commits seit dem letzten Tag und setzt den Tag.
  - `release` baut die Artefakte und schreibt die Release-Notes, gruppiert nach Commit-Typ.
- Bei Kuboli ist das anders:
  - Die Firmware kommt per Kabel oder Karte auf ein Gerät ([ADR 0021](0021-updates.md)), nicht automatisch auf einen Server.
  - Die Runner-Minuten sind knapp ([ADR 0011](0011-toolchain-ci.md)); ein voller CI-Lauf kostet rund 23 Minuten.
  - Commits folgen schon heute Conventional Commits (CLAUDE.md Regel 4).

## Entscheidung (Nutzer, 2026-10-24)
- **Release bewusst, wenn wir ausliefern,** nicht bei jedem Push.
- **Die CI baut das Release beim Tag-Push.** Gewöhnliche Pushes bauen kein Release; der Release-Job läuft nur für `refs/tags/v*`.

## Umsetzung
- **Versionsregel** (`tools/next-version.sh`, wie `auto-release` im shopping-list):
  - `feat` → Minor.
  - `fix` und `perf` → Patch.
  - `!` oder `BREAKING CHANGE` → Major. Vor 1.0.0 steigt dabei nur die Minor-Version; 1.0.0 setzen wir mit Release 1.0 von Hand (Phasenplan).
  - Es zählen nur Commits, die `firmware/` ändern. Doku, Tests und Werkzeuge allein ergeben kein Release.
- **Commit-Prüfung** (`tools/check-commit-msg.sh`, `commit-msg`-Hook in pre-commit):
  - Typen wie in `commitlint.config.js` des shopping-list.
  - Betreff höchstens 100 Zeichen, Text nach einer Leerzeile.
  - Von git selbst erzeugte Nachrichten (`fixup!`, `Revert "…"`, `Merge …`) sind erlaubt.
  - Lokal statt in der CI: kein Node, keine Runner-Minuten. Einrichten mit `pre-commit install --hook-type commit-msg`.
- **Release** (`tools/release.sh [vX.Y.Z]`):
  1. Sauberer Stand auf `main`; die Version aus der Regel oder von Hand.
  2. CHANGELOG: `[Unreleased]` wird zu `[X.Y.Z] - Datum`.
  3. Den Beispiel-Spielstand der Version einfrieren und in den Test aufnehmen ([ADR 0021](0021-updates.md)).
  4. Ein Commit `chore(release): vX.Y.Z`.
  5. `tools/test-all.sh`, dann der Tag.
  6. Frisch bauen und prüfen, dass die Firmware die Version trägt. ESP-IDF liest die Version nur beim Konfigurieren.
  7. Gepusht wird erst nach Rückfrage: `tools/push.sh`, dann der Tag.
  8. Nach dem Release-Lauf der CI: `tools/verify-release.sh vX.Y.Z` vergleicht den lokalen Build mit `SHA256SUMS` des GitHub-Release. Liegt in `firmware/build` schon ein neuerer Stand, den Tag in einem **frischen Klon** bauen (`git clone`, `git checkout vX.Y.Z`, `tools/build.sh`) – nicht in einem Git-Worktree: dessen `.git` verweist ins Haupt-Repo, das der Build-Container nicht sieht, und die Firmware bekäme die Version „1“ (2026-11-05).
- **Bitgleiche Builds** (2026-11-03, beim Abschluss von Phase 11): `CONFIG_APP_REPRODUCIBLE_BUILD` nimmt Datum, Uhrzeit und Pfade aus der App; `SOURCE_DATE_EPOCH` (Commit-Zeit) legt `__DATE__`/`__TIME__` fest, die `main.c` als Rückfallwert für die Uhr nutzt. So sind der lokale Build und der der CI gleich, und die Firmware auf einem Gerät lässt sich gegen das GitHub-Release prüfen. Vorher (bis v0.11.1) unterschieden sie sich in 71 Byte Bauzeit. Neue Einstellungen in `sdkconfig.defaults` erreichen eine vorhandene lokale `sdkconfig` sonst nicht; `tools/container-build.sh` erzeugt sie deshalb neu, wenn die Voreinstellungen neuer sind.
- **Release-Notes** (`tools/release-notes.sh`): gruppiert in Breaking Changes, Features, Bug Fixes und Wartung, wie im shopping-list. Die CI schreibt sie ins GitHub-Release.
- **Artefakt:** Neben den `.bin`-Dateien liegen jetzt auch `ota_data_initial.bin` und `flash_args` darin. Seit den zwei App-Fächern braucht man sie für ein vollständiges Flashen.
- **Tests** (`tools/tests/test-release-tools.sh`, im Host-Test-Job): Ein Wegwerf-Repo mit festen Commits prüft:
  - die Versionsregel, also Patch, Minor, Major, vor und nach 1.0, nur Doku, nur Tests;
  - gute und schlechte Commit-Nachrichten;
  - die Gruppen der Release-Notes;
  - `verify-release.sh`: gleicher Build, abweichende App, abweichender Bootloader, fehlende Datei.

## Konsequenzen
- Jede Version auf einem Gerät hat einen Tag, einen CHANGELOG-Abschnitt und einen eingefrorenen Spielstand.
- Ein Release kostet einen vollen CI-Lauf, aber nur, wenn wir ausliefern.
