#!/bin/bash
# Build (if binary exists or Docker available) and deploy DEDatalogger to Omega for testing.
# Usage: OMEGA_IP=192.168.1.100 ./build_and_deploy_to_omega.sh
#    or: ./build_and_deploy_to_omega.sh 192.168.1.100
#
# Prerequisites:
# - Binary at DEDatalogger/Debug/DEDatalogger (from Eclipse build) OR
# - Docker + make (run from DE-Datalogger root: ./build-docker.sh then use DEDatalogger/Debug/DEDatalogger)
# - ssh/scp access to root@OMEGA_IP

set -e
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DE_DATALOGGER_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
OMEGA_IP="${OMEGA_IP:-$1}"
TEST_DIR="/root/DEDatalogger_test"
BINARY=""

# Find binary (Eclipse or Docker build output)
for candidate in \
    "$DE_DATALOGGER_ROOT/DEDatalogger/Debug/DEDatalogger" \
    "$DE_DATALOGGER_ROOT/Debug/DEDatalogger" \
    "$DE_DATALOGGER_ROOT/build/bin/DEDatalogger"; do
    if [ -f "$candidate" ]; then
        BINARY="$candidate"
        break
    fi
done

if [ -z "$BINARY" ]; then
    echo "No DEDatalogger binary found."
    echo "Build the project first:"
    echo "  1. In Eclipse: open DEDatalogger project, add preprocessor define ROOT_TEST_DEPLOY, build (Debug)."
    echo "  2. Or with Docker: cd $DE_DATALOGGER_ROOT && ./build-docker.sh"
    echo "Then run this script again with OMEGA_IP set."
    echo "  Example: OMEGA_IP=192.168.1.100 $0"
    exit 1
fi

echo "Using binary: $BINARY"

if [ -z "$OMEGA_IP" ]; then
    echo "Set Omega IP to deploy:"
    echo "  OMEGA_IP=192.168.1.100 $0"
    echo "  or: $0 192.168.1.100"
    exit 1
fi

USR_BIN="/usr/bin/DEDatalogger"
INIT_SCRIPT="$SCRIPT_DIR/init.d/DEDatalogger"

echo "=== Stopping DEDatalogger on Omega and preparing $TEST_DIR ==="
ssh "root@$OMEGA_IP" "mkdir -p $TEST_DIR/pending_data; mkdir -p /usr/bin; /etc/init.d/DEDatalogger stop 2>/dev/null; killall DEDatalogger 2>/dev/null; true"

echo "=== Copying binary to Omega (test path and /usr/bin) ==="
scp "$BINARY" "root@$OMEGA_IP:$TEST_DIR/DEDatalogger"
scp "$BINARY" "root@$OMEGA_IP:$USR_BIN"

echo "=== Making executable ==="
ssh "root@$OMEGA_IP" "chmod +x $TEST_DIR/DEDatalogger $USR_BIN"

# Install and enable autoboot init script
if [ -f "$INIT_SCRIPT" ]; then
    echo "=== Installing init script (autostart on boot) ==="
    scp "$INIT_SCRIPT" "root@$OMEGA_IP:/etc/init.d/DEDatalogger"
    ssh "root@$OMEGA_IP" "chmod +x /etc/init.d/DEDatalogger && /etc/init.d/DEDatalogger enable"
    echo "DEDatalogger enabled to start automatically on Omega boot."
else
    echo "Note: init.d/DEDatalogger not found; skipping autoboot install."
fi

echo ""
echo "Done. On Omega run: $TEST_DIR/DEDatalogger (manual) or $USR_BIN (service)."
echo "Autoboot: enabled. Start now: ssh root@$OMEGA_IP '/etc/init.d/DEDatalogger start'"
