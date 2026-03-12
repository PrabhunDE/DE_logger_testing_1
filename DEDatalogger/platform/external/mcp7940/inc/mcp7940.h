/*
 * mcp7940.h
 *
 *  Created on: 01-Sep-2021
 *      Author: innostech
 */

#ifndef PLATFORM_EXTERNAL_MCP7940_INC_MCP7940_H_
#define PLATFORM_EXTERNAL_MCP7940_INC_MCP7940_H_

#define MCP7940_SLAVE_ADDRESS						(0x6F)
#define MCP7940_I2C_MUX_CHANNEL						(0)

#include <stdint.h>

typedef struct mcp7940_time_s
{
	int year;
	int month;
	int day;
	int hour;
	int min;
	int sec;
	int millisecond;
}mcp7940_time_t;

int get_mcp7940_time(mcp7940_time_t *time_to_get);
int set_mcp7940_time(mcp7940_time_t *time_to_set);
uint32_t difftime_mcp7940(mcp7940_time_t mcp7940_time1, mcp7940_time_t mcp7940_time2);

#endif /* PLATFORM_EXTERNAL_MCP7940_INC_MCP7940_H_ */
