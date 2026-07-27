# Remote-Debugging Setup (RPi4, aarch64)

Aktueller Stand: Raspberry Pi OS 64-bit (`arm64` / `aarch64`) auf dem Pi.

## Voraussetzungen

### Host (Entwicklungsrechner)
- `gdb-multiarch` installiert
- Cross-Toolchain vorhanden: `aarch64-rpi3-linux-gnu`
- Sysroot vorhanden: `~/toolchain/rpi/x-tools/aarch64-rpi3-linux-gnu/aarch64-rpi3-linux-gnu/sysroot`

### Pi (RPi4)
- SSH erreichbar über Hostname `wago` (IP: 172.29.233.1)
- Schreibrechte im Home-Verzeichnis (`/home/wago`)

Hinweis: `gdbserver` wird aus der Toolchain auf den Pi kopiert. Eine Installation via `apt` ist nicht zwingend nötig.

## VS-Code Workflow

1. Projekt bauen:
   - `Ctrl+Shift+B` (Task: **Rebuild (RPi4)**)

2. Debugging starten:
   - `F5`
   - Konfiguration: **Remote GDB Launch (RPi4)**

3. Was automatisch passiert (Pre-Launch):
   - Task **Copy executable (RPi4)** kopiert `build/hello` nach `~/hello`
   - Task **Copy gdbserver (RPi4)** kopiert `gdbserver` nach `~/gdbserver`
   - Script `scripts/start-rpi4-gdbserver.sh` startet auf dem Pi:
     - `gdbserver --once 0.0.0.0:1234 /home/wago/hello`

4. GDB verbindet sich mit `wago:1234` und hält bei `main` an (`stopAtEntry: true`).

## Wichtige Debug-Details

- In `launch.json` ist ein lokaler Sysroot gesetzt (`set sysroot .../sysroot`).
- Dadurch lädt GDB Systembibliotheken lokal und nicht langsam vom Zielsystem.

## Fehlerbehebung

### `unknown host wago`
- SSH-Config prüfen: `cat ~/.ssh/config`
- Alternativ direkt mit IP testen: `ssh wago@172.29.233.1`

### `scp: Permission denied` beim Kopieren von `hello` oder `gdbserver`
- Altes Ziel-File kann schreibgeschützt sein.
- Die Tasks bereinigen das automatisch mit `chmod u+w` + `rm -f`.

### Debug startet, aber bleibt lange bei "Reading ... from remote target"
- Prüfen, ob `set sysroot` in `launch.json` gesetzt ist.
- Ohne Sysroot lädt GDB Bibliotheken über das Netzwerk vom Pi.

### `unable to connect to wago:1234`
- Prüfen, ob `Start gdbserver (RPi4)` erfolgreich war.
- Prozessstatus prüfen:
  ```bash
  ssh wago "pgrep -x gdbserver && echo OK || echo NOT_RUNNING"
  ```

### Host-Key-Fehler nach Neuinstallation des Pi
```bash
ssh-keygen -R wago
ssh-keyscan -H wago >> ~/.ssh/known_hosts
```
