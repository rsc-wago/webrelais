#!/bin/bash
# =============================================================================
# install_pigpio.sh
# Builds and installs pigpio from source for Raspberry Pi OS 64-bit (aarch64)
#
# Usage:
#   chmod +x scripts/install_pigpio.sh
#   sudo ./scripts/install_pigpio.sh
# =============================================================================

set -e

PIGPIO_REPO="https://github.com/joan2937/pigpio.git"
BUILD_DIR="/tmp/pigpio_build"

echo "========================================"
echo " pigpio – Install from source"
echo " Target: /usr/local"
echo "========================================"

# Check for required tools
for tool in git make gcc; do
    if ! command -v "$tool" &>/dev/null; then
        echo "[ERROR] '$tool' not found. Installing build tools..."
        apt-get install -y build-essential git
        break
    fi
done

echo "[1/4] Cloning pigpio repository..."
rm -rf "$BUILD_DIR"
git clone --depth 1 "$PIGPIO_REPO" "$BUILD_DIR"

echo "[2/4] Building pigpio..."
cd "$BUILD_DIR"
make -j"$(nproc)"

echo "[3/4] Installing pigpio to /usr/local..."
make install

echo "[4/4] Updating shared library cache..."
ldconfig

echo ""
echo "[OK] pigpio installed successfully!"
echo "     Header:  /usr/local/include/pigpio.h"
echo "     Library: /usr/local/lib/libpigpio.so"
echo ""
echo "You can now build the project:"
echo "  cmake -S . -B build && cmake --build build --parallel"
