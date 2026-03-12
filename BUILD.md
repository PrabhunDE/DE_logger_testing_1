# Building DEDatalogger for Omega

## Option 1: Docker (recommended)

Prerequisites: Docker installed and running.

```bash
# From DE-Datalogger directory
./build-docker.sh
```

This will:
1. Build the Docker image with the OpenWRT toolchain (first time only).
2. Run `make all` with `ROOT_TEST_DEPLOY` so the binary uses `/root/DEDatalogger_test/pending_data` on the Omega.
3. Produce **`DEDatalogger/Debug/DEDatalogger`**.

If the link step fails with undefined reference to `MQTTClient_*` or `modbus_*`, the SDK in the image does not include those libraries. Then either:
- Build in **Eclipse** with your existing toolchain and libraries, or
- Add libmodbus and paho.mqtt to the Docker image (build from OpenWRT feeds and copy into staging_dir).

## Option 2: Eclipse

1. Open the **DEDatalogger** project in Eclipse (with OpenWRT cross-toolchain configured).
2. Add preprocessor define **ROOT_TEST_DEPLOY** (Project → Properties → C/C++ Build → Settings → Preprocessor).
3. Build the **Debug** configuration.
4. Binary: **`DEDatalogger/Debug/DEDatalogger`**.

## After building: deploy to Omega

```bash
# Set your Omega IP, then:
OMEGA_IP=192.168.1.100 ./deploy/build_and_deploy_to_omega.sh
# Or on Windows PowerShell:
.\deploy\deploy_to_omega.ps1 -OmegaIP "192.168.1.100"
```

Then on the Omega run: `/root/DEDatalogger_test/DEDatalogger`
