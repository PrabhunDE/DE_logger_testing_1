/*
 * modbus_rw_cgi.h
 *
 *  Created on: 03-Jan-2022
 *      Author: innostech
 */

#ifndef MODBUS_INC_MODBUS_RW_CGI_H_
#define MODBUS_INC_MODBUS_RW_CGI_H_

#include "../../modbus/inc/modbus_rw.h"

#define MB_RESPONSE_FILE_PATH			    "/etc/Datalogger/mb_response.json"

typedef struct mb_rw_resp_file_data_s
{
	char action[16];
	char status[16];
	char address[16];
	char value[64];
	char error[256];
}mb_rw_resp_file_data_t;

void process_mb_rw_cmd_from_cgi(modbus_rw_req_resp_t *req_resp);

#endif /* MODBUS_INC_MODBUS_RW_CGI_H_ */
