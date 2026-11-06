# Toolchain, build and CI (phase 2)

## One command for everything
```
tools/build.sh [--dev]
```
Builds the firmware in the ESP-IDF container (5.5.x, image pinned by digest in [tools/idf-image.env](../tools/idf-image.env)), writes the size report, runs the network gate and creates the SBOM. The CI calls exactly the same. Results are in `firmware/build/` (`firmware/build-dev/` for the developer build with the measuring commands).

All local checks the CI runs: `tools/test-all.sh`, then `tools/push.sh` pushes together with the results, and the CI skips the jobs that passed locally ([ADR 0019](adr/0019-teststrategie.md)).

Host tests (ASan + UBSan, warnings as errors): `make -C tests test`.
Local hooks: `pre-commit install` (also installs the `commit-msg` hook for Conventional Commits, [ADR 0022](adr/0022-versionen-releases.md)).

The image digest is also in `.devcontainer/devcontainer.json`; change both places together.

## CI gates ([ci.yml](../.github/workflows/ci.yml))
| Job | Checks |
|---|---|
| pre-commit | clang-format, line endings, large files, YAML, gitleaks (working tree) |
| host-tests | game core, save game, games, update check, text table with ASan/UBSan; tool tests (release tools, network gate, README facts, self-test, text guard, work time) |
| fuzz | the save game reader |
| static-analysis | cppcheck, XML report as an artefact |
| secret-scan | gitleaks over the whole git history |
| firmware | release build with `-Wall -Wextra -Werror` for our components, `idf.py size`, flash budget warning, network gate, SBOM and vulnerability check |
| simulator | all simulator tests with image comparison, 32-bit build, English layout check, icon and font pipelines reproduce the committed files |
| changes | filter: documentation, branding, assets, ADRs and the Renovate configuration skip the build and test jobs (pre-commit and secret-scan always run; tags and manual runs always run everything). Skipped jobs count as passed for required checks |
| release | only for a tag `v*`: binaries, SBOM and `SHA256SUMS` as a GitHub release |

All actions pinned by commit SHA, `permissions: contents: read` (only the release job has `write`). Renovate updates dependencies by pull request (see below).

## Network gate
[tools/network-gate.sh](../tools/network-gate.sh) fails on symbols from Wi-Fi/BT/lwIP/HTTP/MQTT/TLS and on URLs, host names and IP addresses in `strings`. Allowed hits are listed with a reason in [network-gate-allowlist.txt](../tools/network-gate-allowlist.txt). Version strings such as `5.5.5.1` can look like an IP address. It also checks the microphone lock ([ADR 0024](adr/0024-mikrofon-sperre.md)) and that the normal build has no developer commands.

## USB access from WSL2 (usbipd-win)
Windows (administrator PowerShell), board connected over USB-C:
```
winget install usbipd
usbipd list
usbipd bind --busid <BUSID>
usbipd attach --wsl --busid <BUSID>
```
In WSL `/dev/ttyACM0` appears. Each board needs its own `bind` once. After unplugging or a reset of the board (bootloader mode changes the USB ID) `attach` has to be repeated; the BUSID depends on the USB port: `usbipd.exe attach --wsl --busid $(usbipd.exe list | awk '/303a:1001/{print $1}')`.

## Branch protection for `main` (to be set up in the GitHub repository)
Settings → Rules → Rulesets (or Branches) for `main`:
- require a pull request before merging
- require status checks (job names including the emoji): `🧹 pre-commit`, `🧪 host-tests`, `🔍 static-analysis`, `🔐 secret-scan`, `🔧 firmware`
- block force pushes and deletion
- require a linear history

Also under Settings → Code security: Dependabot alerts (alerts only), secret scanning with push protection, and private vulnerability reporting. With GitHub Free these only take effect once the repository is public.

## Dependency updates (Renovate)
As in the other repositories: self-hosted Renovate through [renovate.yaml](../.github/workflows/renovate.yaml) (Fridays 02:00 UTC), configuration in [renovate.json](../renovate.json) with the preset `steled/renovate-config`. The repository secret `RENOVATE_TOKEN` (bot token) must be set. Renovate maintains GitHub Actions (SHA pins), pre-commit hooks (through a regex manager of its own, because they are SHA-pinned), the IDF image (5.5.x only, see ADR 0001) and `esp-idf-sbom`. The gitleaks binary in the CI (version plus SHA-256) is updated by hand on purpose.

## Installing Docker in WSL2
Two ways: Docker Desktop with WSL integration (mind the licence terms for company machines) or Docker Engine directly in WSL:
```
curl -fsSL https://get.docker.com | sudo sh
sudo usermod -aG docker $USER   # then restart WSL (wsl --shutdown)
```
Without systemd in WSL start the service with `sudo service docker start`, or set `[boot]` `systemd=true` in `/etc/wsl.conf`.
