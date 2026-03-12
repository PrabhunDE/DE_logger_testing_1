/*
 * modbus_rw_cgi.c
 *
 *  Created on: 03-Jan-2022
 *      Author: innostech
 */
#include <modbus.h>
#include <string.h>
#include <errno.h>
#include "../inc/modbus_rw_cgi.h"
#include "../inc/modbus_rw.h"
#include "../inc/modbus_rtu.h"
#include "../../platform/onion_omega2/utils/inc/debugger.h"
#include "../../platform/onion_omega2/utils/inc/utils.h"
#include "../../platform/onion_omega2/utils/inc/cJSON.h"

static bool update_mb_rw_resp_file(mb_rw_resp_file_data_t *mb_rw_resp_file_data)
{
	char *mb_resp_json = NULL;
	FILE *fp = NULL;
	fp = fopen(MB_RESPONSE_FILE_PATH, "w");
	if(NULL != fp)
	{
		cJSON *root = cJSON_CreateObject();
	    cJSON_AddStringToObject(root, "action", mb_rw_resp_file_data->action);
	    cJSON_AddStringToObject(root, "status", mb_rw_resp_file_data->status);
	    cJSON_AddStringToObject(root, "address", mb_rw_resp_file_data->address);
	    cJSON_AddStringToObject(root, "value", mb_rw_resp_file_data->value);
	    cJSON_AddStringToObject(root, "error", mb_rw_resp_file_data->error);

	    mb_resp_json = cJSON_Print(root);

	    fprintf(fp, "%s", mb_resp_json);
	    fclose(fp);

	    cJSON_Delete(root);
	}
	else
	{
		DBG_ERR("Failed to open file [filename -> %s] for writing\n", MB_RESPONSE_FILE_PATH);
		return false;
	}

	return true;
}

/**
 * @retval: 0 for write; 1 for read
 */
uint8_t return_action_from_fun_code(uint8_t fun_code)
{
	if((MODBUS_FC_WRITE_SINGLE_COIL == fun_code) ||
	   (MODBUS_FC_WRITE_SINGLE_REGISTER == fun_code) ||
	   (MODBUS_FC_WRITE_MULTIPLE_REGISTERS == fun_code))
	{
		return 0;
	}
	else
	{
		return 1;
	}
}

void process_mb_rw_cmd_from_cgi(modbus_rw_req_resp_t *req_resp)
{
	mb_rw_resp_file_data_t mb_rw_resp_file_data = { 0 };

	DBG_PRINT("%s\n", "Received modbus read/write command from CGI");
	DBG_PRINT("Baud rate : %d\n", req_resp->baudrate);
	DBG_PRINT("Data bit : %d\n", req_resp->data_bit);
	DBG_PRINT("Stop bit : %d\n", req_resp->stop_bit);
	DBG_PRINT("Slave ID : %d\n", req_resp->slave_id);
	DBG_PRINT("Function code : %d\n", req_resp->function_code);
	DBG_PRINT("Starting address : %d\n", req_resp->start_address);
	DBG_PRINT("Data type : %s\n", (req_resp->data_type) ? "float" : "integer");
	DBG_PRINT("Length : %d\n", req_resp->length);

	if(-1 == process_single_mb_command(req_resp))
	{
		DBG_ERR("Failed to process modbus single command!\nError : %s\n", modbus_strerror(errno));
		strcpy(mb_rw_resp_file_data.status, "Failed");
		strcpy(mb_rw_resp_file_data.error, modbus_strerror(errno));
		if((0x01 == req_resp->function_code) || (0x02 == req_resp->function_code))
		{
			strcpy(mb_rw_resp_file_data.error, "Function code is not yet supported");
		}
	}
	else
	{
		strcpy(mb_rw_resp_file_data.status, "Success");
		strcpy(mb_rw_resp_file_data.error, "Nil");

		if(0 == return_action_from_fun_code(req_resp->function_code))
		{

		}
		else
		{
			if(0 == req_resp->data_type)
			{
				if(1 == req_resp->length)
				{
					sprintf(mb_rw_resp_file_data.value, "%d", req_resp->resp_buff[0]);
				}
				else if(2 == req_resp->length)
				{
					sprintf(mb_rw_resp_file_data.value, "%d", MODBUS_GET_INT32_FROM_INT16(req_resp->resp_buff, 0));
				}
				else
				{
					sprintf(mb_rw_resp_file_data.value, "%lld", MODBUS_GET_INT64_FROM_INT16(req_resp->resp_buff, 0));
				}
			}
			else
			{
				if(2 == req_resp->length)
				{
					sprintf(mb_rw_resp_file_data.value, "%f", modbus_get_float(req_resp->resp_buff));
				}
				else
				{
					sprintf(mb_rw_resp_file_data.value, "%f", modbus_get_double(req_resp->resp_buff));
				}
			}
		}
	}

	sprintf(mb_rw_resp_file_data.address, "%d", req_resp->start_address);

	if(0 == return_action_from_fun_code(req_resp->function_code) )
	{
		strcpy(mb_rw_resp_file_data.action, "Write");
	}
	else
	{
		strcpy(mb_rw_resp_file_data.action, "Read");
	}

	if(!update_mb_rw_resp_file(&mb_rw_resp_file_data))
	{
		DBG_ERR("%s\n", "Failed to update modbus read/wrire response file");
	}
}
