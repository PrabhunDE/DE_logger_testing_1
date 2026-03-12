# Deploy updated DEDatalogger on Omega for temporary testing (root directory)

Use directory **/root/DEDatalogger_test** for temporary testing so the flow (internet/MQTT down → save CSV; up → publish) can be verified without touching the installed service.

## 1. Stop DEDatalogger on the Omega

SSH into the Omega and stop the service so it does not run in parallel:

```bash
ssh root@<OMEGA_IP>
/etc/init.d/DEDatalogger stop
```

Optional: run the prep script to create the test directory and ensure no process is left:

```bash
# Copy prep script to Omega once, then:
sh /path/to/omega_stop_and_prep_test.sh
```

Or manually:

```bash
/etc/init.d/DEDatalogger stop
killall DEDatalogger 2>/dev/null || true
mkdir -p /root/DEDatalogger_test
mkdir -p /root/DEDatalogger_test/pending_data
```

## 2. Build for root-directory testing (optional: no SD card)

To run without SD card, build with **ROOT_TEST_DEPLOY** so pending data goes to `/root/DEDatalogger_test/pending_data`:

- **Eclipse:**  
  Project → Properties → C/C++ Build → Settings → Tool Settings → Cross GCC Compiler → Preprocessor → add symbol `ROOT_TEST_DEPLOY`. Rebuild.

- **Make / command line:**  
  Add `-DROOT_TEST_DEPLOY` to CFLAGS when compiling (e.g. for `pending_data.c` and any unit that includes it).

- **Docker build:**  
  In the build script or Makefile, add `-DROOT_TEST_DEPLOY` to the compiler flags for the DEDatalogger target.

If you build **without** ROOT_TEST_DEPLOY, the binary will use `/mnt/mmcblk0p1/Datalog/pending_data` (SD card). Ensure the SD is mounted and the path exists, or use the ROOT_TEST_DEPLOY build.

## 3. Copy binary to Omega (root directory)

From your build machine:

```bash
# Replace <OMEGA_IP> with the device IP
scp build/bin/DEDatalogger root@<OMEGA_IP>:/root/DEDatalogger_test/
```

Or if the binary is in `Debug/`:

```bash
scp Debug/DEDatalogger root@<OMEGA_IP>:/root/DEDatalogger_test/
```

On the Omega, make it executable:

```bash
chmod +x /root/DEDatalogger_test/DEDatalogger
```

## 4. Run the test binary on the Omega

```bash
ssh root@<OMEGA_IP>
/root/DEDatalogger_test/DEDatalogger
```

- With **ROOT_TEST_DEPLOY**: pending CSV files are under `/root/DEDatalogger_test/pending_data/`.
- Without: they are under `/mnt/mmcblk0p1/Datalog/pending_data/` (SD card).

Check the flow:

- **Internet/MQTT down:** Data is written into CSV files in `pending_data/`.
- **Internet/MQTT up:** Pending data is sent oldest first; after successful send, the corresponding CSV file is removed.

Inspect files on the Omega:

```bash
ls -la /root/DEDatalogger_test/pending_data/
# or
ls -la /mnt/mmcblk0p1/Datalog/pending_data/
```

## 5. Restart the normal DEDatalogger service

When you finish testing:

```bash
/etc/init.d/DEDatalogger start
```

---

## Quick reference

| Step | Command |
|------|--------|
| Stop service | `/etc/init.d/DEDatalogger stop` |
| Prep test dir | `mkdir -p /root/DEDatalogger_test/pending_data` |
| Copy binary | `scp build/bin/DEDatalogger root@<IP>:/root/DEDatalogger_test/` |
| Run test | `/root/DEDatalogger_test/DEDatalogger` |
| Start service again | `/etc/init.d/DEDatalogger start` |
