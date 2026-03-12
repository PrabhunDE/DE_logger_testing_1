/*
 * rs232.c
 *
 *  Created on: 11-Apr-2022
 *      Author: innostech
 */

#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <pthread.h>
#include "../inc/rs232.h"
#include "../../platform/onion_omega2/utils/inc/debugger.h"

static pthread_t rs232_thread_id;
pthread_mutex_t rs232_data_mutex;
char *rs232_temp_buff = NULL;
bool data_copied = false;

static void init_rs232_mutex_lock()
{
    if(0 != pthread_mutex_init(&rs232_data_mutex, NULL))
    {
        DBG_ERR("%s\n", "Failed to create mutex lock for RS232 read");
    }
}

void *rs232_read_thread(void *args)
{
    int *fd_rs232 = (int *)args;
    rs232_temp_buff = (char*)malloc(sizeof(char) * RS232_READ_BUFF_SIZE);
    size_t read_bytes = 0;
    init_rs232_mutex_lock();
    while(1)
    {
        pthread_mutex_lock(&rs232_data_mutex);
        if(data_copied)
        {
            read_bytes = 0;
            data_copied = false;
        }
        read_bytes += read(*fd_rs232, rs232_temp_buff + read_bytes, RS232_READ_BUFF_SIZE);
        pthread_mutex_unlock(&rs232_data_mutex);
        usleep(10000);
    }
}

bool start_rs232_thread(int *fd_rs232)
{
    if(0 == pthread_create(&rs232_thread_id, NULL, rs232_read_thread, fd_rs232))
    {
        LOG("%s\n", "RS232 read thread started");
        return true;
    }
    else
    {
        LOG("%s\n", "Failed to start RS232 read thread");
    }
    return false;
}