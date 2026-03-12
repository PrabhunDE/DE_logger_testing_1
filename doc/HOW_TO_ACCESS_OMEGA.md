# How to Access the Omega When "This Site Can't Be Reached" (ERR_CONNECTION_ABORTED)

When **http://192.168.10.10/** shows "This site can't be reached" or **ERR_CONNECTION_ABORTED**, your PC cannot reach the Omega. Fix connectivity first; then the web UI or SSH will work.

---

## 1. Physical checks

- **Power:** Omega has power (USB cable or PoE, depending on your setup).
- **Cable:** Ethernet is firmly connected to the Omega and to your PC (or to the same router/switch).
- **Lights:** If the Omega has link LEDs, check that they show a connection.

---

## 2. Put your PC and Omega on the same network (most important)

The Omega and your PC must be in the **same subnet**. Otherwise the browser cannot reach the device.

### Option A – Direct Ethernet (PC ↔ Omega only)

1. On your **PC**, set the **Ethernet adapter** (the port the Omega is plugged into) to a **static IP**:
   - **IP address:** `192.168.10.1`
   - **Subnet mask:** `255.255.255.0`
   - **Default gateway:** leave blank (or leave as is if required by your OS)
2. Try opening in the browser:
   - **http://192.168.10.10** (if you had set the Omega to this before), or  
   - **http://192.168.3.1** (Omega2 default when in AP mode)

**How to set static IP on Windows:**

- **Settings → Network & Internet → Ethernet → [your adapter] → Edit** under IP assignment → Manual → IPv4 On → IP `192.168.10.1`, Subnet `255.255.255.0`, Gateway blank → Save.

### Option B – Both connected to the same router (WiFi or switch)

1. Connect **PC** and **Omega** to the **same router** (same WiFi or same switch).
2. Both will get IPs from the router (DHCP). They will then be on the same subnet.
3. Find the Omega’s IP (see step 3 below), then open **http://&lt;Omega_IP&gt;** in the browser.

---

## 3. Find the Omega’s IP (if not 192.168.10.10)

The Omega might not be at `192.168.10.10`. Try these:

| Option | What to do |
|--------|------------|
| **Omega2 default** | Try **http://192.168.3.1** in the browser (common when Omega2 is in AP mode). |
| **Router DHCP list** | Log in to your router’s admin page and check the **DHCP client list** (or “Connected devices”) for a device named **Omega** or **Onion**. Note its IP and try **http://&lt;that_IP&gt;** |
| **Ping both** | From PowerShell: `ping 192.168.10.10` and `ping 192.168.3.1`. If one replies, use that IP in the browser. |

---

## 4. Disable VPN and check firewall

- **VPN:** Turn off any VPN on the PC. VPNs can route traffic away from the local network so the Omega is unreachable.
- **Firewall:** Windows Firewall can block access. Temporarily allow **private network** access for the Ethernet adapter you use for the Omega, or disable firewall briefly to test.

---

## 5. Test with ping before using the browser

In **PowerShell** or Command Prompt:

```powershell
ping 192.168.10.10
```

or

```powershell
ping 192.168.3.1
```

- If **ping succeeds** → use the same IP in the browser: **http://192.168.10.10** or **http://192.168.3.1** (use **http://**, not https).
- If **ping fails** → the PC still cannot reach the Omega. Repeat steps 1–4 (physical, same subnet, correct IP, VPN/firewall).

---

## 6. Access options once the Omega is reachable

| Method | When to use |
|--------|-------------|
| **Web UI** | Open **http://&lt;Omega_IP&gt;** in a browser (e.g. http://192.168.10.10 or http://192.168.3.1). Use **http**, not https, unless you configured SSL. |
| **SSH** | From PowerShell: `ssh root@192.168.10.10` (or your Omega IP). Default password is often `admin@123`. Lets you run commands, start/stop DEDatalogger, and edit configs. |
| **Diagnostic script** | From the **DE-Datalogger** folder: `.\deploy\check_datalogger_responding.ps1 -OmegaIP "192.168.10.10"` (or your Omega IP). Checks ping, SSH, DEDatalogger process, and web UI. |

---

## 7. If the Omega was never configured (fresh / unknown IP)

- **Omega2** often starts with IP **192.168.3.1** in **AP (access point) mode**.
- Set your PC Ethernet to **192.168.3.2**, subnet **255.255.255.0**, then try **http://192.168.3.1**.
- Or connect the Omega to your router via Ethernet and find its IP from the router’s DHCP client list (step 3).

---

## 8. Serial console (last resort)

If you have a **USB‑to‑serial** adapter and the Omega has a serial console:

- Connect at the correct baud rate (often **115200**).
- You can log in and run `ifconfig` or `ip addr` to see the Omega’s IP, or fix network config from the command line.

---

## Quick checklist

1. Omega powered, Ethernet connected.
2. PC and Omega on same subnet (static 192.168.10.1 on PC for 192.168.10.10, or both on same router).
3. Try **http://192.168.10.10** and **http://192.168.3.1**; find IP from router if needed.
4. Turn off VPN; allow firewall for the Ethernet adapter.
5. Confirm with **ping**; then use browser or SSH.

---

## 9. "Your connection was interrupted" / ERR_NETWORK_CHANGED (e.g. at 192.168.10.1)

If the browser shows **"Your connection was interrupted"**, **"A network change was detected"**, or **ERR_NETWORK_CHANGED** when opening **http://192.168.10.1** (or another IP):

- **192.168.10.1** is usually your **router**, not the Omega. The Omega is often at **192.168.10.10** or **192.168.3.1**.
- **ERR_NETWORK_CHANGED** means the network changed while the page was loading (IP changed, WiFi/Ethernet switched, VPN toggled, or link dropped briefly).

### What to do

1. **Stabilize the connection**
   - Use **one** way to connect: either Ethernet **or** WiFi, not both at once for the same network.
   - Turn **off VPN**.
   - If using Ethernet to the Omega (or router), leave the cable connected and wait 30 seconds, then try again.

2. **Set a static IP on the PC** (stops DHCP from changing your IP mid-session)
   - **Settings → Network & Internet → Ethernet** → your adapter → **Edit** under IP assignment.
   - Set **Manual**, IPv4 **On**:
     - IP: **192.168.10.11** (or another free IP, e.g. 192.168.10.20)
     - Subnet: **255.255.255.0**
     - Gateway: **192.168.10.1** (if you use the router as gateway)
   - Save and wait a few seconds.

3. **Try again**
   - **Router:** **http://192.168.10.1** (to check DHCP list or router settings).
   - **Omega:** **http://192.168.10.10** (if the Omega is set to .10).

4. **If it still drops**
   - Try another browser or an **Incognito/Private** window (to avoid extensions affecting the connection).
   - Try another cable or USB port (if using USB–Ethernet).
   - Restart the router and the Omega, then retry after 1–2 minutes.

For more “not responding” causes (e.g. DEDatalogger not running, web server off), see **DATALOGGER_NOT_RESPONDING.md**.
