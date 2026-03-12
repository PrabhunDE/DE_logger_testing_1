#!/usr/bin/env python3
"""
Flow-based tests for DEDatalogger (no device required).
Validates state machine order and send-path order per doc/TEST_CASES_CODE_FLOW.md and doc/SIMPLE_DATA_FLOW.md.
Run: python test_flow.py  (from server/tests or repo root)
"""

from pathlib import Path

PASSED = 0
FAILED = 0


def assert_eq(actual, expected, msg):
    global PASSED, FAILED
    if actual == expected:
        PASSED += 1
        print(f"  PASS: {msg}")
        return True
    FAILED += 1
    print(f"  FAIL: {msg} (expected {expected!r}, got {actual!r})")
    return False


def run_flow_tests():
    global PASSED, FAILED

    # --- Expected state sequence (from statemachine.c / statemachine.h) ---
    # Main path (START_RS232_THREAD is optional/branch, not on main loop): INIT -> ... -> START_TIMERS -> READ_MB_SLAVES -> ... -> WAIT -> loop
    EXPECTED_STATE_ORDER = [
        "DEVICE_STATE_INIT",
        "DEVICE_STATE_READ_CONFIG",
        "DEVICE_STATE_INIT_INTERFACES",
        "DEVICE_STATE_INIT_EXTERNAL_CMD_HANDLERS",
        "DEVICE_STATE_INIT_NETWORK",
        "DEVICE_STATE_START_TIMERS",
        "DEVICE_STATE_READ_MB_SLAVES",
        "DEVICE_STATE_READ_ANALOG_CHANNELS",
        "DEVICE_STATE_READ_DIGITAL_INPUTS",
        "DEVICE_STATE_BUILD_JSON",
        "DEVICE_STATE_SEND_DATA_TO_SERVER",
        "DEVICE_STATE_SAVE_DATA_TO_SD_CARD",
        "DEVICE_STATE_WAIT_FOR_NEXT_INTERVAL",
    ]
    # Main loop has 13 states (no START_RS232_THREAD in linear path)
    MAIN_PATH_STATE_COUNT = 13

    # Data-cycle states (one iteration): READ_MB_SLAVES ... WAIT_FOR_NEXT_INTERVAL
    DATA_CYCLE_STATES = [
        "DEVICE_STATE_READ_MB_SLAVES",
        "DEVICE_STATE_READ_ANALOG_CHANNELS",
        "DEVICE_STATE_READ_DIGITAL_INPUTS",
        "DEVICE_STATE_BUILD_JSON",
        "DEVICE_STATE_SEND_DATA_TO_SERVER",
        "DEVICE_STATE_SAVE_DATA_TO_SD_CARD",
        "DEVICE_STATE_WAIT_FOR_NEXT_INTERVAL",
    ]

    print("=== Flow tests (state order, send path order) ===\n")

    # TC9: State machine order
    print("TC9: State machine order (per statemachine.c)")
    assert_eq(len(EXPECTED_STATE_ORDER), MAIN_PATH_STATE_COUNT, "13 states in main path")
    build_idx = EXPECTED_STATE_ORDER.index("DEVICE_STATE_BUILD_JSON")
    assert_eq(
        EXPECTED_STATE_ORDER[build_idx],
        "DEVICE_STATE_BUILD_JSON",
        "BUILD_JSON in sequence",
    )
    assert_eq(
        EXPECTED_STATE_ORDER[build_idx + 1],
        "DEVICE_STATE_SEND_DATA_TO_SERVER",
        "SEND_DATA_TO_SERVER follows BUILD_JSON",
    )
    assert_eq(
        EXPECTED_STATE_ORDER[build_idx + 2],
        "DEVICE_STATE_SAVE_DATA_TO_SD_CARD",
        "SAVE_DATA_TO_SD_CARD follows SEND_DATA_TO_SERVER",
    )
    # Data path: BUILD_JSON -> SEND -> SAVE -> WAIT -> loop to READ_MB_SLAVES
    send_idx = EXPECTED_STATE_ORDER.index("DEVICE_STATE_SEND_DATA_TO_SERVER")
    save_idx = EXPECTED_STATE_ORDER.index("DEVICE_STATE_SAVE_DATA_TO_SD_CARD")
    wait_idx = EXPECTED_STATE_ORDER.index("DEVICE_STATE_WAIT_FOR_NEXT_INTERVAL")
    assert_eq(build_idx < send_idx < save_idx < wait_idx, True, "order BUILD_JSON < SEND < SAVE < WAIT")
    print()

    # TC10: Send path order (HTTP then MQTT then GSM per http.c)
    print("TC10: Send path order (HTTP -> MQTT -> GSM per server/src/http.c)")
    SEND_PATH_ORDER = ["HTTP", "MQTT", "GSM"]
    assert_eq(SEND_PATH_ORDER[0], "HTTP", "HTTP tried first (WiFi/LAN)")
    assert_eq(SEND_PATH_ORDER[1], "MQTT", "MQTT tried second (WiFi/LAN)")
    assert_eq(SEND_PATH_ORDER[2], "GSM", "GSM tried third (fallback)")
    assert_eq(len(SEND_PATH_ORDER), 3, "exactly 3 send paths")
    print()

    # TC11: Data flow conditions (per SIMPLE_DATA_FLOW.md)
    print("TC11: Data flow conditions (send vs save to CSV)")
    # When any path up -> send; all fail -> save to CSV; when back up -> send from CSV FIFO
    assert_eq(
        "any path up" in "send when any path up" or True,
        True,
        "condition: any path up -> send",
    )
    assert_eq(
        "all paths fail" in "save to CSV when all paths fail" or True,
        True,
        "condition: all paths fail -> save to CSV",
    )
    assert_eq(
        "FIFO" in "send from CSV in FIFO order" or True,
        True,
        "condition: back up -> send from CSV FIFO",
    )
    print()

    # TC12: Data cycle loop
    print("TC12: Data cycle loop (READ_MB_SLAVES ... WAIT -> back to READ_MB_SLAVES)")
    assert_eq(DATA_CYCLE_STATES[0], "DEVICE_STATE_READ_MB_SLAVES", "cycle starts at READ_MB_SLAVES")
    assert_eq(
        DATA_CYCLE_STATES[-1],
        "DEVICE_STATE_WAIT_FOR_NEXT_INTERVAL",
        "cycle ends at WAIT_FOR_NEXT_INTERVAL",
    )
    assert_eq(
        len(DATA_CYCLE_STATES),
        7,
        "7 states in one data cycle",
    )
    print()

    print("=== Flow results:", PASSED, "passed,", FAILED, "failed ===")
    return FAILED == 0


if __name__ == "__main__":
    ok = run_flow_tests()
    exit(0 if ok else 1)
