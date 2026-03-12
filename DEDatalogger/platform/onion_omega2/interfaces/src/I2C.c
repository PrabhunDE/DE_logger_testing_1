/*
 * I2C.c
 *
 *  Created on: 01-Sep-2021
 *      Author: innostech
 */

#include <fcntl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <stdbool.h>
#include "../inc/I2C.h"
#include "../../utils/inc/debugger.h"

int fd_i2c = 0;

bool open_i2c_dev(char *i2c_portname)
{
	if ((fd_i2c = open(i2c_portname, O_RDWR)) < 0)
	{
		DBG_ERR("Could not open device : %d\n", fd_i2c);
		return false;
	}
	return true;
}

bool close_i2c_dev(void)
{
	close(fd_i2c);

	return true;
}

int8_t i2c_read(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint8_t length)
{
    uint8_t outbuf = 0;
    struct i2c_rdwr_ioctl_data packets = { 0 };
    struct i2c_msg messages[2] = { 0 };

    outbuf = reg_addr;
    messages[0].addr  = dev_addr;
    messages[0].flags = 0;
    messages[0].len   = sizeof(outbuf);
    messages[0].buf   = &outbuf;

    /* The data will get returned in this structure */
    messages[1].addr  = dev_addr;
    messages[1].flags = I2C_M_RD/* | I2C_M_NOSTART*/;
    messages[1].len   = length;
    messages[1].buf   = data;

    packets.msgs      = messages;
    packets.nmsgs     = 2;

  //  DBG_PRINT("%s\n", "ioctl read");

    if(ioctl(fd_i2c, I2C_RDWR, &packets) < 0) {
    	perror("ioctl:");
    	DBG_ERR("%s", "I2C Unable to read data\n");
        return -1;
    }

 //   DBG_PRINT("%s\n", "ioctl read done");

	return 0;
}

int8_t i2c_write(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint8_t length)
{
	struct i2c_rdwr_ioctl_data ioctl_data = { 0 };
	struct i2c_msg msgs = { 0 };
    uint8_t writeBuf[128] = { 0 };
    int r = 0;

    if(reg_addr != 0xFF) {
        writeBuf[0] = reg_addr;
        memcpy(&writeBuf[1], data, length);
    } else {
        memcpy(&writeBuf[0], data, length);
    }

    memset(&ioctl_data, 0, sizeof(ioctl_data));

    msgs.addr = dev_addr;
    msgs.buf = writeBuf;
    msgs.flags = 0;
    msgs.len = length + 1;
    ioctl_data.msgs = &msgs;
    ioctl_data.nmsgs = 1;

    r = ioctl(fd_i2c, I2C_RDWR, &ioctl_data);
    if (r < 0)
    {
    	perror("ioctl:");
    	DBG_ERR("%s", "ioctl i2c write failed\n");
    	return -1;
    }

  //  DBG_PRINT("%s\n", "ioctl write done");
    return 0;
}
