#!/bin/sh
# Run this on the Omega (e.g. ssh root@<omega-ip> then run this script)
# to stop DEDatalogger and prepare /root/DEDatalogger_test for temporary testing.
# Then copy your test binary and run: /root/DEDatalogger_test/DEDatalogger

set -e

echo "=== Stopping DEDatalogger service ==="
if [ -f /etc/init.d/DEDatalogger ]; then
    /etc/init.d/DEDatalogger stop
    echo "DEDatalogger stopped."
else
    echo "No /etc/init.d/DEDatalogger found (not installed or different path)."
fi

# Kill any running DEDatalogger process (in case stop did not)
if pidof DEDatalogger >/dev/null 2>&1; then
    killall DEDatalogger 2>/dev/null || true
    sleep 1
    killall -9 DEDatalogger 2>/dev/null || true
    echo "Killed any running DEDatalogger process."
fi

echo ""
echo "=== Preparing /root/DEDatalogger_test for temporary testing ==="
mkdir -p /root/DEDatalogger_test
mkdir -p /root/DEDatalogger_test/pending_data
echo "Created /root/DEDatalogger_test and /root/DEDatalogger_test/pending_data"

echo ""
echo "=== Next steps ==="
echo "1. From your PC, copy the test binary (built with ROOT_TEST_DEPLOY):"
echo "   scp build/bin/DEDatalogger root@<OMEGA_IP>:/root/DEDatalogger_test/"
echo ""
echo "2. On Omega, run the test binary:"
echo "   /root/DEDatalogger_test/DEDatalogger"
echo ""
echo "3. To restart the normal DEDatalogger service when done testing:"
echo "   /etc/init.d/DEDatalogger start"
echo ""
