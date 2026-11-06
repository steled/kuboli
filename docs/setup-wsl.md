# Einrichtung des Entwicklungslaptops (Windows 11 + WSL2)

Ziel: derselbe Arbeitsstand wie auf dem Hauptrechner, Board per USB nutzbar. Die Befehle sind nicht auf einem frischen Rechner getestet; bei Abweichungen bitte die offizielle Doku der jeweiligen Tools prüfen.

## 1. Windows-Seite (Administrator-PowerShell)
```
wsl --install -d Ubuntu-24.04
winget install --id Git.Git
winget install --id GitHub.cli
winget install --id Microsoft.VisualStudioCode
winget install usbipd
```
Neustart, dann Ubuntu einmal starten und Benutzer anlegen. In VS Code die Erweiterung „WSL“ installieren.

## 2. Ubuntu (WSL)
Systemd aktivieren, damit Docker als Dienst läuft: in `/etc/wsl.conf`
```
[boot]
systemd=true
```
danach in PowerShell `wsl --shutdown`.
```
sudo apt update && sudo apt install -y git gh pre-commit python3-pip python3-venv make gcc
curl -fsSL https://get.docker.com | sudo sh
sudo usermod -aG docker $USER      # danach wsl --shutdown, neu starten
gh auth login                       # GitHub-Account steled
git config --global user.name  "steled"
git config --global user.email "34886888+steled@users.noreply.github.com"
```

## 3. Repo klonen (im WSL-Dateisystem, nicht auf NTFS)
```
mkdir -p ~/repositories/github && cd ~/repositories/github
git clone https://github.com/steled/kuboli.git
cd kuboli && pre-commit install   # pre-commit- und commit-msg-Hook (ADR 0022)
tools/build.sh        # erster lokaler Build, sollte grün sein
make -C tests test
```
Auf dem Laptop gilt damit Option B aus ADR 0010 (natives WSL-Dateisystem, deutlich schneller).

## 4. Claude Code
Claude Code in WSL installieren (Anleitung: https://docs.claude.com/en/docs/claude-code/setup), im Repo `claude` starten und als Erstes schreiben: „Lies CLAUDE.md und docs/STATUS.md und mach bei Phase 3 weiter.“ Frühere Sitzungen und Memory liegen lokal pro Rechner und werden nicht übertragen; die Übergabe läuft über [STATUS.md](STATUS.md).

## 5. Board anschließen (Phase 3)
Siehe [toolchain.md](toolchain.md) (usbipd). Hinweis: Das Board wechselt beim Reset in den Bootloader-Modus und meldet sich dabei mit anderer USB-ID; `usbipd attach` ggf. wiederholen (`usbipd attach --wsl --auto-attach --busid <BUSID>` hilft). Für das reine Flash-Backup ist alternativ `esptool` direkt unter Windows (`pip install esptool`) robuster als der Umweg über WSL.

**Serielle Aufzeichnung** für Board-Tests (ohne Reset, mit UTC-Zeitstempeln): `~/.venvs/esptool/bin/python tools/serial-log.py /dev/ttyACM0 log.txt [Sekunden]`.
