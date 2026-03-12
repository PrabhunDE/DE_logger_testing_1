/*
 * mcp3428.c
 *
 *  Created on: 01-Sep-2021
 *      Author: innostech
 */

#include "../../../external/mcp3428/inc/mcp3428.h"

#include <fcntl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <stdio.h>
#include <math.h>

#include "../../pca9540b/inc/pca9540b.h"
#include "../../platform/onion_omega2/interfaces/inc/I2C.h"
#include "../../platform/onion_omega2/utils/inc/debugger.h"

bool read_mcp_3428(int channel, uint16_t *value_out)
{
	uint8_t config[8] = { 0 };
	uint8_t reg[8] = { 0 };
	uint8_t data[8] = { 0 };

	select_i2c_mux_channel(MCP3428_I2C_MUX_CHANNEL);

	if(-1 == ioctl(fd_i2c, I2C_SLAVE, MCP3428_SLAVE_ADDRESS))
	{
		perror("ioctl failed for MCP3428");
		return false;
	}

    config[0] = 0;
    config[0] = config[0]<<2;

    // Setting the Channel
    config[0] |= (channel);
    config[0] = config[0]<<1;

    // Setting the Conversion Mode
    config[0] |= 1;
    config[0] = config[0]<<2;
    config[0] = config[0]<<2;

    // Setting the PGA Gain
    config[0] |= (int)(log(1)/log(2));

    config[0] |= 128;

	write(fd_i2c, config, 1);

	usleep(100000);

	// Read 2 bytes of data from register(0x00)
	// raw_adc msb, raw_adc lsb

	write(fd_i2c, reg, 1);

	usleep(100000);

	if(read(fd_i2c, data, 2) != 2)
	{
		DBG_ERR("%s\n", "Failed to read from MCP3428");
		return false;
	}
	else
	{
		int raw_adc = 0;

		raw_adc = data[0];
		raw_adc &= 0b00001111;
		raw_adc = raw_adc << 8;
		raw_adc |= data[1];

		if(raw_adc > 2047)
		{
			raw_adc = raw_adc - 4096;
		}

		if(raw_adc < 0)
		{
			raw_adc = 0;
		}

		*value_out = raw_adc;

	}

	return true;
}

