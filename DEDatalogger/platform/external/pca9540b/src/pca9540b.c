/*
 * pca9540b.c
 *
 *  Created on: 01-Sep-2021
 *      Author: innostech
 */
#include "../../../external/pca9540b/inc/pca9540b.h"

#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <stdbool.h>
#include <fcntl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include "../../platform/onion_omega2/interfaces/inc/I2C.h"

bool select_i2c_mux_channel(int channel)
{
	uint8_t txBuff[16] = { 0 };

	txBuff[0] = PCA9540B_CH0_INDEX + channel;

	if(-1 == ioctl(fd_i2c, I2C_SLAVE, PCA9540B_SLAVE_ADDRESS))
	{
		perror("ioctl failed for PCA9540B");
		return false;
	}

	write(fd_i2c, txBuff, 1);
	usleep(100000);
	return true;
}
