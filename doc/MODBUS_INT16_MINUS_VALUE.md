# Why Modbus int16 shows a negative value (e.g. -3495)

When a register from Modbus RTU (RS485) is read as **int16** (signed 16‑bit) and the value appears **negative** (e.g. `"100": -3495`), it is usually because the **sensor sends the register as unsigned** (0–65535) but the logger interprets it as **signed** (int16).

---

## Cause

- Modbus holds each register as a **16‑bit value** (0–65535).
- **INT16** in the logger means **signed** 16‑bit: range **-32768 to 32767**.
- If the device sends a value **≥ 32768**, the same bits interpreted as signed become **negative**.

Example:

- Raw register value: **62041** (0xF269), e.g. irradiance × scale.
- Interpreted as **int16**: 62041 − 65536 = **-3495**.
- So you see **-3495** even though the sensor “means” 62041.

So the minus is from **signed vs unsigned** interpretation, not from wrong scaling or wrong register.

---

## Fix: use UINT16 for that parameter

The logger supports **UINT16** (unsigned 16‑bit) for registers that are really 0–65535 (e.g. irradiance, raw ADC).

1. **In the device config (Modbus device JSON):**  
   Set **data_type** for that parameter (e.g. register/address 100) to **`"UINT16"`** instead of **`"INT16"`**.

2. **Rebuild and deploy** the app so the change is used.

Then the same raw value 62041 will be shown as **62041**, not -3495.

---

## Summary

| Data type | Range (displayed)     | When to use                          |
|----------|------------------------|--------------------------------------|
| **INT16**  | -32768 to 32767       | Sensor sends signed values (can be negative). |
| **UINT16** | 0 to 65535            | Sensor sends unsigned (e.g. irradiance, counts). |

If the sensor’s manual or protocol says the register is “unsigned” or “0–65535”, use **UINT16** so you do not see a negative value for values above 32767.
