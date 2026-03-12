#!/bin/sh
# Run this on the Omega after copying DEDatalogger to /root/DEDatalogger_test/
# Usage: sh omega_run_test.sh

BIN="/root/DEDatalogger_test/DEDatalogger"

if [ ! -x "$BIN" ]; then
    echo "Error: $BIN not found or not executable."
    echo "Copy the binary first: scp build/bin/DEDatalogger root@<OMEGA_IP>:/root/DEDatalogger_test/"
    exit 1
fi

echo "Running test binary from /root/DEDatalogger_test (pending_data under same dir or SD)..."
exec "$BIN"
