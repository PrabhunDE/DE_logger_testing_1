/*
 * mb_read_write.c
 *
 *  Created on: 31-Dec-2021
 *      Author: innostech
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <time.h>
#include "../utils/utils.h"

static modbus_rw_shm_t *shared_memory = NULL;

bool initialize_shared_memory( )
{
	mode_t mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH;
	int shmid = -1;
	key_t key = MB_RW_SHARED_MEMORY_KEY;

	shmid = shmget( key, sizeof(modbus_rw_shm_t), IPC_CREAT | mode);
	if(shmid < 0)
	{
		printf("%s\n", "Shared memory init failed");
		return false;
	}

	shared_memory = (modbus_rw_shm_t *) shmat(shmid, NULL, 0);

	if(shared_memory == (void *) -1)
	{
		printf("%s\n", "Shared memory attach failed");
		return false;
	}

	memset(shared_memory, 0, sizeof(modbus_rw_shm_t));

	return true;
}

bool parse_data_from_frontend(char *data)
{
	char *token = NULL;
	char *start = NULL;

	token = strtok(data, ",");
	while(NULL != token)
	{
		if(strstr(token,"mbrw_slave_id") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				shared_memory->slave_id = atoi(&start[1]);
			}
		}
		else if(strstr(token,"mbrw_baudrate") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				shared_memory->baudrate = atoi(&start[1]);
			}
		}
		else if(strstr(token,"mbrw_data_bit") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				shared_memory->data_bit = 9;//atoi(&start[1]);
			}
		}
		else if(strstr(token,"mbrw_stop_bit") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				shared_memory->stop_bit = atoi(&start[1]);
			}
		}
		else if(strstr(token,"mbrw_parity:none") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				  if(0 == strcmp(&start[1], "even"))
					  shared_memory->parity = 'E';
				  else if(0 == strcmp(&start[1], "odd"))
					  shared_memory->parity = 'O';
				  else
					  shared_memory->parity = 'N';
			}
		}
		else if(strstr(token,"mbrw_func_code") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				shared_memory->function_code = atoi(&start[1]);
			}
		}
		else if(strstr(token,"mbrw_address") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				shared_memory->start_address = atoi(&start[1]);
			}
		}
		else if(strstr(token,"mbrw_data_type") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				if(0 == strcmp(&start[1], "INT16"))
				{
					shared_memory->length = 1;
					shared_memory->data_type = 0;
				}
				else if(0 == strcmp(&start[1], "INT32"))
				{
					shared_memory->length = 2;
					shared_memory->data_type = 0;
				}
				else if(0 == strcmp(&start[1], "INT64"))
				{
					shared_memory->length = 4;
					shared_memory->data_type = 0;
				}
				else if(0 == strcmp(&start[1], "FP32"))
				{
					shared_memory->length = 2;
					shared_memory->data_type = 1;
				}
				else if(0 == strcmp(&start[1], "FP64"))
				{
					shared_memory->length = 4;
					shared_memory->data_type = 1;
				}
				else
				{
					shared_memory->length = 1;
					shared_memory->data_type = 0;
				}
			}
		}
		token = strtok(NULL, ",");
	}

	return true;
}

void wait_for_response()
{
	time_t start_time = time(NULL);
	time_t stop_time = start_time + MB_RW_TIMEOUT;
	while(!(shared_memory->rx_ready))
	{
		if(stop_time <= time(NULL))
		{
			break;
		}
	}
}

int run_modbus_rw_cmd(char *data)
{
	replace(data, "=", ":");
	replace(data, "\n", "\0");

	if(NULL == strstr(data,"mbrw_slave_id:"))
	{
		printf("<P>Error in invocation<P>");
		return 0;
	}

	if(initialize_shared_memory())
	{
		if(NULL != shared_memory)
		{
			if(parse_data_from_frontend(data))
			{
				shared_memory->rx_ready = 0;
				shared_memory->tx_ready = 1;

				wait_for_response();
			}
		}
	}

	return 0;
}


