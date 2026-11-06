# ADR 0010: Where to work: WSL2

Status: accepted (2026-10-09), option B since 2026-10-18

## Context
At first the repository lay on a Windows drive (NTFS), reached from WSL2.

## Options
A: stay on NTFS; B: move into the native WSL file system

## Decision
Option A at first: builds and git are slower, accepted on purpose. USB access to the board through usbipd-win. Since 2026-10-18 option B (the repository in the WSL file system, `~/repos/kuboli`): much faster builds; after the move the scripts lost their execute bits, fixed with `core.fileMode=true` and the modes from git.

## Consequences
Setting up another machine: [setup-wsl.md](../setup-wsl.md).
