/*
 * I2C.h
 *
 *  Created on: 01-Sep-2021
 *      Author: innostech
 */

#ifndef PLATFORM_ONION_OMEGA2_INTERFACES_INC_I2C_H_
#define PLATFORM_ONION_OMEGA2_INTERFACES_INC_I2C_H_

#include <stdint.h>
#include <stdbool.h>

#define I2C_DEV_NAME	"/dev/i2c-0"

extern int fd_i2c;

bool open_i2c_dev(char *i2c_portname);
bool close_i2c_dev(void);
int8_t i2c_read(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint8_t length);
int8_t i2c_write(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint8_t length);
int8_t i2c_read_word(uint16_t dev_addr, uint8_t reg_addr, uint16_t *data, uint8_t length);
int8_t i2c_write_word(uint16_t dev_addr, uint8_t reg_addr, uint16_t *data, uint8_t length);

#endif /* PLATFORM_ONION_OMEGA2_INTERFACES_INC_I2C_H_ */
