#!/bin/sh
# Run this script ON THE OMEGA (e.g. after: scp deploy-omega-root-test.sh root@<omega-ip>:/root/)
# 1. Stops the DEDatalogger service so it doesn't conflict with the test binary
# 2. Creates /root/DEDatalogger_test for temporary testing
# 3. You then copy the test binary and run it from /root/DEDatalogger_test

set -e

TEST_DIR="/root/DEDatalogger_test"
INIT_SCRIPT="/etc/init.d/DEDatalogger"

echo "=== DEDatalogger temporary test setup (root/---) ==="

# Stop DEDatalogger service so the script does not run
if [ -f "$INIT_SCRIPT" ]; then
    echo "Stopping DEDatalogger service..."
    $INIT_SCRIPT stop 2>/dev/null || true
    echo "DEDatalogger stopped."
else
    echo "No $INIT_SCRIPT found (service not installed)."
fi

# Ensure test directory exists
mkdir -p "$TEST_DIR"
mkdir -p "$TEST_DIR/pending_data"
echo "Test directory ready: $TEST_DIR"

echo ""
echo "Next steps:"
echo "  1. From your PC, copy the test binary (built with ROOT_TEST_DEPLOY):"
echo "     scp build/bin/DEDatalogger root@<OMEGA_IP>:$TEST_DIR/"
echo "  2. On Omega, run the test binary:"
echo "     chmod +x $TEST_DIR/DEDatalogger"
echo "     $TEST_DIR/DEDatalogger"
echo "  3. To restart the normal DEDatalogger service later:"
echo "     /etc/init.d/DEDatalogger start"
echo ""
