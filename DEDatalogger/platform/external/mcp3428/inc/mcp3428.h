/*
 * mcp3428.h
 *
 *  Created on: 01-Sep-2021
 *      Author: innostech
 */

#ifndef PLATFORM_EXTERNAL_MCP3428_INC_MCP3428_H_
#define PLATFORM_EXTERNAL_MCP3428_INC_MCP3428_H_

#include <stdbool.h>
#include <stdint.h>

#define MCP3428_SLAVE_ADDRESS				(0x68)

#define MCP3428_CH0_MASK					(0x10)
#define MCP3428_CH1_MASK					(0x30)
#define MCP3428_CH2_MASK					(0x50)
#define MCP3428_CH3_MASK					(0x70)

#define MCP3428_I2C_MUX_CHANNEL				(1)


bool read_mcp_3428(int channel, uint16_t *value_out);

#endif /* PLATFORM_EXTERNAL_MCP3428_INC_MCP3428_H_ */
