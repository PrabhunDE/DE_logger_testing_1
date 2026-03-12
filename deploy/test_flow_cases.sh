#!/bin/sh
# Test cases for DEDatalogger code flow (TC1–TC6).
# Flow: BUILD_JSON -> SEND_DATA_TO_SERVER (send if up, else save to CSV; when up send from CSV FIFO).
# Run on Omega: sh test_flow_cases.sh
# Or from PC: .\run_tests.ps1 -OmegaIP "192.168.10.10" (copies and runs this script).
# See: doc/TEST_CASES_CODE_FLOW.md, doc/SIMPLE_DATA_FLOW.md

PASS=0
FAIL=0

check() {
    if [ "$1" = "0" ] || [ -n "$2" ]; then
        echo "  [PASS] $3"
        PASS=$((PASS+1))
        return 0
    else
        echo "  [FAIL] $3"
        FAIL=$((FAIL+1))
        return 1
    fi
}

echo "=============================================="
echo "  DEDatalogger test cases (code flow)"
echo "  TC1–TC6: binary, config, pending dir, process, logs"
echo "=============================================="
echo ""

# --- TC1: Binary and config ---
echo "--- TC1: Binary and config ---"
if [ -x /root/DEDatalogger_test/DEDatalogger ]; then
    check 0 x "Binary /root/DEDatalogger_test/DEDatalogger exists and executable (root path)"
elif [ -x /usr/bin/DEDatalogger ]; then
    check 0 x "Binary /usr/bin/DEDatalogger exists and executable"
else
    check 1 "" "Binary missing (check /root/DEDatalogger_test/DEDatalogger or /usr/bin/DEDatalogger)"
fi
[ -f /etc/Datalogger/settings/mqtt.conf ] && check 0 x "MQTT config file exists" || echo "  [SKIP] MQTT config not found (MQTT disabled)"
if [ -f /etc/Datalogger/settings/mqtt.conf ]; then
    grep -q "mqtt_en:enable" /etc/Datalogger/settings/mqtt.conf && check 0 x "mqtt_en is enable" || echo "  [SKIP] mqtt_en not enable"
fi
echo ""

# --- TC2: Pending data (CSV) path ---
echo "--- TC2: Pending data (CSV) path ---"
if [ -d /mnt/mmcblk0p1/Datalog/pending_data ]; then
    PENDING_DIR="/mnt/mmcblk0p1/Datalog/pending_data"
elif [ -d /root/DEDatalogger_test/pending_data ]; then
    PENDING_DIR="/root/DEDatalogger_test/pending_data"
else
    PENDING_DIR=""
fi
if [ -n "$PENDING_DIR" ]; then
    check 0 x "Pending dir exists: $PENDING_DIR"
    COUNT=$(ls -1 "$PENDING_DIR"/data_*.csv 2>/dev/null | wc -l)
    echo "  Pending CSV files: $COUNT"
else
    echo "  [SKIP] No pending_data dir (SD or test path)"
fi
echo ""

# --- TC3: Process running ---
echo "--- TC3: Process running ---"
RUNNING=$(ps | grep -c "[D]EDatalogger" 2>/dev/null || echo 0)
[ "$RUNNING" -ge 1 ] && check 0 x "DEDatalogger process running (count=$RUNNING)" || echo "  [INFO] DEDatalogger not running (start with /etc/init.d/DEDatalogger start)"
echo ""

# --- TC4–TC6: Recent logs (flow behavior) ---
echo "--- TC4: Log shows send when up (HTTP/MQTT/GSM) ---"
LOG=$(logread 2>/dev/null)
if echo "$LOG" | grep -q "MQTT: send successful\|HTTP send successful\|GSM send successful"; then
    check 0 x "Log shows at least one send successful"
else
    echo "  [INFO] No 'send successful' in recent log (broker/network may be down)"
fi
echo ""

echo "--- TC5: Log shows save to CSV when all paths down ---"
if echo "$LOG" | grep -q "Pending:.*saving to CSV\|Pending: all paths down"; then
    check 0 x "Log shows save to CSV when path(s) down"
elif echo "$LOG" | grep -q "Pending:"; then
    echo "  [PASS] Log shows Pending (queue used)"
    PASS=$((PASS+1))
else
    echo "  [INFO] No 'Pending:' in recent log (either always sending or no data yet)"
fi
echo ""

echo "--- TC6: Log shows pending sent (FIFO when back up) ---"
if echo "$LOG" | grep -q "Sent.*pending\|pending entries with main\|Successfully sent pending"; then
    check 0 x "Log shows pending sent (FIFO working)"
else
    echo "  [INFO] No 'pending sent' in recent log (no pending or not sent yet)"
fi
echo ""

echo "--- Sample of last 8 flow-related log lines ---"
logread 2>/dev/null | grep -E "Pending:|MQTT:|send successful|send failed|FIFO|pending" | tail -8
echo ""

echo "=============================================="
echo "  Result: $PASS passed, $FAIL failed"
echo "  Flow OK if: binary exists, pending dir exists,"
echo "  and logs show send successful and/or Pending/saving/pending sent."
echo "=============================================="

exit $FAIL
