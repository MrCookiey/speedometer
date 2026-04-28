#!/bin/bash
# ============================================================
# Speedometer — Raspberry Pi 5 Setup Script
# Run: sudo bash scripts/setup-pi.sh
# ============================================================

set -e

echo "=== Speedometer Pi 5 Setup ==="

# 1. Enable SPI interface
echo "[1/4] Enabling SPI interface..."
sudo raspi-config nonint do_spi 0
echo "  SPI enabled. Reboot may be required."

# 2. Install build dependencies
echo "[2/4] Installing build dependencies..."
sudo apt-get update
sudo apt-get install -y g++ make cmake

# 3. Set up udev rules for SPI and GPIO access
echo "[3/4] Setting up udev rules..."
sudo bash -c 'cat > /etc/udev/rules.d/99-speedometer.rules << EOF
# Allow spi-dev access for speedometer
SUBSYSTEM=="spidev", MODE="0660", GROUP="spi"
SUBSYSTEM=="gpio", MODE="0660", GROUP="gpio"
EOF'

# Add current user to required groups
sudo usermod -aG spi,gpio $USER
echo "  Added user '$USER' to spi and gpio groups"
echo "  Log out and back in for group changes to take effect"

# 4. Build the project
echo "[4/4] Building speedometer..."
make clean 2>/dev/null || true
make

echo ""
echo "=== Setup Complete ==="
echo ""
echo "To run:"
echo "  sudo ./speedometer"
echo ""
echo "Or add user to groups and run without sudo:"
echo "  sudo usermod -aG spi,gpio $USER"
echo "  (log out/in after adding to groups)"
echo ""
echo "If SPI doesn't work, reboot:"
echo "  sudo reboot"
