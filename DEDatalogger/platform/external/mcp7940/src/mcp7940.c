/*
 * mcp7940.c
 *
 *  Created on: 01-Sep-2021
 *      Author: innostech
 */

#ifndef PLATFORM_RTC_MCP7940_SRC_MCP7940_C_
#define PLATFORM_RTC_MCP7940_SRC_MCP7940_C_

#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#include <time.h>
#include <sys/ioctl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>

#include "../../pca9540b/inc/pca9540b.h"
#include "../../platform/onion_omega2/interfaces/inc/I2C.h"
#include "../../platform/onion_omega2/utils/inc/debugger.h"
#include "../../../external/mcp7940/inc/mcp7940.h"

char int_to_bcd(char data)
{
	char tens  =  data / 10;
	char units = data % 10;
	char bcd = (tens << 4 | units);
	return(bcd);
}

char bcd_to_int(char data)
{
	char value;
	value = (((data & 0xF0 ) >> 4) * 10) + (((data & 0x0F )));
	return(value);
}

void start_clock()
{
    char cmd[8];
    cmd[0] = 0x00; // The start register
    cmd[1] = 0x00;

	if(-1 == ioctl(fd_i2c, I2C_SLAVE, MCP7940_SLAVE_ADDRESS))
	{
		perror("ioctl failed for mcp7940");
		return;
	}

	write(fd_i2c, cmd, 1);

	usleep(100000);

	read(fd_i2c, cmd, 1);
    							//Cmd 0 now contains the value of the seconds regsiter
    cmd[1] = cmd[0] & 0x7F; 	//Move the seconds register value and clear the top bit
    cmd[0] = 0x00;         		//Set write location
    cmd[1] = cmd[1] | 0x80 ; 	//Now set the top bit

	write(fd_i2c, cmd, 2);

    cmd[0] = 0x03;
    cmd[1] = 0x01 << 3;

	write(fd_i2c, cmd, 2);

	usleep(100000);

}

int set_mcp7940_time(mcp7940_time_t *time_to_set)
{
	select_i2c_mux_channel(MCP7940_I2C_MUX_CHANNEL);
	//Write time to the Device
	char cmd[8];
	cmd[0] = 0x00; // The start register
	cmd[1] = int_to_bcd(time_to_set->sec);
	cmd[2] = int_to_bcd(time_to_set->min);
	cmd[3] = int_to_bcd(time_to_set->hour);
	//cmd[4] = int_to_bcd(_DayOfWeek) | 0x80;  //NB this will clear the PWR Fail and set VBat Enable
	cmd[5] = int_to_bcd(time_to_set->day);
	cmd[6] = int_to_bcd(time_to_set->month);
	cmd[7] = int_to_bcd(time_to_set->year - 2000);

	if(-1 == ioctl(fd_i2c, I2C_SLAVE, MCP7940_SLAVE_ADDRESS))
	{
		perror("ioctl failed for mcp7940");
		return -1;
	}

	write(fd_i2c, cmd, 8);
	sleep(1);
	start_clock();
	return(1);
}

uint32_t difftime_mcp7940(mcp7940_time_t mcp7940_time1, mcp7940_time_t mcp7940_time2)
{
	time_t time1 = 0;
	time_t time2 = 0;
	uint32_t difference = 0;

	struct tm tm_time1 = {
		.tm_year = mcp7940_time1.year - 1900,
		.tm_mon = mcp7940_time1.month - 1,
		.tm_mday = mcp7940_time1.day,
		.tm_hour = mcp7940_time1.hour,
		.tm_min = mcp7940_time1.min,
		.tm_sec = mcp7940_time1.sec
	};

	struct tm tm_time2 = {
		.tm_year = mcp7940_time2.year - 1900,
		.tm_mon = mcp7940_time2.month - 1,
		.tm_mday = mcp7940_time2.day,
		.tm_hour = mcp7940_time2.hour,
		.tm_min = mcp7940_time2.min,
		.tm_sec = mcp7940_time2.sec
	};

	time1 = mktime(&tm_time1);
	time2 = mktime(&tm_time2);
	difference = time2 - time1;
	if(difference < 0)
	{
		difference *= -1;
	}

	return difference;
}

int get_mcp7940_time(mcp7940_time_t *time_to_get)
{
	char cmd[7];
	cmd[0] = 0x00;

	select_i2c_mux_channel(MCP7940_I2C_MUX_CHANNEL);

	if(-1 == ioctl(fd_i2c, I2C_SLAVE, MCP7940_SLAVE_ADDRESS))
	{
		perror("ioctl failed for mcp7940");
		return -1;
	}

	write(fd_i2c, cmd, 1);

	usleep(100000);

	read(fd_i2c, cmd, 7);

	//Convert into numbers - note have to mask out the configuration bits as well
	time_to_get->day = bcd_to_int(cmd[4] & 0x3F);
	time_to_get->month = bcd_to_int(cmd[5] & 0x1F);
	time_to_get->year = bcd_to_int(cmd[6] & 0xFF) + 2000;
	time_to_get->hour = bcd_to_int(cmd[2] & 0x3F);            //Should handle 12 or 24 hour here.
	time_to_get->min = bcd_to_int(cmd[1] & 0x7F);
	time_to_get->sec = bcd_to_int(cmd[0] & 0x7F);

	DBG_INFO("Time from mcp7940 -> %i-%i-%i %i:%i:%i\n", time_to_get->year, time_to_get->month, time_to_get->day,
			time_to_get->hour, time_to_get->min, time_to_get->sec);

	return(0);
}

#endif /* PLATFORM_RTC_MCP7940_SRC_MCP7940_C_ */
