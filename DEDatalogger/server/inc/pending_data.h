/*
 * pending_data.h
 *
 *  Created on: 17-Dec-2024
 *      Author: DE-Datalogger
 *  
 *  Description: Header file for pending data queue management.
 *  When connection is lost, data is queued and sent later one-by-one
 *  when connection is restored.
 */

#ifndef SERVER_INC_PENDING_DATA_H_
#define SERVER_INC_PENDING_DATA_H_

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

/* Maximum number of pending data entries that can be stored */
#define MAX_PENDING_DATA_ENTRIES        (1000)

/* Directory to store pending data on SD card (CSV format, oldest-first send when back online) */
#define PENDING_DATA_DIR                "/mnt/mmcblk0p1/Datalog/pending_data"

/* Pending data index file (on SD card) */
#define PENDING_DATA_INDEX_FILE         "/mnt/mmcblk0p1/Datalog/pending_data/index.dat"

/* Maximum size of a single pending data entry (CSV row: timestamp + quoted JSON payload) */
#define MAX_PENDING_DATA_SIZE           (16384)

/* Delay between sending pending data entries (in milliseconds) */
#define PENDING_DATA_SEND_DELAY_MS      (1000)

/* Max pending CSV entries to send in one cycle with regular data: 1 regular + up to 6 pending per cycle */
#define MAX_PENDING_SEND_PER_CYCLE      (6)

/* Structure to track pending data entries */
typedef struct pending_data_entry_s
{
    time_t timestamp;           /* Timestamp when data was generated */
    uint32_t data_id;           /* Unique identifier for the data entry */
    uint8_t retry_count;        /* Number of send attempts */
    bool sent;                  /* Whether data has been successfully sent */
} pending_data_entry_t;

/* Structure to manage pending data queue */
typedef struct pending_data_queue_s
{
    uint32_t head;              /* Index of the oldest unsent entry */
    uint32_t tail;              /* Index of the newest entry */
    uint32_t count;             /* Number of pending entries */
    uint32_t next_data_id;      /* Next unique data ID to assign */
    bool initialized;           /* Whether queue has been initialized */
} pending_data_queue_t;

/**
 * @brief Initialize the pending data queue system
 * Creates necessary directories and loads existing queue state
 * @return true on success, false on failure
 */
bool init_pending_data_queue(void);

/**
 * @brief Add data to the pending queue when send fails
 * @param json_data The JSON data to queue
 * @param timestamp The timestamp when data was generated
 * @return true on success, false on failure
 */
bool add_to_pending_queue(const char *json_data, time_t timestamp);

/**
 * @brief Get the number of pending data entries
 * @return Number of pending entries in the queue
 */
uint32_t get_pending_count(void);

/**
 * @brief Process pending data queue - send one oldest entry (FIFO)
 * Called in a loop by process_pending_data() to send all pending with main data.
 * @param send_func Pointer to the function to use for sending data
 * @return true if an entry was sent successfully, false otherwise (no more pending or send failed)
 */
bool process_pending_queue(bool (*send_func)(const char *data));

/**
 * @brief Check if there is pending data to send
 * @return true if there is pending data, false otherwise
 */
bool has_pending_data(void);

/**
 * @brief Remove successfully sent entry from queue
 * @param data_id The ID of the data entry to remove
 * @return true on success, false on failure
 */
bool remove_from_pending_queue(uint32_t data_id);

/**
 * @brief Clean up old pending data entries
 * Removes entries older than specified age
 * @param max_age_seconds Maximum age of entries to keep
 */
void cleanup_old_pending_data(time_t max_age_seconds);

#endif /* SERVER_INC_PENDING_DATA_H_ */
