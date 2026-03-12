/*
 * modbus_rw.h
 *
 *  Created on: 01-Jan-2022
 *      Author: innostech
 */

#ifndef MODBUS_INC_MODBUS_RW_H_
#define MODBUS_INC_MODBUS_RW_H_

#include <stdint.h>
#include <stdbool.h>

#define MB_RW_SHARED_MEMORY_KEY				(0x123)

typedef struct modbus_rw_req_resp_s
{
	uint8_t data_bit;
	uint8_t stop_bit;
	uint8_t parity;
	uint8_t slave_id;
	uint8_t function_code;
	uint8_t length;
	uint8_t data_type; //0 for int, 1 for float
	uint8_t resp_len;
	uint32_t start_address;
	uint16_t baudrate;
	uint16_t value[4];
	uint16_t resp_buff[32];
}modbus_rw_req_resp_t;

typedef struct modbus_rw_shm_s
{
	uint8_t tx_ready;
	uint8_t rx_ready;
	modbus_rw_req_resp_t req_resp;
}__attribute__((__packed__)) modbus_rw_shm_t;

typedef enum modbus_rw_cmd_source_e
{
	MODBUS_RW_CMD_SRC_NONE = 0,
	MODBUS_RW_CMD_SRC_SMS,
	MODBUS_RW_CMD_SRC_MQTT,
	MODBUS_RW_CMD_SRC_CGI
}modbus_rw_cmd_source_t;

typedef struct modbus_rw_cmd_desc_s
{

}modbus_rw_cmd_desc_t;

bool start_modbus_rw_cmd_handler();

#endif /* MODBUS_INC_MODBUS_RW_H_ */
