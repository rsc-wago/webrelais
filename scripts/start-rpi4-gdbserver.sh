#!/usr/bin/env bash
set -euo pipefail

REMOTE="RPi4"
REMOTE_PROGRAM="/home/rpi4/webrelais"
REMOTE_GDBSERVER="/home/rpi4/gdbserver"
REMOTE_LIB_DIR="/home/rpi4/lib"
PORT="1234"
PID_FILE="/tmp/rpi4-gdbserver-ssh.pid"
LOG_FILE="/tmp/rpi4-gdbserver-ssh.log"

# Alte lokale SSH-Hülle beenden
if [[ -f "$PID_FILE" ]]; then
    old_pid="$(cat "$PID_FILE" 2>/dev/null || true)"
    if [[ -n "${old_pid}" ]] && kill -0 "$old_pid" 2>/dev/null; then
        kill "$old_pid" 2>/dev/null || true
        sleep 1
    fi
    rm -f "$PID_FILE"
fi

# Alte Remote-Instanz beenden
ssh "$REMOTE" "pkill -x gdbserver >/dev/null 2>&1 || true; pkill -x webrelais >/dev/null 2>&1 || true" >/dev/null 2>&1 || true

# Remote gdbserver ausführbar machen
ssh "$REMOTE" "chmod +x '$REMOTE_GDBSERVER'" >/dev/null 2>&1 || true

# Prüfen ob das Zielprogramm vorhanden ist
if ! ssh "$REMOTE" "test -x '$REMOTE_PROGRAM'" >/dev/null 2>&1; then
    echo "Remote Programm nicht gefunden/ausführbar: $REMOTE_PROGRAM"
    echo "Bitte zuerst Task 'Copy executable (RPi4)' ausführen."
    exit 1
fi

if ! ssh "$REMOTE" "test -f '$REMOTE_LIB_DIR/libpigpio.so.1'" >/dev/null 2>&1; then
    echo "Remote Runtime-Library fehlt: $REMOTE_LIB_DIR/libpigpio.so.1"
    echo "Bitte zuerst Task 'Copy executable (RPi4)' ausführen."
    exit 1
fi

# Neue Remote-Instanz über SSH im Hintergrund starten (sudo für pigpio-Rechte)
nohup ssh -n "$REMOTE" "sudo -n env LD_LIBRARY_PATH='$REMOTE_LIB_DIR':\$LD_LIBRARY_PATH '$REMOTE_GDBSERVER' --once 0.0.0.0:${PORT} '$REMOTE_PROGRAM'" >"$LOG_FILE" 2>&1 &
echo $! > "$PID_FILE"

# Kurz warten und per Prozessstatus prüfen (ohne den GDB-Port aktiv zu berühren)
for _ in 1 2 3 4 5; do
    if ssh "$REMOTE" "pgrep -x gdbserver >/dev/null 2>&1" >/dev/null 2>&1; then
        echo "gdbserver läuft auf ${REMOTE}:${PORT}"
        exit 0
    fi
    sleep 1
done

echo "gdbserver konnte nicht bestätigt werden. Letzte SSH-Ausgabe:"
tail -20 "$LOG_FILE" 2>/dev/null || true
echo "Hinweis: Falls dort 'sudo: a password is required' steht, auf dem Pi für den User eine NOPASSWD-Regel für gdbserver setzen."
exit 1
