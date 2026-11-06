# Setting up a development machine (Windows 11 + WSL2)

Goal: the same working state on another machine, with the board usable over USB. The commands have not been tested on a fresh machine; if something differs, check the tools' official documentation.

## 1. Windows (administrator PowerShell)
```
wsl --install -d Ubuntu-24.04
winget install --id Git.Git
winget install --id GitHub.cli
winget install --id Microsoft.VisualStudioCode
winget install usbipd
```
Restart, then start Ubuntu once and create a user. Install the "WSL" extension in VS Code.

## 2. Ubuntu (WSL)
Enable systemd so that Docker runs as a service: in `/etc/wsl.conf`
```
[boot]
systemd=true
```
then `wsl --shutdown` in PowerShell.
```
sudo apt update && sudo apt install -y git gh pre-commit python3-pip python3-venv make gcc
curl -fsSL https://get.docker.com | sudo sh
sudo usermod -aG docker $USER      # then wsl --shutdown and start again
gh auth login
git config --global user.name  "steled"
git config --global user.email "34886888+steled@users.noreply.github.com"
```

## 3. Clone the repository (in the WSL file system, not on NTFS)
```
mkdir -p ~/repos && cd ~/repos
git clone https://github.com/steled/kuboli.git
cd kuboli && pre-commit install   # pre-commit and commit-msg hooks (ADR 0022)
tools/build.sh        # first local build, should be green
make -C tests test
```
This is option B of ADR 0010 (native WSL file system, much faster).

For the simulator: `sudo apt install -y cmake ninja-build libsdl2-dev zlib1g-dev gcc-multilib libcairo2` (the same packages as the CI's simulator job).

## 4. Claude Code
Install Claude Code in WSL (https://docs.claude.com/en/docs/claude-code/setup), start `claude` in the repository and first write: "Read docs/STATUS.md and continue." Personal rules go into a local `CLAUDE.local.md` (git-ignored, loaded automatically); the shared rules are in [CONTRIBUTING.md](../CONTRIBUTING.md). Earlier sessions and memory are local to each machine and do not move along; the hand-over goes through [STATUS.md](STATUS.md).

## 5. Connecting the board
See [toolchain.md](toolchain.md) (usbipd). Note: on a reset the board may switch to bootloader mode and show up with another USB ID; repeat `usbipd attach` if needed (`usbipd attach --wsl --auto-attach --busid <BUSID>` helps). For a plain flash backup, `esptool` directly on Windows (`pip install esptool`) is more robust than the way through WSL.

**Serial recording** for board tests (no reset, with UTC time stamps): `~/.venvs/esptool/bin/python tools/serial-log.py /dev/ttyACM0 log.txt [seconds]`.
