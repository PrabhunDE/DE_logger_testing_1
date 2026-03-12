# Datalogger Not Responding When Connected to PC

Use this when the Omega/datalogger is connected to your PC (Ethernet or WiFi) but does not respond (no ping, no web UI, no SSH).

---

## 1. Run the diagnostic script (from your PC)

From the **DE-Datalogger** folder in PowerShell:

```powershell
.\deploy\check_datalogger_responding.ps1
```

Or with a specific IP (if you know the Omega’s IP):

```powershell
.\deploy\check_datalogger_responding.ps1 -OmegaIP "192.168.1.100" -Password "admin@123"
```

The script checks: **ping** → **SSH** → **DEDatalogger process** → **web UI**. It will report what works and what doesn’t.

---

## 2. Typical causes and fixes

### A. Wrong IP or different subnet (most common)

- **Omega over Ethernet to PC:** The Omega often gets its IP via **DHCP**. If the PC is not a DHCP server, the Omega may get no IP or an IP in another range (e.g. from a router the PC is also on).
- **Fix:** Put PC and Omega on the **same subnet**:
  1. Set your **PC Ethernet adapter** to a static IP, e.g. **192.168.10.1**, subnet **255.255.255.0**, gateway blank.
  2. Then try reaching the Omega at **192.168.10.10** (if that’s how you configured it) or **192.168.3.1** (common Omega2 default).
  3. Or connect both PC and Omega to the **same router** (WiFi or switch) so both get DHCP from the router and are on the same subnet.

### B. Omega’s IP is different

- If the Omega was never set to 192.168.10.10, it might be:
  - **192.168.3.1** (Omega2 default when in AP mode),
  - or a **DHCP address** (e.g. 192.168.1.x from your router).
- **Fix:** Check your router’s DHCP client list for “Omega” or “Onion”, or try 192.168.3.1 and 192.168.10.10 from a browser/SSH.

### C. DEDatalogger not running on Omega

- If **ping and SSH work** but the “datalogger” (app) doesn’t respond, the app might be stopped.
- **Fix (over SSH):**
  ```bash
  ssh root@<OMEGA_IP>   # or use plink with password
  /etc/init.d/DEDatalogger start
  pidof DEDatalogger     # should show a PID
  ```

### D. Web UI not loading

- The **web interface** is served by the Omega (OpenWrt uhttpd), not by DEDatalogger. If ping works but http://&lt;OMEGA_IP&gt; doesn’t load:
  - Check that the Omega’s web server is enabled (default OpenWrt usually has it on).
  - Try **http://** (not https) and port **80**.

### E. Cable / power

- Ensure the Omega has **power** (USB or PoE as applicable) and the **Ethernet cable** is firmly connected to both Omega and PC (or switch).

---

## 3. Quick checklist

| Check | What to do |
|-------|------------|
| Same subnet | PC and Omega IPs in same network (e.g. 192.168.10.x with mask 255.255.255.0). |
| PC static IP | If Omega is 192.168.10.10, set PC to 192.168.10.1. |
| Ping | From PC: `ping 192.168.10.10` (or Omega’s real IP). |
| Web UI | Browser: `http://192.168.10.10` (or Omega’s IP). |
| SSH | `ssh root@192.168.10.10` or plink with password. |
| DEDatalogger | SSH in and run `/etc/init.d/DEDatalogger start`. |

---

## 4. After it responds

- **Web UI:** Configure WiFi, MQTT, GSM, etc. from the Omega’s web interface.
- **DEDatalogger** sends data (HTTP/MQTT/GSM); it does not serve the web UI. The web UI is the Omega’s system (OpenWrt).

If you run `check_datalogger_responding.ps1` and share which step fails (ping, SSH, process, or web), you can narrow it down to one of the causes above.

---

## 5. "Your connection is interrupted" (browser or app)

If you see **"Your connection is interrupted"** when opening the Omega in a browser or in an app:

| Cause | What to do |
|-------|------------|
| **Wrong Omega IP** | Try **http://192.168.3.1** (Omega2 default). If you set the Omega to 192.168.10.10, use **http://192.168.10.10**. No **https://** unless you configured SSL. |
| **PC not on same subnet** | Set PC Ethernet to **192.168.10.1**, subnet **255.255.255.0** (if Omega is 192.168.10.10), or 192.168.3.2 if Omega is 192.168.3.1. |
| **Ping fails** | Cable unplugged, wrong IP, or Omega off. Check Ethernet icon (no "Unidentified network" or "cable unplugged"), then ping the Omega IP. |
| **Ping OK but browser fails** | Use **http://** not https. Try port 80: **http://192.168.10.10:80**. Disable VPN. Check Windows Firewall: allow private network for the Ethernet adapter. |
| **Link drops** | "Interrupted" can mean the link goes down. Try another cable, another USB port if using USB‑Ethernet, and ensure the Omega has stable power. |

**Quick test:** Open PowerShell and run:
```powershell
ping 192.168.10.10
```
If ping fails, the browser will show "connection interrupted" because the PC cannot reach the Omega. Fix the IP/subnet first, then try the browser again.
