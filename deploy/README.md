# Deploy DEDatalogger on Omega

**One-shot: access Omega, deploy to /usr/bin, start on auto boot** → see **[ACCESS_OMEGA_DEPLOY_AUTOBOOT.md](ACCESS_OMEGA_DEPLOY_AUTOBOOT.md)**.

Two deployment targets:

- **/usr/bin/** – production path. Use `deploy_to_omega_usr_bin.ps1` or `build_and_deploy_usr_bin.ps1`.
- **/root/DEDatalogger_test** – temporary testing. Use `deploy_to_omega.ps1` or `build_and_deploy_to_omega.sh`.

## 1. Build the binary (required first)

The project uses **Eclipse** with the OpenWRT cross-toolchain. There is no standalone Makefile in the repo.

- Open the **DEDatalogger** project in Eclipse.
- Add preprocessor define **ROOT_TEST_DEPLOY** (Project → Properties → C/C++ Build → Settings → Preprocessor).
- Build the **Debug** configuration.
- The binary will be at: **`DEDatalogger/Debug/DEDatalogger`** (relative to the DE-Datalogger repo root).

## 2. Deploy to Omega

### Deploy to /usr/bin/ (production)

From the **DE-Datalogger** folder:

```powershell
# Build with Docker and deploy to /usr/bin/DEDatalogger on Omega
.\build_and_deploy_usr_bin.ps1 -OmegaIP "192.168.10.10"

# Or deploy only (if binary already exists at DEDatalogger\Debug\DEDatalogger)
.\build_and_deploy_usr_bin.ps1 -OmegaIP "192.168.10.10" -DeployOnly
```

Or from the `deploy` folder (deploy only): `.\deploy_to_omega_usr_bin.ps1 -OmegaIP "192.168.10.10"`. Add **-StartNow** to start the service immediately. Omega IP can be omitted to use `deploy/omega_host.txt` or default `192.168.10.10`. Binary is copied to **/usr/bin/DEDatalogger** and the init script is installed and **enabled** for autostart on boot.

### Deploy to /root/DEDatalogger_test (testing)

**Option A – Docker + deploy**  
From the **DE-Datalogger** folder: `.\docker_build_and_deploy.ps1 -OmegaIP "192.168.1.100"` (use `-DeployOnly` to skip Docker build and deploy existing binary).

**Option B – PowerShell (no Docker)**  
From the `deploy` folder:

```powershell
.\deploy_to_omega.ps1 -OmegaIP "192.168.1.100"
```

Replace `192.168.1.100` with your Omega’s IP. Requires `ssh`/`scp` in PATH (e.g. OpenSSH).

**Option C – Bash (Linux / Git Bash / WSL)**  
Set the Omega IP and run:

```bash
cd DE-Datalogger
OMEGA_IP=192.168.1.100 ./deploy/build_and_deploy_to_omega.sh
```

The script will:
- Stop the DEDatalogger service on the Omega
- Create `/root/DEDatalogger_test` and `pending_data`
- Copy the binary and make it executable

## 3. Run on Omega

If deployed to **/usr/bin/**:
```bash
ssh root@<OMEGA_IP>
/usr/bin/DEDatalogger
# Or start the service (init script runs /usr/bin/DEDatalogger):
/etc/init.d/DEDatalogger start
```

**Autostart on boot:** The init script `deploy/init.d/DEDatalogger` is installed and **enabled** when you use:
- `build_and_deploy_usr_bin.ps1` or `deploy_to_omega_usr_bin_with_password.ps1` (deploy to /usr/bin), or
- `build_and_deploy_to_omega.sh` (deploys to both /root/DEDatalogger_test and /usr/bin, then installs init script).
DEDatalogger then starts automatically when the Omega powers on. To disable: `ssh root@<OMEGA_IP> '/etc/init.d/DEDatalogger disable'`.

If deployed to **/root/DEDatalogger_test**:
```bash
ssh root@<OMEGA_IP>
/root/DEDatalogger_test/DEDatalogger
```

## 4. When done – start normal service again

```bash
/etc/init.d/DEDatalogger start
```

---

## Manual steps (if you prefer not to use the script)

1. **On Omega – stop and prepare**:
   ```bash
   /etc/init.d/DEDatalogger stop; killall DEDatalogger 2>/dev/null; mkdir -p /root/DEDatalogger_test/pending_data
   ```

2. **From PC – copy binary** (after building in Eclipse):
   ```bash
   scp DEDatalogger/Debug/DEDatalogger root@<OMEGA_IP>:/root/DEDatalogger_test/
   ```

3. **On Omega – run**:
   ```bash
   chmod +x /root/DEDatalogger_test/DEDatalogger
   /root/DEDatalogger_test/DEDatalogger
   ```

## Files in this folder

| File | Purpose |
|------|--------|
| **deploy_to_omega_usr_bin.ps1** | Deploy binary to Omega at **/usr/bin/DEDatalogger** (no build) |
| **build_and_deploy_usr_bin.ps1** | Build (Docker) + deploy to **/usr/bin/** (run from DE-Datalogger root) |
| **deploy_to_omega.ps1** | Deploy to /root/DEDatalogger_test (testing) |
| **build_and_deploy_to_omega.sh** | Deploy binary to /root/DEDatalogger_test and /usr/bin; install and enable init script for autoboot (Bash/WSL) |
| **omega_host.txt** | Default Omega IP (e.g. 192.168.10.10) for deploy scripts |
| **device.conf.example** | Example device config with **deviceid:40A36BC7ECB9**; copy to Omega `/etc/Datalogger/settings/device.conf` |
| **DEPLOY_OMEGA_ROOT_TEST.md** | Full instructions: stop service, build with ROOT_TEST_DEPLOY (optional), copy binary, run, restart service |
| **omega_stop_and_prep_test.sh** | Script to run on Omega: stop DEDatalogger, create /root/DEDatalogger_test and pending_data |
| **run_on_omega_one_liner.txt** | One-line command to stop and prep (for copy-paste on device) |
| **check_mqtt_manual.ps1** | From PC: run manual MQTT/config/process/log check on Omega via SSH |
| **check_mqtt_manual.sh** | On Omega: run `sh check_mqtt_manual.sh` to verify MQTT config, route, process, and recent logs |
| **test_flow_manual.ps1** | From PC: run flow test on Omega (send if up / else save CSV / FIFO when up). Uses `test_flow_manual.sh`. |
| **test_flow_manual.sh** | On Omega: run `sh test_flow_manual.sh` to verify flow (binary, config, pending dir, logs). |
| **test_flow_cases.sh** | On Omega: run `sh test_flow_cases.sh` for TC1–TC6 (binary, config, pending dir, process, log send/save/FIFO). See **doc/TEST_CASES_CODE_FLOW.md**. |
| **run_tests.ps1** | Run all tests: local script checks, Python pending-logic tests (TC7), and optionally Omega flow test (TC1–TC6) if `-OmegaIP` is set. |
| **deploy_root_and_run_tests_omega.ps1** | Deploy to **/root/DEDatalogger_test** on Omega, then run flow tests there. Use `/root/` path for binary and pending_data. Optional `-SkipDeploy` to only run tests. |
| **init.d/DEDatalogger** | Init script for autostart; deployed to `/etc/init.d/DEDatalogger` and enabled |

## Manual check (is MQTT / app working?)

Run these **on the Omega** (e.g. after `ssh root@<OMEGA_IP>`) to verify manually:

```bash
# 1) MQTT config
cat /etc/Datalogger/settings/mqtt.conf

# 2) Route to broker (replace BROKER_IP with your mqtt_url value)
ip route get BROKER_IP

# 3) Is DEDatalogger running?
ps | grep DEDatalogger

# 4) Recent MQTT log lines
logread | grep -i mqtt
```

To **run DEDatalogger in the foreground** (see MQTT logs live): stop the service, then run the binary. Press Ctrl+C to stop.

```bash
/etc/init.d/DEDatalogger stop
killall DEDatalogger 2>/dev/null
/usr/bin/DEDatalogger
# Ctrl+C when done, then: /etc/init.d/DEDatalogger start
```

Or from the deploy folder on your PC (if SSH key is set up): `.\check_mqtt_manual.ps1` or `.\check_mqtt_manual.ps1 -OmegaIP "192.168.10.10"`.

## Test flow manually (send if up / else save CSV / FIFO when up)

To verify the flow is working as per **doc/SIMPLE_DATA_FLOW.md**:

**From PC (SSH to Omega and run test):**
```powershell
cd DE-Datalogger\deploy
.\test_flow_manual.ps1
# Or: .\test_flow_manual.ps1 -OmegaIP "192.168.10.10"
```

**On Omega:**
```bash
sh test_flow_manual.sh
# Or if you copied the script to /tmp: sh /tmp/test_flow_manual.sh
```

The script checks: binary exists, config exists, pending_data dir exists, process running, and recent logs show either "send successful" or "Pending/saving to CSV" (and optionally "pending sent" for FIFO).

## Run all test cases (code flow)

Test cases are defined in **doc/TEST_CASES_CODE_FLOW.md** (TC1–TC8). From the **deploy** folder:

**Local only (scripts + Python TC7):**
```powershell
.\run_tests.ps1
```

**Local + flow test on Omega (TC1–TC6):**
```powershell
.\run_tests.ps1 -OmegaIP "192.168.10.10"
.\run_tests.ps1 -OmegaIP "192.168.10.10" -Password "admin@123"
```

This runs: (1) deploy script existence checks, (2) Python pending-logic tests (`server/tests/test_pending_logic.py`), and (3) if `-OmegaIP` is set, copies and runs `test_flow_cases.sh` on the Omega.

## Deploy to /root/ and run tests on Omega

To use the **/root/** path (binary and pending_data under `/root/DEDatalogger_test`) and run the flow tests on Omega in one go:

```powershell
cd DE-Datalogger\deploy
.\deploy_root_and_run_tests_omega.ps1
.\deploy_root_and_run_tests_omega.ps1 -OmegaIP "192.168.10.10"
.\deploy_root_and_run_tests_omega.ps1 -OmegaIP "192.168.10.10" -Password "admin@123"
```

This script: (1) deploys the binary to `/root/DEDatalogger_test/DEDatalogger` and prepares `pending_data`, (2) copies and runs `test_flow_cases.sh` on the Omega. The test script accepts both `/usr/bin/DEDatalogger` and `/root/DEDatalogger_test/DEDatalogger`; when using the root path, TC1 reports "Binary /root/DEDatalogger_test/DEDatalogger exists and executable (root path)".

To only run tests (no deploy), e.g. after you already deployed:

```powershell
.\deploy_root_and_run_tests_omega.ps1 -OmegaIP "192.168.10.10" -SkipDeploy
```

Omega IP is taken from `deploy/omega_host.txt` if the file exists and `-OmegaIP` is not set.

## Optional: build for testing without SD card

Build with preprocessor define **ROOT_TEST_DEPLOY** so pending data is stored under `/root/DEDatalogger_test/pending_data` instead of the SD path. See **DEPLOY_OMEGA_ROOT_TEST.md** for Eclipse and Make instructions.
