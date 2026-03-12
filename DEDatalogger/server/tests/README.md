# Pending data logic tests

**Logic:** When internet OR MQTT is down, data is saved to a CSV file; once up, data is published (oldest first).

## Run Python tests (no build, Windows/Linux)

From `DEDatalogger/server`:

```bash
python tests/test_pending_logic.py
python tests/test_flow.py
```

Or from repo root (run both):

```bash
python DE-Datalogger/DEDatalogger/server/tests/test_pending_logic.py
python DE-Datalogger/DEDatalogger/server/tests/test_flow.py
```

**Pending logic (test_pending_logic.py):**
- **TC1** – Down: data saved in CSV file (timestamp + JSON payload).
- **TC2** – Up: publish oldest first (FIFO); files removed after publish.
- **TC3** – CSV with commas and quotes in JSON (roundtrip).
- **TC4** – No pending files → publish returns None.
- **TC5** – Multiple add then publish all in order.

**Flow (test_flow.py)** – state machine and send path order per `doc/TEST_CASES_CODE_FLOW.md`:
- **TC9** – State machine order (BUILD_JSON → SEND → SAVE → WAIT).
- **TC10** – Send path order: HTTP → MQTT → GSM.
- **TC11** – Data flow conditions (send vs save to CSV).
- **TC12** – Data cycle loop (7 states).

## Run C tests (Linux, needs gcc + pthread)

From `DEDatalogger/server`:

```bash
gcc -Wall -DTEST_PENDING_DATA -I . -I ../../platform/onion_omega2/utils/inc \
    -o test_pending_data test_pending_data.c src/pending_data.c -lpthread
./test_pending_data
```

Or: `make -f Makefile.test_pending run_test`

Uses `/tmp/datalogger_pending_test` for files.
