#!/usr/bin/env bash
set -euo pipefail

REMOTE_HOST="${1:-RPi4}"
REMOTE_USER="${2:-rpi4}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SERVICE_FILE="${SCRIPT_DIR}/webrelais.service"
REMOTE_TMP="/home/${REMOTE_USER}/webrelais.service"
REMOTE_BIN="/home/${REMOTE_USER}/webrelais"
REMOTE_LIB="/home/${REMOTE_USER}/lib/libpigpio.so.1"

if [[ ! -f "${SERVICE_FILE}" ]]; then
    echo "Service-Datei nicht gefunden: ${SERVICE_FILE}"
    exit 1
fi

if ! ssh "${REMOTE_HOST}" "test -x '${REMOTE_BIN}'" >/dev/null 2>&1; then
    echo "Hinweis: ${REMOTE_BIN} nicht gefunden oder nicht ausführbar."
    echo "Bitte zuerst den Task 'Copy executable (RPi4)' ausführen."
fi

if ! ssh "${REMOTE_HOST}" "test -f '${REMOTE_LIB}'" >/dev/null 2>&1; then
    echo "Hinweis: Runtime-Library fehlt: ${REMOTE_LIB}"
    echo "Bitte zuerst den Task 'Copy executable (RPi4)' ausführen."
fi

echo "Installiere systemd-Service auf ${REMOTE_HOST} ..."
scp "${SERVICE_FILE}" "${REMOTE_USER}@${REMOTE_HOST}:${REMOTE_TMP}"

if ! ssh -t "${REMOTE_HOST}" "sudo -n true" >/dev/null 2>&1; then
    echo "sudo ohne Passwort ist auf ${REMOTE_HOST} nicht verfügbar."
    echo "Bitte einmalig interaktiv ausführen:"
    echo "  ssh -t ${REMOTE_HOST} 'sudo true'"
    echo "oder NOPASSWD für den User konfigurieren."
fi

ssh -t "${REMOTE_HOST}" "sudo install -m 0644 '${REMOTE_TMP}' /etc/systemd/system/webrelais.service && rm -f '${REMOTE_TMP}' && sudo systemctl daemon-reload && sudo systemctl enable webrelais.service && sudo systemctl restart webrelais.service && sudo systemctl --no-pager --full status webrelais.service | sed -n '1,20p'"

echo
echo "Autostart ist aktiv. Nützliche Befehle auf dem Pi:"
echo "  sudo systemctl status webrelais.service"
echo "  sudo systemctl restart webrelais.service"
echo "  sudo journalctl -u webrelais.service -f"
