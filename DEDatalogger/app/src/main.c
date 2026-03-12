/*
 * main.c
 *
 *  Created on: 15-Aug-2021
 *      Author: innostech
 */

#include "../inc/main.h"

/**
 * @brief Entry point of the program
 * @param void
 * @return int 
 */
int main(void)
{
	system_init();

	LOG("Running Datalogger v%d.%d.%d", BUILD_VERSION_MAJOR, BUILD_VERSION_MINOR, BUILD_VERSION_PATCH);	
	
	while(1)
	{
		run_statemachine();
		usleep(1000);
	}

	return 0;
}

