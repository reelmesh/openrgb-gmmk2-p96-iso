#!/usr/bin/env bash
# Start the OpenRGB SDK bridge for the GMMK2 P96 ISO keyboard.
# The bridge exposes the keyboard as an OpenRGB SDK device on port 6742.
# OpenRGB must be launched with: openrgb --client 127.0.0.1:6742

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SERVER="${SCRIPT_DIR}/openrgb_gmmk2_sdk_server.py"
PORT=6742

# Make sure no stale instance is holding the port.
sudo fuser -k "${PORT}/tcp" >/dev/null 2>&1 || true

cd "${SCRIPT_DIR}"

# PYTHONPATH ensures the local openrgb_gmmk2_sdk_server module is importable
# when run directly.
export PYTHONPATH="${SCRIPT_DIR}${PYTHONPATH:+:${PYTHONPATH}}"

echo "Starting OpenRGB GMMK2 bridge on port ${PORT}..."
echo "Launch OpenRGB with: openrgb --client 127.0.0.1:${PORT}"
echo "Logs: /tmp/openrgb_gmmk2_bridge.log"
echo ""

# Run as root so the HID device can be opened.
exec sudo python3 -u "${SERVER}" > /tmp/openrgb_gmmk2_bridge.log 2>&1
