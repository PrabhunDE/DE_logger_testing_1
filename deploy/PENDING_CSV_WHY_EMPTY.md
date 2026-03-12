# Why pending_data folder exists but no CSV files?

## Two main reasons

### 1. Sends are succeeding (most common)

Data is **only** appended to CSV when **internet (HTTP) or MQTT is down** (OR condition).

- If **MQTT is enabled** and the broker is reachable → every send succeeds → we **never** call `add_to_pending_queue` → no `data_*.csv` files.
- If **HTTP is enabled** and the server is reachable → same.
- So the folder is created at startup (`init_pending_data_queue`), but CSV files appear only when at least one enabled path **fails**.

**What to do:** Disconnect network or make MQTT broker unreachable, then run for one or more sampling intervals. You should then see:
- Console: `Pending: one or more paths down, appending to CSV (FIFO when up).`
- Console: `Pending: saved .../data_N.csv (count 1)`
- New file: `pending_data/data_0.csv` (then `data_1.csv`, ...).

### 2. Init failed or path wrong (no ROOT_TEST_DEPLOY)

If the binary was **not** built with `ROOT_TEST_DEPLOY`:

- Code uses **SD path**: `/mnt/mmcblk0p1/Datalog/pending_data`.
- If the SD card is not mounted, `init_pending_data_queue` can fail (cannot create `/mnt/mmcblk0p1/Datalog`).
- Then the folder you see might be created elsewhere (e.g. by hand or another process), and the app would still try to write to the SD path and fail (e.g. `fopen` fails with errno 2 “No such file or directory”).

**What to do:** For testing without SD, build with **ROOT_TEST_DEPLOY** so the path is `/root/DEDatalogger_test/pending_data`. Our Docker deploy build uses this.

---

## Logs added to help debug

After rebuilding and running, watch the console:

- **`Pending: one or more paths down, appending to CSV (FIFO when up).`**  
  → Condition to add is met; we attempt to write.
- **`Pending: saved .../data_N.csv (count M)`**  
  → CSV file was written successfully.
- **`Pending: ERROR cannot create file ... (errno E)`**  
  → Directory missing or permission issue; check path and errno.
- **`Pending: skip - JSON empty (no data to queue).`**  
  → No payload to queue (e.g. no Modbus/data in this cycle).
- **`Pending: ERROR add_to_pending_queue failed (path/permission?).`**  
  → `add_to_pending_queue` returned false; check the message above for errno.

If you **never** see “Pending: one or more paths down”, then HTTP and MQTT are both succeeding and no data will be written to CSV until one of them is down.
