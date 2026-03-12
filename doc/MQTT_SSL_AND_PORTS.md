# MQTT SSL/TLS and port support (1883, 8883)

## Summary

The logger **accepts both 1883 and 8883** (and any port 1–65536). The **port is configurable** in the Web UI or in `mqtt.conf`; no code change is needed to switch between 1883 and 8883.

- **Port 1883** → plain MQTT (`mqtt://`). Works in all builds.
- **Port 8883** → in an **SSL-enabled build**, the code automatically uses MQTT over TLS (`mqtts://`) when the user sets port 8883, so the same binary supports both ports without an extra “Use SSL” setting.

---

## 1. Port: 1883 and 8883 (and any port)

- The **port is read from config** (`mqtt_server_port` / `mqtt_port`). It is **not** hardcoded.
- In the Web UI: **Broker Port** is a number input with `max='65536' min='1'`.
- So you can set:
  - **1883** for plain MQTT
  - **8883** for MQTT over SSL/TLS
  - Any other port your broker uses.

Config file `/etc/Datalogger/settings/mqtt.conf` uses a line like:

- `mqtt_port:1883` or `mqtt_port:8883`

---

## 2. SSL/TLS logic in code

**File:** `DEDatalogger/server/src/mqtt.c`

### When built **without** `DEDATALOGGER_MQTT_NO_SSL` (SSL-enabled build)

- **If port is 8883** or **`mqtts` is `"1"`** (SSL enabled):
  - Uses **MQTTClient_SSLOptions** (Paho):
    - `CApath` = `/etc/Datalogger/certs/`
    - `keyStore` = `/etc/Datalogger/certs/client.crt`
    - `trustStore` = `/etc/Datalogger/certs/AmazonRootCA1.pem`
    - `privateKey` = `/etc/Datalogger/certs/private.key`
  - Builds URL: **`mqtts://host:port`** (e.g. `mqtts://broker.example.com:8883`).
- **Else** (plain MQTT):
  - No SSL options; URL: **`mqtt://host:port`** (e.g. `mqtt://broker.example.com:1883`).

So in an SSL-enabled build, both **1883 (plain)** and **8883 (SSL)** are supported by setting the port and `mqtts:1` or `mqtts:0` in config.

### When built **with** `DEDATALOGGER_MQTT_NO_SSL` (current Docker/Makefile build)

- The block that uses SSL is **compiled out**.
- Only **plain MQTT** is used: **`mqtt://host:port`** (typically 1883).
- Port is still whatever you set in config; 8883 would still be used as the port number, but the connection would be plain TCP, not TLS (so it would usually fail on a TLS-only broker).

So: **logic for SSL exists**, but the **current build** (Makefile and Docker) defines **DEDATALOGGER_MQTT_NO_SSL**, so only plain MQTT is supported in that build.

---

## 3. Config: `mqtts` (enable SSL)

- **Config parser** (`config_parser.c`) reads **`mqtts`** from the MQTT config (e.g. from the same file as `mqtt_port`, etc.).
- **`mqtts:1`** → use SSL (`mqtts://`, with certs above).
- **`mqtts:0`** or missing → plain `mqtt://`.

The **Web UI** (config.c) does **not** currently expose an “Use SSL” / `mqtts` field. So to enable SSL you must:

- Edit **`/etc/Datalogger/settings/mqtt.conf`** on the Omega and add (or set):
  - `mqtts:1`
  - `mqtt_port:8883` (or whatever port your broker uses for TLS).

And use an **SSL-enabled build** (build without `DEDATALOGGER_MQTT_NO_SSL` and with Paho + OpenSSL).

---

## 4. Where it’s defined in code

| What              | Where |
|-------------------|--------|
| Port from config  | `config_parser.c`: `mqtt_port` → `mqtt_server_conf.mqtt_server_port` |
| SSL on/off        | `mqtt.c`: `conf->mqtt_server_conf.mqtts` `"1"` → SSL, else plain |
| Broker URL        | `mqtt.c`: `mqtts://host:port` or `mqtt://host:port` |
| SSL options       | `mqtt.c`: `MQTTClient_SSLOptions` (CApath, keyStore, trustStore, privateKey) |
| No-SSL build      | `mqtt.c`: `#ifdef DEDATALOGGER_MQTT_NO_SSL` → only `mqtt://` |
| Build flag        | Makefile, `build_and_deploy_usr_bin.ps1`, Dockerfile: `DEDATALOGGER_MQTT_NO_SSL` |

---

## 5. Supporting both 1883 and 8883 in practice

- **Port:** Already supported. Set **Broker Port** in the Web UI (or `mqtt_port` in `mqtt.conf`) to **1883** or **8883** (or any port).
- **SSL for 8883:**  
  1. Build **without** `DEDATALOGGER_MQTT_NO_SSL` and link Paho with OpenSSL.  
  2. Put certs under `/etc/Datalogger/certs/` on the Omega (as in the code).  
  3. In `mqtt.conf` set `mqtts:1` and `mqtt_port:8883`.  
  (Adding a Web UI option for “Use SSL” / `mqtts` would make this easier.)

So: **yes, there is logic for SSL and for using both 1883 and 8883**; 1883/8883 support is via configurable port + `mqtts` when the build includes SSL.
