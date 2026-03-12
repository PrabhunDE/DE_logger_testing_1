# DEDatalogger test run verification (Omega)

## Run command on Omega

```bash
/root/DEDatalogger_test/DEDatalogger
```

## Verification (done via SSH)

1. **Process running**  
   - `/root/DEDatalogger_test/DEDatalogger` was running (PID 3631).

2. **Pending data init**  
   - `/root/DEDatalogger_test/pending_data/` exists.  
   - `index.dat` present → `init_pending_data_queue()` ran (ROOT_TEST_DEPLOY path).

3. **Startup flow (as observed)**  
   - Config: SD card check → config load (peripheral.json missing is OK).  
   - State machine: `DEVICE_STATE_INIT` → `READ_CONFIG` → `INIT_INTERFACES` → `INIT_EXTERNAL_CMD_HANDLERS` → `INIT_NETWORK` → `START_TIMERS` → `READ_MB_SLAVES`.  
   - NTP: failed (no DNS); time from MCP7940 RTC.  
   - Modbus: connect to slaves (1, 64) → timeout if no devices (expected).

4. **Pending data flow (OR condition)**  
   - When **internet down OR MQTT down** (either one): `add_to_pending_queue()` appends `data_<id>.csv` in `pending_data/` (CSV: timestamp + JSON).  
   - When **either is up**: `process_pending_queue()` sends pending data **oldest first (FIFO)**.

## How to confirm pending-data path

- Disconnect Ethernet/Wi‑Fi and ensure MQTT is down (or broker unreachable).  
- Let the device collect and try to send (e.g. after sampling interval).  
- Check for new files:  
  `ls -la /root/DEDatalogger_test/pending_data/`  
  → expect `data_*.csv` when sends are queued.  
- Reconnect network / MQTT; on next send attempt the app should process the queue (oldest first) and remove files after successful send.

## Notes

- Test build uses **MQTT without SSL** (plain `mqtt://`).  
- Pending path for this test: `/root/DEDatalogger_test/pending_data` (not SD card).
