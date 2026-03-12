# Why Irradiation sensor (or other Modbus float) shows "0.00"

When the datalogger fetches data from a sensor via Modbus RTU and the JSON shows **"100": "0.00"**, **"101": "0.00"**, **"103": "0.00"**, the keys **100**, **101**, **103** are the **Modbus register addresses** (starting_address) for each parameter. The value is coming from a **float** (FLOAT32) read. Possible causes:

---

## 1. Modbus read failed (most common)

- The code only updates the value when **the Modbus read succeeds** (`rc != -1`). If the read **fails** (timeout, no response, wrong address), the value is **never written** and stays **0.0** (initialized with `calloc`).
- So **"0.00" often means the read to that register failed**, not that the sensor sent 0.

**Check:**

- **Wiring:** RS485 A/B and GND correct; termination if required.
- **Slave ID:** Matches the sensor (e.g. 100). In JSON, `"slave_id": 100` is the Modbus slave address.
- **Register addresses:** The config must use the correct **starting_address** for each parameter. For this sensor, registers **100**, **101**, **103** are the Modbus register addresses. Wrong address → no valid response → read fails → 0.00.
- **Function code:** Holding registers = **0x03** (read registers), input registers = **0x04** (read input registers). Sensor manual will say which to use.
- **Baud rate, parity, stop bits:** Must match the sensor.

**Logs:** On the Omega, `logread` or running DEDatalogger in the foreground may show "Failed to connect to slave" or timeouts when the read fails.

---

## 2. Sensor really sending zero

- Irradiance can be **0** at night or when the sensor is covered. So 0.00 can be valid.
- If you expect non‑zero (e.g. daylight), rule out cause 1 first (connection and config).

---

## 3. Wrong float byte/word order

- FLOAT32 uses **two** 16‑bit Modbus registers. Different devices use different **byte/word order** (e.g. AB CD, DC BA, CD AB, BA DC).
- The code uses **`modbus_get_float(rxBuff)`** (one fixed order). If the sensor uses another order, the same two registers can decode to **0.0** or nonsense.
- **Fix:** If the sensor manual specifies a different order, the code would need to use the matching variant: `modbus_get_float_abcd`, `modbus_get_float_dcba`, `modbus_get_float_badc`, or `modbus_get_float_cdab` (from libmodbus). Today the firmware uses only `modbus_get_float`; adding a configurable float order per device/register would require a firmware change.

---

## 4. Wrong data type in config

- If the sensor sends **integer** (e.g. irradiance × 100) but the device is configured as **FLOAT32**, the two registers can decode to 0.0 or wrong values.
- Check the sensor manual: register 100/101/103 might be **INT16**, **UINT16**, or **INT32** (with a scale), not float. In that case, set the parameter **data_type** to the correct type (and scale in your app if needed).

---

## Quick checklist

| Check | Action |
|-------|--------|
| Read success | Confirm no "Failed to connect to slave" / timeout in logs; try reading one register with a Modbus tool. |
| Slave ID | Must match sensor (e.g. 100). |
| Addresses 100, 101, 103 | Match sensor manual (holding vs input, and exact register numbers). |
| Function code | 0x03 (holding) or 0x04 (input) as per manual. |
| Baud/parity | Match sensor. |
| Real zero? | If irradiance can be 0 (night/covered), 0.00 can be correct. |
| Float order | If read succeeds but value is wrong or 0, check manual for 32‑bit float byte order. |
| Type | If manual says integer + scale, use INT16/UINT16/INT32, not FLOAT32. |

---

**Summary:** **"0.00"** for Modbus float usually means either **the read failed** (wrong address, slave ID, wiring, or function code) and the value stayed 0, or the sensor is actually sending 0. Check connection and config first; then data type and float order if needed.
