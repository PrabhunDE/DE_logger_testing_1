/*
 * modbus_rtu.h
 *
 *  Created on: 20-Aug-2021
 *      Author: innostech
 */

#ifndef MODBUS_INC_MODBUS_RTU_H_
#define MODBUS_INC_MODBUS_RTU_H_

#include <stdint.h>
#include "../../modbus/inc/modbus_rw.h"

#define MAX_PARAM_PER_MB_SLAVE				(100)

#define	MODBUS_UART							"/dev/ttyS1"

typedef enum mb_data_type_e
{
	INT16 = 0,
	UINT16,   /* 16-bit unsigned: use when sensor sends 0–65535 (e.g. irradiance); INT16 would show 32768–65535 as negative */
	INT32,
	INT64,
	FLOAT32,
	FLOAT64
}mb_data_type_t;

typedef enum modbus_bus_e
{
	RTU_RS232 = 0,
	RTU_RS485 = 1,
	TCP
}modbus_bus_t;

typedef struct mb_slave_comm_info_s
{
	uint8_t slave_id;
	uint8_t data_bit;
	uint8_t stop_bit;
	modbus_bus_t modbus_bus;
	uint32_t polling_interval;
	char parity[16];
	char baudrate[16];
	char device_id[64];
}mb_slave_comm_info_t;

typedef struct mb_slave_reg_info_s
{
 	uint32_t starting_address;
 	uint8_t function_code;
	char param_name[64];
	mb_data_type_t datatype;
	uint8_t reg_count;
}mb_slave_reg_info_t;

typedef struct mb_slave_info_s
{
	mb_slave_comm_info_t comm_info;
	mb_slave_reg_info_t *reg_info[MAX_PARAM_PER_MB_SLAVE];
}__attribute__((__packed__)) mb_slave_info_t;

int process_single_mb_command(modbus_rw_req_resp_t *req_resp);

#endif /* MODBUS_INC_MODBUS_RTU_H_ */
