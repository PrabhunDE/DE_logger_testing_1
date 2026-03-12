#!/bin/sh
# Test flow manually: verify "send if up, else save to CSV; when up send from CSV FIFO".
# Run on Omega: sh test_flow_manual.sh
# Or from PC: ssh root@OMEGA_IP "sh -s" < test_flow_manual.sh
# See: doc/SIMPLE_DATA_FLOW.md

PASS=0
FAIL=0

check() {
    if [ "$1" = "0" ] || [ -n "$2" ]; then
        echo "  [OK] $3"
        PASS=$((PASS+1))
        return 0
    else
        echo "  [FAIL] $3"
        FAIL=$((FAIL+1))
        return 1
    fi
}

echo "=============================================="
echo "  DEDatalogger flow test (manual)"
echo "  Flow: data -> send if up, else save CSV -> when up send CSV FIFO"
echo "=============================================="
echo ""

echo "--- 1. Binary and config ---"
[ -x /usr/bin/DEDatalogger ] && check 0 x "Binary /usr/bin/DEDatalogger exists and executable" || check 1 "" "Binary /usr/bin/DEDatalogger missing or not executable"
[ -f /etc/Datalogger/settings/mqtt.conf ] && check 0 x "MQTT config file exists" || echo "  [SKIP] MQTT config not found (MQTT disabled)"
if [ -f /etc/Datalogger/settings/mqtt.conf ]; then
    grep -q "mqtt_en:enable" /etc/Datalogger/settings/mqtt.conf && check 0 x "mqtt_en is enable" || echo "  [SKIP] mqtt_en not enable"
fi
echo ""

echo "--- 2. Pending data (CSV) path ---"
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

echo "--- 3. Process ---"
RUNNING=$(ps | grep -c "[D]EDatalogger" 2>/dev/null || echo 0)
[ "$RUNNING" -ge 1 ] && check 0 x "DEDatalogger process running (count=$RUNNING)" || echo "  [INFO] DEDatalogger not running (start with /etc/init.d/DEDatalogger start)"
echo ""

echo "--- 4. Recent logs: flow behavior ---"
LOG=$(logread 2>/dev/null)
# Flow: when send fails we should see "Pending" or "saving to CSV"
if echo "$LOG" | grep -q "Pending:.*saving to CSV\|Pending: all paths down"; then
    check 0 x "Log shows 'save to CSV' when path(s) down (flow OK)"
elif echo "$LOG" | grep -q "Pending:"; then
    echo "  [OK] Log shows Pending (queue used)"
    PASS=$((PASS+1))
else
    echo "  [INFO] No 'Pending:' in recent log (either always sending or no data yet)"
fi
# When send works we should see send successful
if echo "$LOG" | grep -q "MQTT: send successful\|HTTP send successful\|GSM send successful"; then
    check 0 x "Log shows at least one send successful (flow OK)"
else
    echo "  [INFO] No 'send successful' in recent log (broker/network may be down)"
fi
# FIFO: when pending is sent
if echo "$LOG" | grep -q "Sent.*pending\|pending entries with main\|Successfully sent pending"; then
    check 0 x "Log shows pending sent (FIFO working)"
else
    echo "  [INFO] No 'pending sent' in recent log (no pending or not sent yet)"
fi
echo ""

echo "--- 5. Sample of last 8 flow-related log lines ---"
logread 2>/dev/null | grep -E "Pending:|MQTT:|send successful|send failed|FIFO|pending" | tail -8
echo ""

echo "=============================================="
echo "  Result: $PASS check(s) passed, $FAIL failed"
echo "  Flow is working if: binary exists, pending dir exists,"
echo "  and logs show either 'send successful' or 'Pending/saving to CSV'."
echo "=============================================="
