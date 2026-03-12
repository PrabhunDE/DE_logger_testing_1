# Minimal config when "Device configuration not found"

If **DEDatalogger** fails with:
- `Failed to open file [filename -> /etc/Datalogger/peripheral.json]`
- `Device configuration not found! Please configure the device`

the Omega is missing the config files. The app **requires** at least **device.conf** to start. **peripheral.json** is recommended so peripherals (USB, relay, digital, RS232) are defined.

---

## Option 1: Configure via Web UI (recommended)

1. Open the Omega’s web interface in a browser: **http://&lt;Omega_IP&gt;** (e.g. http://192.168.10.10 or http://192.168.1.x).
2. Log in (default often **root** / **admin@123**).
3. Go to **Settings** (or equivalent) and set:
   - **Sampling interval** (e.g. 60 seconds)
   - **Device ID** (e.g. a short name for this logger)
4. Save. That creates **/etc/Datalogger/settings/device.conf**.
5. Optionally go to **Peripherals** and configure USB, relay, digital channels, RS232, then Save. That creates **/etc/Datalogger/peripheral.json**.
6. Start or restart DEDatalogger:  
   `/etc/init.d/DEDatalogger start`  
   or run:  
   `/usr/bin/DEDatalogger`

---

## Option 2: Create minimal config via SSH

If you cannot use the Web UI yet, create the config manually over **SSH** so DEDatalogger can at least start.

### 1. Create directories

```bash
mkdir -p /etc/Datalogger/settings
mkdir -p /etc/Datalogger/network
mkdir -p /etc/Datalogger/mb_devices
mkdir -p /etc/Datalogger/mb_database
```

### 2. Create device.conf (required)

This file is **required**. It must contain at least `interval` and `deviceid` in the form `key:value` (one per line).

```bash
cat > /etc/Datalogger/settings/device.conf << 'EOF'
interval:60
deviceid:40A36BC7ECB9
EOF
```

- **interval** – sampling interval in seconds (e.g. 60).
- **deviceid** – short ID for this device (e.g. **40A36BC7ECB9**, Omega01, Logger1). Use only letters, numbers, and dots.

### 3. Create peripheral.json (recommended)

This avoids "Failed to open file ... peripheral.json" and sets defaults for relay, USB, digital channels, and RS232.

```bash
cat > /etc/Datalogger/peripheral.json << 'EOF'
{
  "relay": { "status": "disable" },
  "usb": { "status": "disable", "port": "USB0" },
  "digital_ch0": { "status": "disable" },
  "digital_ch1": { "status": "disable" },
  "rs232": { "start_bit": "8", "stop_bit": "1", "parity": "N", "baudrate": "9600" }
}
EOF
```

You can change `"enable"` / `"disable"` and `"port"` later via the Web UI.

### 4. Run DEDatalogger

```bash
/usr/bin/DEDatalogger
```

Or start the service:

```bash
/etc/init.d/DEDatalogger start
```

---

## Summary

| File | Purpose |
|------|--------|
| **/etc/Datalogger/settings/device.conf** | **Required.** Contains `interval:&lt;seconds&gt;` and `deviceid:&lt;id&gt;`. |
| **/etc/Datalogger/peripheral.json** | Optional but recommended. Defines relay, USB, digital, RS232. |

After creating at least **device.conf** (and preferably **peripheral.json**), the "Device configuration not found" and peripheral.json errors should be resolved and DEDatalogger can start. Use the Web UI for full configuration (network, MQTT, HTTP, Modbus, etc.) when available.
