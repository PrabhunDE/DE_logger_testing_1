#!/usr/bin/env python3
"""
Test cases for pending data logic: internet||MQTT down -> save to CSV; once up -> publish (oldest first).
Uses same CSV format as pending_data.c: one row per file: timestamp,"<escaped_json>"
Run: python test_pending_logic.py  (or py -3 test_pending_logic.py on Windows)
"""
from pathlib import Path

TEST_DIR = None
PASSED = 0
FAILED = 0
PUBLISHED = []


def csv_escape(s):
    """Escape for CSV quoted field ("" for quote)."""
    return s.replace('"', '""')


def csv_unescape(s):
    """Unescape CSV quoted field."""
    return s.replace('""', '"')


def write_pending_csv(dir_path, data_id, timestamp, json_payload):
    """Write one pending CSV file (same format as pending_data.c)."""
    path = dir_path / f"data_{data_id}.csv"
    with open(path, "w", newline="") as f:
        f.write(f'{timestamp},"{csv_escape(json_payload)}"\n')
    return path


def parse_pending_csv_line(line):
    """Parse one CSV line: timestamp,"payload" -> (timestamp, payload)."""
    line = line.rstrip("\n\r")
    idx = line.find(",")
    if idx < 0:
        return None, None
    ts = line[:idx].strip()
    rest = line[idx + 1 :].strip()
    if not rest.startswith('"') or not rest.endswith('"'):
        return None, None
    payload = rest[1:-1]  # remove quotes
    payload = csv_unescape(payload)
    return ts, payload


def get_oldest_pending_file(dir_path):
    """Return (path, data_id) of oldest data_*.csv by id (FIFO)."""
    ids = []
    for f in dir_path.glob("data_*.csv"):
        try:
            n = int(f.stem.split("_")[1])
            ids.append((n, f))
        except (IndexError, ValueError):
            continue
    if not ids:
        return None, None
    ids.sort(key=lambda x: x[0])
    return ids[0][1], ids[0][0]


def publish_one(dir_path):
    """Simulate process_pending_queue: read oldest CSV, return payload and remove file."""
    path, data_id = get_oldest_pending_file(dir_path)
    if path is None:
        return None
    with open(path) as f:
        line = f.read()
    ts, payload = parse_pending_csv_line(line)
    if payload is None:
        return None
    path.unlink()
    return payload


def assert_eq(actual, expected, msg):
    global PASSED, FAILED
    if actual == expected:
        PASSED += 1
        print(f"  PASS: {msg}")
        return True
    FAILED += 1
    print(f"  FAIL: {msg} (expected {expected!r}, got {actual!r})")
    return False


def run_tests():
    global TEST_DIR, PUBLISHED
    # Use workspace dir so sandbox allows writes
    base = Path(__file__).resolve().parent
    TEST_DIR = base / "pending_test_dir"
    TEST_DIR.mkdir(exist_ok=True)
    for f in TEST_DIR.glob("data_*.csv"):
        f.unlink()
    print("=== Pending data logic tests (internet/MQTT down -> CSV; up -> publish) ===\n")
    print(f"Test dir: {TEST_DIR}\n")

    # TC1: When "down", data is saved to CSV file
    print("TC1: internet/MQTT down -> data saved in CSV file")
    write_pending_csv(TEST_DIR, 1, 1000000, '{"id":1,"value":42}')
    assert_eq(len(list(TEST_DIR.glob("data_*.csv"))), 1, "one CSV file created")
    with open(TEST_DIR / "data_1.csv") as f:
        line = f.read()
    ts, payload = parse_pending_csv_line(line)
    assert_eq(ts, "1000000", "timestamp in CSV")
    assert_eq('"id"' in payload and "42" in payload, True, "JSON payload in CSV")
    print()

    # TC2: Once "up", oldest is published first (FIFO)
    print("TC2: once up -> publish oldest first (FIFO)")
    for f in TEST_DIR.glob("data_*.csv"):
        f.unlink()
    write_pending_csv(TEST_DIR, 10, 1000, '{"order":1}')
    write_pending_csv(TEST_DIR, 11, 1001, '{"order":2}')
    write_pending_csv(TEST_DIR, 12, 1002, '{"order":3}')
    assert_eq(len(list(TEST_DIR.glob("data_*.csv"))), 3, "three CSV files")
    p1 = publish_one(TEST_DIR)
    assert_eq(p1, '{"order":1}', "first published is order 1")
    assert_eq(len(list(TEST_DIR.glob("data_*.csv"))), 2, "one file removed after publish")
    p2 = publish_one(TEST_DIR)
    assert_eq(p2, '{"order":2}', "second published is order 2")
    p3 = publish_one(TEST_DIR)
    assert_eq(p3, '{"order":3}', "third published is order 3")
    assert_eq(len(list(TEST_DIR.glob("data_*.csv"))), 0, "no files left")
    print()

    # TC3: CSV with commas and quotes in JSON
    print("TC3: CSV format with commas and quotes in JSON")
    for f in TEST_DIR.glob("data_*.csv"):
        f.unlink()
    json_with_quotes = '{"msg":"hello, \"world\""}'
    write_pending_csv(TEST_DIR, 20, 2000, json_with_quotes)
    with open(TEST_DIR / "data_20.csv") as f:
        line = f.read()
    ts, payload = parse_pending_csv_line(line)
    assert_eq(payload, json_with_quotes, "roundtrip JSON with quotes and comma")
    p = publish_one(TEST_DIR)
    assert_eq(p, json_with_quotes, "published payload correct")
    print()

    # TC4: Empty queue -> publish returns None
    print("TC4: no pending files -> publish returns None")
    for f in TEST_DIR.glob("data_*.csv"):
        f.unlink()
    assert_eq(publish_one(TEST_DIR), None, "publish when empty returns None")
    print()

    # TC5: Index file not required for CSV read (we only test CSV content)
    print("TC5: multiple add then publish all in order")
    for f in TEST_DIR.glob("data_*.csv"):
        f.unlink()
    for i in range(1, 6):
        write_pending_csv(TEST_DIR, i, 3000 + i, f'{{"seq":{i}}}')
    for i in range(1, 6):
        p = publish_one(TEST_DIR)
        assert_eq(p, f'{{"seq":{i}}}', f"publish seq {i}")
    assert_eq(len(list(TEST_DIR.glob("data_*.csv"))), 0, "all consumed")
    print()

    print("=== Results:", PASSED, "passed,", FAILED, "failed ===")
    for f in TEST_DIR.glob("data_*.csv"):
        f.unlink()
    if TEST_DIR.exists() and not any(TEST_DIR.iterdir()):
        TEST_DIR.rmdir()
    return FAILED == 0


if __name__ == "__main__":
    ok = run_tests()
    exit(0 if ok else 1)
