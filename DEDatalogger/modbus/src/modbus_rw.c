/*
 * modbus_rw.c
 *
 *  Created on: 01-Jan-2022
 *      Author: innostech
 */

#include <stdbool.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <stddef.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include "../inc/modbus_rw.h"
#include "../inc/modbus_rw_cgi.h"
#include "../../platform/onion_omega2/utils/inc/debugger.h"

static modbus_rw_shm_t *modbus_rw_shm = NULL;

bool initialize_shared_memory_for_mb_rw( )
{
	DBG_INFO("%s\n", "Initializing shared memory for mobus read/write");

	mode_t mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH;
	int shmid = -1;
	key_t key = MB_RW_SHARED_MEMORY_KEY;

	shmid = shmget( key, sizeof(modbus_rw_shm_t), IPC_CREAT | mode);
	if(shmid < 0)
	{
		DBG_ERR("%s\n", "Shared memory init failed");
		return false;
	}

	modbus_rw_shm = (modbus_rw_shm_t *) shmat(shmid, NULL, 0);

	if(modbus_rw_shm == (void *) -1)
	{
		DBG_ERR("%s\n", "Shared memory attach failed");
		return false;
	}

	memset(modbus_rw_shm, 0, sizeof(modbus_rw_shm_t));

	return true;
}

bool is_modbus_rw_cmd_received_from(modbus_rw_cmd_source_t cmd_source)
{
	bool status = false;

	switch(cmd_source)
	{
	case MODBUS_RW_CMD_SRC_SMS:
	{
		//TODO:- Check whether command received via SMS
		break;
	}
	case MODBUS_RW_CMD_SRC_MQTT:
	{
		//TODO:- Check whether command received via MQTT
		break;
	}
	case MODBUS_RW_CMD_SRC_CGI:
	{
		//TODO:-SHM Sync
		status = modbus_rw_shm->tx_ready;
		if(status)
			modbus_rw_shm->tx_ready = 0;
		break;
	}
	default:
	{
		break;
	}
	}

	return status;
}

void *modbus_rw_cmd_handler(void *none)
{
	while(true)
	{
		modbus_rw_cmd_source_t cmd_source = MODBUS_RW_CMD_SRC_CGI; //Max number in enum
		while(cmd_source)
		{
			if(is_modbus_rw_cmd_received_from(cmd_source))
			{
				switch(cmd_source)
				{
				case MODBUS_RW_CMD_SRC_SMS:
				{
					//TODO:- Process cmd received via SMS
					break;
				}
				case MODBUS_RW_CMD_SRC_MQTT:
				{
					//TODO:- Process cmd received via MQTT
					break;
				}
				case MODBUS_RW_CMD_SRC_CGI:
				{
					process_mb_rw_cmd_from_cgi(&(modbus_rw_shm->req_resp));
					modbus_rw_shm->rx_ready = 1;
					break;
				}
				default:
				{
					break;
				}
				}
			}

			cmd_source--;
			usleep(100000);
		}
		usleep(100000);
	}

	return NULL;
}

bool start_modbus_rw_cmd_handler()
{
	pthread_t modbus_rw_cmd_handler_id = NULL;

	if(!initialize_shared_memory_for_mb_rw())
	{
		DBG_ERR("%s\n", "Failed to initialize shared memory for modbus read/write");
	}

	if(pthread_create(&modbus_rw_cmd_handler_id, NULL, modbus_rw_cmd_handler, NULL))
	{
	    perror("ERROR creating thread for modbus_rw_cmd_handler");
	    return false;
	}

	return true;
}
