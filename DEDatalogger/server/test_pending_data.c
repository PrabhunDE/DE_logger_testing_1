/*
 * Manual test harness for pending_data logic.
 * Build (from repo root or server): 
 *   gcc -DTEST_PENDING_DATA -I inc -I ../../platform/onion_omega2/utils/inc \
 *       -o test_pending_data test_pending_data.c src/pending_data.c -lpthread
 * Run: ./test_pending_data
 * Uses /tmp/datalogger_pending_test for files (no /Datalog required).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define MKDIR(path, mode) _mkdir(path)
#else
#define MKDIR(path, mode) mkdir(path, mode)
#endif

#include "inc/pending_data.h"

#define TEST_DIR "/tmp/datalogger_pending_test"
#define ASSERT(c, msg) do { if (!(c)) { fprintf(stderr, "FAIL: %s\n", (msg)); fails++; } else { passes++; } } while(0)

static int passes, fails;
static char last_received_json[4096];
static int send_callback_invoked;

/* Callback that always succeeds and records payload */
static bool send_ok_callback(const char *data)
{
    send_callback_invoked = 1;
    if (data)
        strncpy(last_received_json, data, sizeof(last_received_json) - 1);
    last_received_json[sizeof(last_received_json) - 1] = '\0';
    return true;
}

/* Callback that always fails */
static bool send_fail_callback(const char *data)
{
    (void)data;
    send_callback_invoked = 1;
    return false;
}

static int count_pending_files(void)
{
    DIR *d = opendir(TEST_DIR);
    int n = 0;
    if (!d) return 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (strstr(e->d_name, "data_") && strstr(e->d_name, ".csv"))
            n++;
    }
    closedir(d);
    return n;
}

static void cleanup_test_dir(void)
{
    char path[512];
    DIR *d = opendir(TEST_DIR);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        snprintf(path, sizeof(path), "%s/%s", TEST_DIR, e->d_name);
        remove(path);
    }
    closedir(d);
    remove(TEST_DIR "/index.dat");
}

int main(void)
{
    passes = fails = 0;

    /* Ensure test dir exists (init will create it) */
    MKDIR(TEST_DIR, 0777);
    cleanup_test_dir();

    printf("=== Pending data manual tests ===\n\n");

    /* TC: init */
    ASSERT(init_pending_data_queue(), "init_pending_data_queue");
    ASSERT(get_pending_count() == 0, "count 0 after init");
    ASSERT(!has_pending_data(), "no pending after init");

    /* TC: add with null/empty */
    ASSERT(!add_to_pending_queue(NULL, time(NULL)), "add NULL rejected");
    ASSERT(!add_to_pending_queue("", time(NULL)), "add empty rejected");
    ASSERT(get_pending_count() == 0, "count still 0");

    /* TC: add one entry */
    ASSERT(add_to_pending_queue("{\"id\":1}", time(NULL)), "add one");
    ASSERT(get_pending_count() == 1, "count 1");
    ASSERT(has_pending_data(), "has_pending_data");
    ASSERT(count_pending_files() == 1, "one file on disk");

    /* TC: process one - send success */
    send_callback_invoked = 0;
    last_received_json[0] = '\0';
    ASSERT(process_pending_queue(send_ok_callback), "process_pending_queue sent one");
    ASSERT(send_callback_invoked, "callback invoked");
    ASSERT(strstr(last_received_json, "\"id\":1") != NULL, "received correct JSON");
    ASSERT(get_pending_count() == 0, "count 0 after send");
    ASSERT(count_pending_files() == 0, "no files after send");

    /* TC: process when empty */
    ASSERT(!process_pending_queue(send_ok_callback), "process empty returns false");

    /* TC: add three, send one at a time (order) */
    ASSERT(add_to_pending_queue("{\"order\":1}", time(NULL)), "add 1");
    ASSERT(add_to_pending_queue("{\"order\":2}", time(NULL)), "add 2");
    ASSERT(add_to_pending_queue("{\"order\":3}", time(NULL)), "add 3");
    ASSERT(get_pending_count() == 3, "count 3");

    ASSERT(process_pending_queue(send_ok_callback), "send first");
    ASSERT(strstr(last_received_json, "\"order\":1") != NULL, "first payload order 1");
    ASSERT(get_pending_count() == 2, "count 2");

    ASSERT(process_pending_queue(send_ok_callback), "send second");
    ASSERT(strstr(last_received_json, "\"order\":2") != NULL, "second payload order 2");
    ASSERT(get_pending_count() == 1, "count 1");

    ASSERT(process_pending_queue(send_ok_callback), "send third");
    ASSERT(strstr(last_received_json, "\"order\":3") != NULL, "third payload order 3");
    ASSERT(get_pending_count() == 0, "count 0");

    /* TC: send failure - entry kept */
    ASSERT(add_to_pending_queue("{\"keep\":1}", time(NULL)), "add for fail test");
    send_callback_invoked = 0;
    ASSERT(!process_pending_queue(send_fail_callback), "process returns false on send fail");
    ASSERT(send_callback_invoked, "callback invoked");
    ASSERT(get_pending_count() == 1, "count still 1");
    ASSERT(count_pending_files() == 1, "file still on disk");
    /* Clean: send it successfully so queue is empty for next tests */
    process_pending_queue(send_ok_callback);

    /* TC: persistence - init again and add, then re-init and check count */
    ASSERT(init_pending_data_queue(), "re-init");
    ASSERT(add_to_pending_queue("{\"persist\":1}", time(NULL)), "add for persist");
    uint32_t c = get_pending_count();
    ASSERT(c == 1, "count 1 before re-init");
    ASSERT(init_pending_data_queue(), "init again");
    ASSERT(get_pending_count() == 1, "count still 1 after re-init (persistence)");
    process_pending_queue(send_ok_callback);

    printf("\n=== Results: %d passed, %d failed ===\n", passes, fails);
    cleanup_test_dir();
    return fails ? 1 : 0;
}
