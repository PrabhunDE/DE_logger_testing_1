/*
 * pending_data.c
 *
 *  Created on: 17-Dec-2024
 *      Author: DE-Datalogger
 *  
 *  Description: Implementation of pending data queue management.
 *  When connection is lost, data is stored and sent later one-by-one
 *  when connection is restored.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include <pthread.h>

#include "../inc/pending_data.h"
#ifdef TEST_PENDING_DATA
#include <stdio.h>
#define DBG_PRINT(fmt, ...)  fprintf(stderr, fmt, ##__VA_ARGS__)
#define DBG_INFO(fmt, ...)   fprintf(stderr, fmt, ##__VA_ARGS__)
#define DBG_ERR(fmt, ...)    fprintf(stderr, fmt, ##__VA_ARGS__)
#undef PENDING_DATA_DIR
#undef PENDING_DATA_INDEX_FILE
#define PENDING_DATA_DIR                "/tmp/datalogger_pending_test"
#define PENDING_DATA_INDEX_FILE         "/tmp/datalogger_pending_test/index.dat"
#elif defined(ROOT_TEST_DEPLOY)
/* Use SD card path from pending_data.h; fallback to /tmp if SD read-only */
#include "../../platform/onion_omega2/utils/inc/debugger.h"
#else
#include "../../platform/onion_omega2/utils/inc/debugger.h"
#endif

/* Global pending data queue */
static pending_data_queue_t pending_queue = { 0 };

#if !defined(TEST_PENDING_DATA)
/* Runtime pending path: try SD first, fallback to /tmp if SD not writable (e.g. errno 30) */
static char s_pending_data_dir[256];
static char s_pending_index_file[280];
static int s_pending_path_initialized = 0;
#endif

/* Mutex for thread-safe queue access */
static pthread_mutex_t pending_queue_mutex = PTHREAD_MUTEX_INITIALIZER;

/**
 * @brief Check if directory exists
 */
static bool check_dir_exists(const char *path)
{
    DIR *dir = opendir(path);
    if (dir)
    {
        closedir(dir);
        return true;
    }
    return false;
}

/**
 * @brief Create directory if it doesn't exist
 */
static bool create_dir_if_not_exists(const char *path)
{
    if (!check_dir_exists(path))
    {
        if (mkdir(path, 0777) == -1)
        {
            DBG_ERR("Failed to create directory: %s\n", path);
            return false;
        }
    }
    return true;
}

/**
 * @brief Save queue state to index file
 */
static bool save_queue_state(void)
{
#if defined(TEST_PENDING_DATA)
    FILE *fp = fopen(PENDING_DATA_INDEX_FILE, "wb");
#else
    FILE *fp = fopen(s_pending_index_file, "wb");
#endif
    if (fp == NULL)
    {
        DBG_ERR("Failed to open pending data index file for writing: %s\n", "");
        return false;
    }

    fwrite(&pending_queue, sizeof(pending_data_queue_t), 1, fp);
    fclose(fp);
    return true;
}

/**
 * @brief Load queue state from index file
 */
static bool load_queue_state(void)
{
#if defined(TEST_PENDING_DATA)
    FILE *fp = fopen(PENDING_DATA_INDEX_FILE, "rb");
#else
    FILE *fp = fopen(s_pending_index_file, "rb");
#endif
    if (fp == NULL)
    {
        /* File doesn't exist, initialize fresh queue */
        memset(&pending_queue, 0, sizeof(pending_data_queue_t));
        pending_queue.initialized = true;
        return save_queue_state();
    }

    fread(&pending_queue, sizeof(pending_data_queue_t), 1, fp);
    fclose(fp);
    pending_queue.initialized = true;
    return true;
}

/**
 * @brief Generate filename for a pending data entry (CSV)
 */
static void get_pending_data_filename(uint32_t data_id, char *filename, size_t len)
{
#if defined(TEST_PENDING_DATA)
    snprintf(filename, len, "%s/data_%u.csv", PENDING_DATA_DIR, data_id);
#else
    snprintf(filename, len, "%s/data_%u.csv", s_pending_data_dir, data_id);
#endif
}

/**
 * @brief Escape string for CSV (double quotes -> "")
 */
static void csv_escape_and_write(FILE *fp, const char *json_data)
{
    fputc('"', fp);
    if (json_data) {
        for (const char *p = json_data; *p; p++) {
            if (*p == '"')
                fputs("\"\"", fp);
            else
                fputc(*p, fp);
        }
    }
    fputc('"', fp);
}

/**
 * @brief Parse one CSV line: "timestamp,\"payload\"", return payload (caller must free)
 */
static bool parse_csv_line_to_payload(const char *line, char *payload, size_t payload_size)
{
    const char *comma = strchr(line, ',');
    if (!comma || (size_t)(comma - line) >= 63)
        return false;
    /* After comma: optional space, then opening quote */
    const char *start = comma + 1;
    while (*start == ' ')
        start++;
    if (*start != '"')
        return false;
    start++;
    /* Copy payload, unescaping "" -> " */
    size_t j = 0;
    for (const char *p = start; *p && j < payload_size - 1; p++) {
        if (*p == '"') {
            if (*(p + 1) == '"') {
                payload[j++] = '"';
                p++;
            } else {
                /* Closing quote */
                payload[j] = '\0';
                return true;
            }
        } else {
            payload[j++] = *p;
        }
    }
    payload[j] = '\0';
    return (j > 0);
}

bool init_pending_data_queue(void)
{
    pthread_mutex_lock(&pending_queue_mutex);

#if !defined(TEST_PENDING_DATA)
    /* Set pending path once: try SD first; if not writable (e.g. errno 30) use /tmp fallback */
    if (!s_pending_path_initialized)
    {
        const char *fallback = "/tmp/Datalogger_pending";
        strncpy(s_pending_data_dir, PENDING_DATA_DIR, sizeof(s_pending_data_dir) - 1);
        s_pending_data_dir[sizeof(s_pending_data_dir) - 1] = '\0';
        snprintf(s_pending_index_file, sizeof(s_pending_index_file), "%s/index.dat", s_pending_data_dir);

#if !defined(ROOT_TEST_DEPLOY)
        if (!create_dir_if_not_exists("/mnt/mmcblk0p1/Datalog"))
        {
            strncpy(s_pending_data_dir, fallback, sizeof(s_pending_data_dir) - 1);
            s_pending_data_dir[sizeof(s_pending_data_dir) - 1] = '\0';
            snprintf(s_pending_index_file, sizeof(s_pending_index_file), "%s/index.dat", s_pending_data_dir);
        }
#endif
        if (!create_dir_if_not_exists(s_pending_data_dir))
        {
            printf("Pending: SD path not available, using fallback %s\n", fallback);
            strncpy(s_pending_data_dir, fallback, sizeof(s_pending_data_dir) - 1);
            s_pending_data_dir[sizeof(s_pending_data_dir) - 1] = '\0';
            snprintf(s_pending_index_file, sizeof(s_pending_index_file), "%s/index.dat", s_pending_data_dir);
            create_dir_if_not_exists(s_pending_data_dir);
        }
        else
        {
            char probe[300];
            snprintf(probe, sizeof(probe), "%s/.writable", s_pending_data_dir);
            FILE *f = fopen(probe, "w");
            if (f)
            {
                fclose(f);
                remove(probe);
            }
            else
            {
                printf("Pending: SD path not writable (errno %d), using fallback %s\n", errno, fallback);
                strncpy(s_pending_data_dir, fallback, sizeof(s_pending_data_dir) - 1);
                s_pending_data_dir[sizeof(s_pending_data_dir) - 1] = '\0';
                snprintf(s_pending_index_file, sizeof(s_pending_index_file), "%s/index.dat", s_pending_data_dir);
                create_dir_if_not_exists(s_pending_data_dir);
            }
        }
        s_pending_path_initialized = 1;
    }
#endif

#if defined(TEST_PENDING_DATA)
    if (!create_dir_if_not_exists(PENDING_DATA_DIR))
    {
        pthread_mutex_unlock(&pending_queue_mutex);
        return false;
    }
#else
    if (!create_dir_if_not_exists(s_pending_data_dir))
    {
        pthread_mutex_unlock(&pending_queue_mutex);
        return false;
    }
#endif

    /* Load existing queue state */
    if (!load_queue_state())
    {
        pthread_mutex_unlock(&pending_queue_mutex);
        return false;
    }

    DBG_PRINT("Pending data queue initialized. Count: %u\n", pending_queue.count);
    pthread_mutex_unlock(&pending_queue_mutex);
    return true;
}

bool add_to_pending_queue(const char *json_data, time_t timestamp)
{
    if (json_data == NULL || strlen(json_data) == 0)
    {
        DBG_ERR("%s", "Pending queue: skip add (NULL or empty JSON)\n");
        return false;
    }

    pthread_mutex_lock(&pending_queue_mutex);

    /* Check if queue is full */
    if (pending_queue.count >= MAX_PENDING_DATA_ENTRIES)
    {
        DBG_ERR("Pending data queue is full! Dropping oldest entry: %s\n", "");
        
        /* Remove oldest entry to make room */
        char oldest_file[512];
        get_pending_data_filename(pending_queue.head, oldest_file, sizeof(oldest_file));
        remove(oldest_file);
        pending_queue.head = (pending_queue.head + 1) % MAX_PENDING_DATA_ENTRIES;
        pending_queue.count--;
    }

    /* Create new data file */
    char filename[256];
    get_pending_data_filename(pending_queue.next_data_id, filename, sizeof(filename));

    FILE *fp = fopen(filename, "w");
    if (fp == NULL)
    {
        printf("Pending: ERROR cannot create file %s (errno %d)\n", filename, errno);
        DBG_ERR("Failed to create pending data file: %s (errno %d)\n", filename, errno);
        pthread_mutex_unlock(&pending_queue_mutex);
        return false;
    }

    /* Write one CSV row: timestamp,"escaped_json" (SD card, no data loss) */
    fprintf(fp, "%ld,", timestamp);
    csv_escape_and_write(fp, json_data);
    fputc('\n', fp);
    fclose(fp);

    /* Update queue state */
    pending_queue.tail = pending_queue.next_data_id;
    pending_queue.next_data_id++;
    pending_queue.count++;

    /* Save queue state */
    save_queue_state();

    printf("Pending: saved %s (count %u)\n", filename, pending_queue.count);
    DBG_PRINT("Added data to pending queue. ID: %u, Count: %u\n",
              pending_queue.tail, pending_queue.count);

    pthread_mutex_unlock(&pending_queue_mutex);
    return true;
}

uint32_t get_pending_count(void)
{
    uint32_t count;
    pthread_mutex_lock(&pending_queue_mutex);
    count = pending_queue.count;
    pthread_mutex_unlock(&pending_queue_mutex);
    return count;
}

#if !defined(TEST_PENDING_DATA)
/** Return number of data_*.csv files in dir (0 if dir missing or error) */
static uint32_t count_pending_files_in_dir(const char *dirpath)
{
    DIR *d = opendir(dirpath);
    uint32_t n = 0;
    if (!d) return 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (strstr(e->d_name, "data_") != NULL && strstr(e->d_name, ".csv") != NULL)
            n++;
    }
    closedir(d);
    return n;
}
#endif

bool has_pending_data(void)
{
    if (get_pending_count() > 0)
        return true;
#if !defined(TEST_PENDING_DATA)
    /* Queue state may be empty (e.g. after fallback) but dir may have files - check actual dir(s) */
    if (count_pending_files_in_dir(s_pending_data_dir) > 0)
        return true;
    if (strcmp(s_pending_data_dir, PENDING_DATA_DIR) != 0 && count_pending_files_in_dir(PENDING_DATA_DIR) > 0)
        return true;
#endif
    return false;
}

bool process_pending_queue(bool (*send_func)(const char *data))
{
    if (send_func == NULL || !has_pending_data())
    {
        return false;
    }

    pthread_mutex_lock(&pending_queue_mutex);

    /* Find the next pending data file to process (oldest by file id across current dir and, if different, SD dir) */
    struct dirent *entry;
    char oldest_file[512] = { 0 };
    time_t oldest_time = 0;
    uint32_t oldest_id = UINT32_MAX;
    bool found = false;
    const char *dirs_to_scan[2];
    int ndirs = 0;
    int from_primary = 1;
#if defined(TEST_PENDING_DATA)
    dirs_to_scan[0] = PENDING_DATA_DIR;
    ndirs = 1;
#else
    dirs_to_scan[0] = s_pending_data_dir;
    ndirs = 1;
    if (strcmp(s_pending_data_dir, PENDING_DATA_DIR) != 0) {
        dirs_to_scan[1] = PENDING_DATA_DIR;
        ndirs = 2;
    }
#endif

    {
        int d;
        for (d = 0; d < ndirs; d++) {
            DIR *dir = opendir(dirs_to_scan[d]);
            if (dir == NULL) continue;
            while ((entry = readdir(dir)) != NULL) {
                if (strstr(entry->d_name, "data_") != NULL &&
                    strstr(entry->d_name, ".csv") != NULL) {
                    uint32_t file_id;
                    if (sscanf(entry->d_name, "data_%u.csv", &file_id) == 1) {
                        if (!found || file_id < oldest_id) {
                            oldest_id = file_id;
                            snprintf(oldest_file, sizeof(oldest_file), "%s/%s", dirs_to_scan[d], entry->d_name);
                            found = true;
                        }
                    }
                }
            }
            closedir(dir);
        }
    }

    if (!found)
    {
        pending_queue.count = 0;
        save_queue_state();
        pthread_mutex_unlock(&pending_queue_mutex);
        return false;
    }

#if !defined(TEST_PENDING_DATA)
    /* When using fallback, files on SD are not in queue state; only update state when removing from primary dir */
    {
        size_t plen = strlen(s_pending_data_dir);
        from_primary = (strncmp(oldest_file, s_pending_data_dir, plen) == 0 && (oldest_file[plen] == '/' || oldest_file[plen] == '\0'));
    }
#endif

    /* Read the pending data file (CSV: timestamp,"payload") */
    FILE *fp = fopen(oldest_file, "r");
    if (fp == NULL)
    {
        DBG_ERR("Failed to open pending data file: %s\n", oldest_file);
        pthread_mutex_unlock(&pending_queue_mutex);
        return false;
    }

    char line_buf[MAX_PENDING_DATA_SIZE];
    if (fgets(line_buf, sizeof(line_buf), fp) == NULL)
    {
        fclose(fp);
        remove(oldest_file);
        if (from_primary) { pending_queue.count--; save_queue_state(); }
        pthread_mutex_unlock(&pending_queue_mutex);
        return false;
    }
    fclose(fp);

    /* First field is timestamp */
    oldest_time = atol(line_buf);

    /* Parse CSV to get payload (JSON) for sending */
    char *json_data = (char *)malloc(MAX_PENDING_DATA_SIZE);
    if (json_data == NULL)
    {
        pthread_mutex_unlock(&pending_queue_mutex);
        return false;
    }
    if (!parse_csv_line_to_payload(line_buf, json_data, MAX_PENDING_DATA_SIZE))
    {
        free(json_data);
        remove(oldest_file);
        if (from_primary) { pending_queue.count--; save_queue_state(); }
        pthread_mutex_unlock(&pending_queue_mutex);
        return false;
    }

    /* Skip truncated payload (e.g. CSV line was cut by fgets); must look like complete JSON */
    {
        size_t jlen = strlen(json_data);
        if (jlen < 2 || json_data[0] != '{' || json_data[jlen - 1] != '}')
        {
            DBG_ERR("Pending entry %u: truncated/incomplete JSON (drop), not sending\n", oldest_id);
            remove(oldest_file);
            if (from_primary) { pending_queue.count--; save_queue_state(); }
            pthread_mutex_unlock(&pending_queue_mutex);
            free(json_data);
            return false;
        }
    }

    pthread_mutex_unlock(&pending_queue_mutex);

    /* Try to send the data */
    DBG_INFO("Sending pending data ID: %u (from %ld)\n", oldest_id, oldest_time);
    bool send_result = send_func(json_data);
    free(json_data);

    if (send_result)
    {
        pthread_mutex_lock(&pending_queue_mutex);
        remove(oldest_file);
        if (from_primary) {
            pending_queue.count--;
            pending_queue.head = oldest_id + 1;
            save_queue_state();
        }
        DBG_PRINT("Successfully sent pending data ID: %u. Remaining: %u\n",
                  oldest_id, pending_queue.count);
        pthread_mutex_unlock(&pending_queue_mutex);

        /* Add delay between sending pending entries to avoid bulk sending */
        usleep(PENDING_DATA_SEND_DELAY_MS * 1000);
        return true;
    }

    DBG_ERR("Failed to send pending data ID: %u\n", oldest_id);
    return false;
}

bool remove_from_pending_queue(uint32_t data_id)
{
    pthread_mutex_lock(&pending_queue_mutex);

    char filename[256];
    get_pending_data_filename(data_id, filename, sizeof(filename));

    if (remove(filename) == 0)
    {
        pending_queue.count--;
        save_queue_state();
        pthread_mutex_unlock(&pending_queue_mutex);
        return true;
    }

    pthread_mutex_unlock(&pending_queue_mutex);
    return false;
}

void cleanup_old_pending_data(time_t max_age_seconds)
{
    pthread_mutex_lock(&pending_queue_mutex);

#if defined(TEST_PENDING_DATA)
    DIR *dir = opendir(PENDING_DATA_DIR);
#else
    DIR *dir = opendir(s_pending_data_dir);
#endif
    if (dir == NULL)
    {
        pthread_mutex_unlock(&pending_queue_mutex);
        return;
    }

    time_t current_time = time(NULL);
    struct dirent *entry;
    char filepath[512];

    while ((entry = readdir(dir)) != NULL)
    {
        if (strstr(entry->d_name, "data_") != NULL && 
            strstr(entry->d_name, ".csv") != NULL)
        {
#if defined(TEST_PENDING_DATA)
            snprintf(filepath, sizeof(filepath), "%s/%s", PENDING_DATA_DIR, entry->d_name);
#else
            snprintf(filepath, sizeof(filepath), "%s/%s", s_pending_data_dir, entry->d_name);
#endif
            FILE *fp = fopen(filepath, "r");
            if (fp != NULL)
            {
                char line[128];
                if (fgets(line, sizeof(line), fp) != NULL)
                {
                    /* CSV first field is timestamp */
                    time_t file_time = atol(line);
                    if ((current_time - file_time) > max_age_seconds)
                    {
                        fclose(fp);
                        remove(filepath);
                        pending_queue.count--;
                        DBG_PRINT("Removed old pending data file: %s\n", entry->d_name);
                        continue;
                    }
                }
                fclose(fp);
            }
        }
    }

    closedir(dir);
    save_queue_state();
    pthread_mutex_unlock(&pending_queue_mutex);
}
