/*
 * GPIO.c
 *
 *  Created on: 03-Sep-2021
 *      Author: innostech
 */

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "../inc/GPIO.h"

int gpio_get_level(char gpio_pin[16])
{
	FILE *fp = NULL;
	char filename[256] = { 0 };
	int status = 0;

	sprintf(filename, "/sys/class/gpio/gpio%s/value", gpio_pin);

	fp = fopen("/sys/class/gpio/gpio14/value", "r");

	if(NULL != fp)
	{
		fscanf(fp, "%d", &status);
		fclose(fp);
		return status;
	}

	return -1;
}
