#!/bin/sh
# Manual check script – run on Omega to verify MQTT config, network, and app.
# Copy to Omega and run: sh check_mqtt_manual.sh
# Or from PC: ssh root@OMEGA_IP "sh -s" < check_mqtt_manual.sh

echo "=== 1. MQTT config (/etc/Datalogger/settings/mqtt.conf) ==="
if [ -f /etc/Datalogger/settings/mqtt.conf ]; then
    cat /etc/Datalogger/settings/mqtt.conf
else
    echo "FILE NOT FOUND - MQTT will be disabled."
fi

echo ""
echo "=== 2. Broker URL/port from config (for route test) ==="
MQTT_URL=""
MQTT_PORT=""
[ -f /etc/Datalogger/settings/mqtt.conf ] && \
    MQTT_URL=$(grep -E "^mqtt_url:" /etc/Datalogger/settings/mqtt.conf | sed 's/^mqtt_url://;s/^ *//;s/ *$//') && \
    MQTT_PORT=$(grep -E "^mqtt_port:" /etc/Datalogger/settings/mqtt.conf | sed 's/^mqtt_port://;s/^ *//;s/ *$//')
echo "Broker URL: ${MQTT_URL:- (empty)}"
echo "Broker port: ${MQTT_PORT:- (empty)}"

echo ""
echo "=== 3. Route to broker (which interface is used) ==="
if [ -n "$MQTT_URL" ]; then
    # Remove port if present (e.g. host:1883)
    BROKER_IP=$(echo "$MQTT_URL" | sed 's/:.*//')
    if [ -n "$BROKER_IP" ]; then
        echo "ip route get $BROKER_IP"
        ip route get "$BROKER_IP" 2>/dev/null || echo "Route lookup failed."
    else
        echo "Could not get broker IP from URL."
    fi
else
    echo "No broker URL in config, skipping."
fi

echo ""
echo "=== 4. DEDatalogger process(es) ==="
ps | grep -E "[D]EDatalogger" || echo "No DEDatalogger process running."

echo ""
echo "=== 5. Recent MQTT log lines (logread) ==="
logread 2>/dev/null | grep -i mqtt | tail -20
echo "(end of MQTT log lines)"

echo ""
echo "=== Done. To run DEDatalogger manually in foreground (see MQTT logs live): ==="
echo "  /etc/init.d/DEDatalogger stop"
echo "  killall DEDatalogger 2>/dev/null"
echo "  /usr/bin/DEDatalogger"
echo "(Ctrl+C to stop; then: /etc/init.d/DEDatalogger start)"
