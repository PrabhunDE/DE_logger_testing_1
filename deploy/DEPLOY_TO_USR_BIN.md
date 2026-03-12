# Deploy DEDatalogger to Omega at /usr/bin/

## 1. Build the binary (required first)

The binary is **not** included in the repo. Build it once using either method below.

### Option A – Docker (from DE-Datalogger folder)

```powershell
cd "c:\Users\pnand\Distibuted Energy\App\Tested\tested_logger-main\DE-Datalogger"
.\build_and_deploy_usr_bin.ps1
```

This builds in Docker and deploys in one step. If Docker fails (e.g. permission error), use Option B and then deploy with the script in step 2.

### Option B – Eclipse (OpenWrt cross-compile)

- Open the **DEDatalogger** project in Eclipse with the OpenWrt/Omega toolchain.
- Build **Debug** (or Release).
- Binary will be at: `DE-Datalogger\DEDatalogger\Debug\DEDatalogger` (or `build\bin\DEDatalogger`).

## 2. Deploy to Omega at /usr/bin/

**Set your Omega IP** in `deploy\omega_host.txt` (one line, e.g. `192.168.1.105`) or pass it on the command line.

### Using OpenSSH (ssh/scp)

From **DE-Datalogger** folder:

```powershell
.\build_and_deploy_usr_bin.ps1 -OmegaIP "192.168.1.105" -DeployOnly
```

Or from **deploy** folder:

```powershell
.\deploy_to_omega_usr_bin.ps1 -OmegaIP "192.168.1.105"
```

### Using PuTTY (plink/pscp) with password

From **deploy** folder:

```powershell
.\deploy_to_omega_usr_bin_with_password.ps1 -OmegaIP "192.168.1.105" -Password "admin@123"
```

Omit `-OmegaIP` to use the IP in `deploy\omega_host.txt`.

## 3. After deploy

- Binary is at **/usr/bin/DEDatalogger** on the Omega.
- Init script is installed and **enabled** so DEDatalogger starts on boot.
- Start now:  
  `ssh root@<Omega_IP> '/etc/init.d/DEDatalogger start'`  
  Or run manually:  
  `ssh root@<Omega_IP>` then `/usr/bin/DEDatalogger`

Ensure **minimal config** exists on the Omega (see **doc\OMEGA_MINIMAL_CONFIG.md**) so the app doesn’t report "Device configuration not found".

---

## Test build on a different path, then replace main

To test a new build without touching the main binary:

1. **Stop** the main DEDatalogger and **deploy to test path** (from **deploy** folder):
   ```powershell
   .\stop_usr_bin_temp.ps1 -OmegaIP "192.168.10.10" -Password "admin@123"
   .\deploy_to_omega_with_password.ps1 -OmegaIP "192.168.10.10" -Password "admin@123"
   ```
2. **On the Omega**, run the test binary:
   ```bash
   ssh root@192.168.10.10
   /root/DEDatalogger_test/DEDatalogger
   ```
   (Pending data for this test build uses `/root/DEDatalogger_test/pending_data` if built with ROOT_TEST_DEPLOY.)
3. **If the test works**, replace the main file and restart:
   ```powershell
   .\deploy_to_omega_usr_bin_with_password.ps1 -OmegaIP "192.168.10.10" -Password "admin@123"
   .\stop_usr_bin_temp.ps1 -OmegaIP "192.168.10.10" -Restart
   ```
   Or copy on Omega: `cp /root/DEDatalogger_test/DEDatalogger /usr/bin/DEDatalogger` then `/etc/init.d/DEDatalogger start`.
