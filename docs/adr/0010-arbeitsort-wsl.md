# ADR 0010: Arbeitsort: WSL2 auf NTFS-Laufwerk

Status: akzeptiert (2026-10-09)

## Kontext
Repo liegt unter /mnt/f/Repositories (Windows-Laufwerk F:, NTFS), erreichbar über Symlink ~/repositories.

## Optionen
A: auf NTFS bleiben; B: ins native WSL-Dateisystem

## Entscheidung
Option A. Builds und Git sind langsamer, bewusst akzeptiert. USB-Zugriff aufs Board über usbipd-win.

## Konsequenzen
Wechsel ins WSL-Dateisystem später möglich (neuer ADR). Der Ordner heißt noch nicht überall `kuboli` (Umbenennung blockiert, siehe Prompt Abschnitt 0).
