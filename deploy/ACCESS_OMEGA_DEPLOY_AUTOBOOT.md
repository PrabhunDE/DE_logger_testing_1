# Access Omega, Deploy to /usr/bin, and Start on Auto Boot

One-shot: connect to the Omega, deploy DEDatalogger to **/usr/bin/DEDatalogger**, and enable it to **start automatically on boot**.

---

## Prerequisites

1. **Omega on the same network** – note its IP (e.g. `192.168.10.10`).
2. **Binary built** – build first (Docker or Eclipse). Binary path:  
   `DE-Datalogger\DEDatalogger\Debug\DEDatalogger` (or `Debug\DEDatalogger`, `build\bin\DEDatalogger`).
3. **Omega IP** – set in `deploy\omega_host.txt` (one line, e.g. `192.168.10.10`) or pass on the command line.

---

## Option 1 – SSH key (OpenSSH)

From **DE-Datalogger** folder (or **deploy** folder for the second command):

```powershell
# Deploy to /usr/bin and enable autostart on boot (and start now)
cd "c:\Users\pnand\Distibuted Energy\App\Tested\tested_logger-main\DE-Datalogger"
.\deploy\deploy_to_omega_usr_bin.ps1 -OmegaIP "192.168.10.10" -StartNow
```

Or from **deploy** folder:

```powershell
cd "c:\Users\pnand\Distibuted Energy\App\Tested\tested_logger-main\DE-Datalogger\deploy"
.\deploy_to_omega_usr_bin.ps1 -OmegaIP "192.168.10.10" -StartNow
```

- Uses `omega_host.txt` if you omit `-OmegaIP`.
- **-StartNow** starts the service immediately after deploy; omit it to only enable autoboot.

---

## Option 2 – Password (PuTTY plink/pscp)

If you don’t use SSH keys, use the password-based script (needs PuTTY `plink.exe` and `pscp.exe`):

```powershell
cd "c:\Users\pnand\Distibuted Energy\App\Tested\tested_logger-main\DE-Datalogger\deploy"
.\deploy_to_omega_usr_bin_with_password.ps1 -OmegaIP "192.168.10.10" -Password "admin@123" -StartNow
```

- Change `"admin@123"` to your Omega root password.
- **-StartNow** starts the service right after deploy.

---

## What the scripts do

| Step | Action |
|------|--------|
| 1 | Stop any running DEDatalogger on Omega |
| 2 | Copy binary to **/usr/bin/DEDatalogger** |
| 3 | `chmod +x /usr/bin/DEDatalogger` |
| 4 | Copy **init.d/DEDatalogger** to **/etc/init.d/DEDatalogger** on Omega |
| 5 | Run **/etc/init.d/DEDatalogger enable** so it starts on boot |
| 6 | If **-StartNow**: run **/etc/init.d/DEDatalogger start** |

---

## After deploy

- **Binary on Omega:** `/usr/bin/DEDatalogger`
- **Autostart:** enabled (runs when Omega powers on).
- **Start now (from PC):**  
  `ssh root@192.168.10.10 '/etc/init.d/DEDatalogger start'`
- **On Omega (SSH in):**  
  `/usr/bin/DEDatalogger` (manual run) or `/etc/init.d/DEDatalogger start` (service).

To disable autoboot:  
`ssh root@<Omega_IP> '/etc/init.d/DEDatalogger disable'`

Ensure minimal config exists on the Omega (see **doc\OMEGA_MINIMAL_CONFIG.md**) so the app does not report "Device configuration not found". To set **device name** (e.g. **40A36BC7ECB9**), create `/etc/Datalogger/settings/device.conf` with `interval:60` and `deviceid:40A36BC7ECB9` (see **deploy/device.conf.example**).
