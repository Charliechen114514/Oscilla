#!/usr/bin/env bash
# setup_virtual_serial.sh
# Creates a socat virtual serial port pair for Oscilla testing.
#
# Usage:
#   ./setup_virtual_serial.sh          # Start PTY pair only
#   ./setup_virtual_serial.sh --sim    # Also launch the Python simulator
#
# After running:
#   Qt app  -> /tmp/ttyV0
#   Simulator -> /tmp/ttyV1

set -e

PORT_DIR="/tmp/oscilla_vserial"
APP_PORT="${PORT_DIR}/ttyV0"
SIM_PORT="${PORT_DIR}/ttyV1"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PYTHON="${SCRIPT_DIR}/.venv/bin/python"

# Clean up any previous instance
if [ -d "${PORT_DIR}" ]; then
    bash "${PORT_DIR}/cleanup.sh" 2>/dev/null || true
    rm -rf "${PORT_DIR}"
fi
mkdir -p "${PORT_DIR}"

echo "Starting socat virtual serial port pair..."

socat -d -d \
    PTY,link="${APP_PORT},raw,echo=0" \
    PTY,link="${SIM_PORT},raw,echo=0" \
    2>"${PORT_DIR}/socat.log" &
SOCAT_PID=$!

# Wait for symlinks to appear
for i in $(seq 1 10); do
    if [ -L "${APP_PORT}" ] && [ -L "${SIM_PORT}" ]; then
        break
    fi
    sleep 0.3
done

if [ ! -L "${APP_PORT}" ] || [ ! -L "${SIM_PORT}" ]; then
    echo "ERROR: socat failed to create PTY pair."
    echo "Check ${PORT_DIR}/socat.log"
    cat "${PORT_DIR}/socat.log"
    kill ${SOCAT_PID} 2>/dev/null
    exit 1
fi

# Make port symlinks accessible
chmod 666 "${APP_PORT}" 2>/dev/null || true
chmod 666 "${SIM_PORT}" 2>/dev/null || true

echo "Virtual serial ports created:"
echo "  Qt app:     ${APP_PORT} -> $(readlink ${APP_PORT})"
echo "  Simulator:  ${SIM_PORT} -> $(readlink ${SIM_PORT})"
echo "  socat PID:  ${SOCAT_PID}"
echo ""

# Create cleanup script
cat > "${PORT_DIR}/cleanup.sh" << CLEANUP
#!/bin/bash
# Kill socat and simulator processes for oscilla virtual serial
for pid in \$(ps aux | grep -E "socat.*oscilla_vserial|simulator.py.*ttyV1" | grep -v grep | awk '{print \$2}'); do
    kill \$pid 2>/dev/null
done
rm -rf ${PORT_DIR}
echo "Virtual serial ports cleaned up."
CLEANUP
chmod +x "${PORT_DIR}/cleanup.sh"

# Optionally launch simulator
if [ "$1" == "--sim" ]; then
    echo "Launching Python simulator..."
    "${PYTHON}" "${SCRIPT_DIR}/simulator.py" "${SIM_PORT}" --verbose &
    SIM_PID=$!
    echo "  Simulator PID: ${SIM_PID}"
    echo ""
    echo "In the Oscilla app, enter port name: ${APP_PORT}"
    echo ""
    echo "To stop: bash ${PORT_DIR}/cleanup.sh"

    # Wait for socat
    wait ${SOCAT_PID}
else
    echo "To start simulator manually:"
    echo "  ${PYTHON} ${SCRIPT_DIR}/simulator.py ${SIM_PORT} --verbose"
    echo ""
    echo "In the Oscilla app, enter port name: ${APP_PORT}"
    echo ""
    echo "To stop: bash ${PORT_DIR}/cleanup.sh"
    echo ""

    # Wait for socat
    wait ${SOCAT_PID}
fi
