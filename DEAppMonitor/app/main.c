/*
 * main.c
 *
 *  Created on: 09-Oct-2021
 *      Author: innostech
 */

#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <errno.h>
#include "main.h"

void wait_for_next_interval()
{
	uint32_t i = STATUS_CHECK_INTERVAL;

	while(i--)
	{
		printf("\rTime remaining: %d Min %d Sec   ", i/60, i%60);
		sleep(1);
		fflush(stdout);
	}

	printf("\n\n");
}

bool is_app_running()
{
	//TODO:- Check whether Application is running or not
	return true;
}

bool alive_flag_available()
{
	if(0 == access(ALIVE_FLAG_NAME, F_OK))
	{
		//Remove status flag
		remove(ALIVE_FLAG_NAME);
		return true;
	}

	return false;
}

app_status_t return_app_status()
{
	app_status_t status;

	if(!is_app_running())
	{
		status = TERMINATED;
	}
	else if(!alive_flag_available())
	{
		status = HANGED;
	}
	else
	{
		status = RUNNING;
	}

	return status;
}

void trigger_reset_handler()
{
	printf("Restarting System...\n");
	sleep(3);
	system("reboot");
	sleep(5);
}

void restart_app()
{
	char cmd[64] = { 0 };
	printf("Restarting Application %s\n", APP_NAME);
	sprintf(cmd, "/etc/init.d/%s restart", APP_NAME);
	system(cmd);
}

int main()
{
	printf("Starting AppMonitor %s\n", BUILD_VERSION);
	app_status_t status;

	while(1)
	{
		wait_for_next_interval();

		status = return_app_status();

		switch(status)
		{
		case RUNNING:
		{
			printf("Application %s is running\n", APP_NAME);
			break;
		}
		case HANGED:
		{
			trigger_reset_handler();
			break;
		}
		case TERMINATED:
		{
			restart_app();
			break;
		}
		default:
		{
			printf("Invalid app status received!\n");
		}
		}
	}

	return 0;
}
