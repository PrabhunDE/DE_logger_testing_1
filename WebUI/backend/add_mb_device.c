/*
 * add_mb_device.c
 *
 *  Created on: 24-Jul-2021
 *      Author: anoop
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include "../utils/utils.h"
#include "cJSON.h"

static mb_device_info_t mb_device_info = { 0 };

static mb_reg_conf_mode_t get_mb_reg_conf_mode(char *data)
{
	if(NULL != strstr(data, "regConfFromDb"))
	{
		return REG_CONF_FROM_DB;
	}

	return REG_CONF_FROM_CGI;
}

static void parse_comm_info(char *data)
{
	char *token = NULL;
	char *start = NULL;
	uint8_t i = 0;
	char temp_data[MAXINPUT] = { 0 };

	memcpy(&temp_data, data, MAXINPUT);

	token = strtok(temp_data, ",");
	while(i++ <= 10)
	{
		if(NULL != token)
		{
			if(NULL != (start = strstr(token, "device_id:")))
			{
				strcpy(mb_device_info.communication_info.device_id, &start[strlen("device_id:")]);
			}
			else if(NULL != (start = strstr(token, "slave_id:")))
			{
				strcpy(mb_device_info.communication_info.slave_id, &start[strlen("slave_id:")]);
			}
			else if(NULL != (start = strstr(token, "poll_interval:")))
			{
				strcpy(mb_device_info.communication_info.poll_interval, &start[strlen("poll_interval:")]);
			}
			else if(NULL != (start = strstr(token, "baudrate:")))
			{
				strcpy(mb_device_info.communication_info.baudrate, &start[strlen("baudrate:")]);
			}
			else if(NULL != (start = strstr(token, "start_bit:")))
			{
				mb_device_info.communication_info.start_bit = atoi(&start[strlen("start_bit:")]);
			}
			else if(NULL != (start = strstr(token, "stop_bit:")))
			{
				mb_device_info.communication_info.stop_bit = atoi(&start[strlen("stop_bit:")]);
			}
			else if(NULL != (start = strstr(token, "parity:")))
			{
				strcpy(mb_device_info.communication_info.parity, &start[strlen("parity:")]);
			}
			else if(NULL != (start = strstr(token, "mb_db_item:")))
			{
				strcpy(mb_device_info.communication_info.db_file_name, &start[strlen("mb_db_item:")]);
			}
			else if(NULL != (start = strstr(token, "device_bus:")))
			{
				strcpy(mb_device_info.communication_info.db_file_name, &start[strlen("mb_db_item:")]);
				if(0 == strcmp(&start[strlen("mb_db_item:")], "rs232"))
				{
					mb_device_info.communication_info.modbus_bus = RTU_RS232;
				}
				else if(0 == strcmp(&start[strlen("mb_db_item:")], "rs485"))
				{
					mb_device_info.communication_info.modbus_bus = RTU_RS485;
				}
				else
				{
					mb_device_info.communication_info.modbus_bus = TCP;
				}
			}
			token = strtok(NULL,",");
		}
	}
}

static void save_mb_device_info(int param_count, mb_reg_conf_mode_t reg_conf_mode)
{
	FILE *fp = NULL;
	char *jsonData = NULL;
	char filename[256] = { 0 };
	int var = 0;
	char param_index[16] = { 0 };
	char db_file_name[512] = { 0 };
	FILE *db_fp = NULL;
	char db_json_string[MB_CONFIG_FILE_SIZE_MAX] = { 0 };

    cJSON *dev_info = cJSON_CreateObject();
    cJSON *param_info[MAX_REG_COUNT] = { NULL } ;

	opendir(MB_DEVICE_INFO_FILE_PATH);
	if(ENOENT == errno)
	{
		var = mkdir(MB_DEVICE_INFO_FILE_PATH, S_IRWXU | S_IRWXG | S_IRWXO | S_IXOTH);
		if(!var)
		{
			//Directory created
		}
	}

	sprintf(filename, "%s/%s.json", MB_DEVICE_INFO_FILE_PATH, mb_device_info.communication_info.device_id);

	fp = fopen(filename, "w");
	if(NULL != fp)
	{	
		if(REG_CONF_FROM_CGI == reg_conf_mode)
		{
			cJSON_AddStringToObject(dev_info, "deviceId", mb_device_info.communication_info.device_id);
			cJSON_AddNumberToObject(dev_info, "modbusBus", mb_device_info.communication_info.modbus_bus);
			cJSON_AddStringToObject(dev_info, "slaveId", mb_device_info.communication_info.slave_id);
			cJSON_AddStringToObject(dev_info, "poll_interval", mb_device_info.communication_info.poll_interval);
			cJSON_AddStringToObject(dev_info, "baudrate", mb_device_info.communication_info.baudrate);
			cJSON_AddNumberToObject(dev_info, "startbit", mb_device_info.communication_info.start_bit);
			cJSON_AddNumberToObject(dev_info, "stopbit", mb_device_info.communication_info.stop_bit);
			cJSON_AddStringToObject(dev_info, "parity", mb_device_info.communication_info.parity);
			var = 0;
			while(1)
			{
				sprintf(param_index, "param%d", var);
				cJSON_AddItemToObject( dev_info, param_index, param_info[var] = cJSON_CreateObject());
				cJSON_AddNumberToObject(param_info[var], "starting_address", mb_device_info.parameter_info[var]->starting_address);
				cJSON_AddStringToObject(param_info[var], "function_code", mb_device_info.parameter_info[var]->function_code);
				cJSON_AddStringToObject(param_info[var], "data_type", mb_device_info.parameter_info[var]->data_type);
				//cJSON_AddStringToObject(param_info[var], "parameter_name", mb_device_info.parameter_info[var]->param_name);
				var++;
				if(var >= param_count)
				{
					break;
				}
			}
		}
		else
		{
			sprintf(db_file_name, "%s/%s.json", MB_DEVICE_DATABASE_PATH, mb_device_info.communication_info.db_file_name);
			db_fp = fopen(db_file_name, "r");
			if(NULL != db_fp)
			{
				size_t newLen = fread(db_json_string, sizeof(char), MB_CONFIG_FILE_SIZE_MAX, db_fp);
				db_json_string[newLen++] = '\0';
				fclose(db_fp);
				dev_info = cJSON_Parse(db_json_string);
				cJSON_AddStringToObject(dev_info, "deviceId", mb_device_info.communication_info.device_id);
				cJSON_AddNumberToObject(dev_info, "modbusBus", mb_device_info.communication_info.modbus_bus);
				cJSON_AddStringToObject(dev_info, "slaveId", mb_device_info.communication_info.slave_id);
				cJSON_AddStringToObject(dev_info, "poll_interval", mb_device_info.communication_info.poll_interval);
				cJSON_AddStringToObject(dev_info, "baudrate", mb_device_info.communication_info.baudrate);
				cJSON_AddNumberToObject(dev_info, "startbit", mb_device_info.communication_info.start_bit);
				cJSON_AddNumberToObject(dev_info, "stopbit", mb_device_info.communication_info.stop_bit);
				cJSON_AddStringToObject(dev_info, "parity", mb_device_info.communication_info.parity);
			}
		}
	}

	if(NULL != dev_info)
	{
		jsonData = cJSON_Print(dev_info);
		fprintf(fp, "%s", jsonData);
		cJSON_Delete(dev_info);
	}
}

static void parse_form_data(char *data)
{
	char *token = NULL;
	char *start = NULL;
	char address_key[16] = { 0 };
	char fun_code_key[16] = { 0 };
	char reg_cnt_key[16] = { 0 };
	char param_key[16] = { 0 };
	char temp_data[MAXINPUT] = { 0 };
	uint8_t i = 0;
	int param_info_cnt = 0;
	uint16_t paramCnt = 0;
	mb_reg_conf_mode_t mb_reg_conf_mode = REG_CONF_FROM_DB;

	paramCnt = MAX_REG_COUNT;
	parse_comm_info(data);
	mb_reg_conf_mode = get_mb_reg_conf_mode(data);

	if(REG_CONF_FROM_CGI == mb_reg_conf_mode)
	{
		start = strstr(data, "regAddress");
		strcpy(temp_data, start);
		token = strtok(temp_data, ",");

		paramCnt *= 3;

		while(++i)
		{
			sprintf(address_key, "regAddress%d:", i);
			sprintf(fun_code_key, "funCode%d:", i);
			sprintf(reg_cnt_key, "regCnt%d:", i);
			sprintf(param_key, "paramName%d:", i);

			if(NULL != token)
			{
				if(NULL != (start = strstr(token, address_key)))
				{
					mb_device_info.parameter_info[param_info_cnt] = (mb_device_param_info_t *)malloc(sizeof(mb_device_param_info_t));

					mb_device_info.parameter_info[param_info_cnt]->starting_address = atoi(&start[strlen(address_key)]);

					token = strtok(NULL,",");
					if(NULL != (start = strstr(token, fun_code_key)))
					{
						strcpy(mb_device_info.parameter_info[param_info_cnt]->function_code, &start[strlen(fun_code_key)]);
					}

					token = strtok(NULL,",");
					if(NULL != (start = strstr(token, reg_cnt_key)))
					{
						strcpy(mb_device_info.parameter_info[param_info_cnt]->data_type, &start[strlen(reg_cnt_key)]);
					}
/*
					token = strtok(NULL,",");
					if(NULL != (start = strstr(token, param_key)))
					{
						strcpy(mb_device_info.parameter_info[param_info_cnt]->param_name, &start[strlen(param_key)]);
					}
*/
					token = strtok(NULL,",");
					param_info_cnt++;
				}
			}

			if(i >= paramCnt)
			{
				break;
			}
		}
	}
	else
	{
		//Register configurations will be taking from Database file
	}

	save_mb_device_info(param_info_cnt, mb_reg_conf_mode);

#if 0
	printf("<BR>param info count : %d", param_info_cnt);
	printf("<BR>Device ID : %s", mb_device_info.communication_info.device_id);
	printf("<BR>Slave ID : %s", mb_device_info.communication_info.slave_id);
	printf("<BR>Polling Interval : %s", mb_device_info.communication_info.poll_interval);
	printf("<BR>Baud Rate : %s", mb_device_info.communication_info.baudrate);
	printf("<BR>Start Bit : %d", mb_device_info.communication_info.start_bit);
	printf("<BR>Stop Bit : %d", mb_device_info.communication_info.stop_bit);
	printf("<BR>Parity : %s", mb_device_info.communication_info.parity);

	while(param_info_cnt--)
	{
		printf("<BR>Param count : %d", param_info_cnt);
		printf("<BR>Parameter Name : %s", mb_device_info.parameter_info[param_info_cnt]->param_name);
		printf("<BR>Starting address : %d", mb_device_info.parameter_info[param_info_cnt]->starting_address);
		printf("<BR>Function code : %s", mb_device_info.parameter_info[param_info_cnt]->function_code);
		printf("<BR>data type : %s", mb_device_info.parameter_info[param_info_cnt]->data_type);
	}
#endif

}

int add_new_mb_device(char *data)
{
    replace(data, "=", ":");

	if(NULL == strstr(data,"device_id:"))
	{
		printf("<P>Error in invocation<P>");
		return 0;
	}

	if((data[strlen(data) - 1]) == '\n')
	{
		data[strlen(data) - 1] = '\0';
	}

	parse_form_data(data);

	return 0;
}

void save_mb_user_config_devices(char *data)
{
	char *token = NULL;
	char *start = NULL;
	FILE *fp = NULL;
	cJSON *usr_config_devices = NULL;
	char *jsonData = NULL;

	fp = fopen(MB_USER_CONFIG_DEVICE_LIST, "w");
	usr_config_devices = cJSON_CreateObject();
	if(NULL != fp)
	{
		token = strtok(data, ",");
		while(NULL != token)
		{
			if(strstr(token,"mb_user_config_dev1") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != usr_config_devices)
						cJSON_AddStringToObject(usr_config_devices, "src_dev", &start[1]);
				}
			}
			else if(strstr(token,"mb_user_config_dev2") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != usr_config_devices)
						cJSON_AddStringToObject(usr_config_devices, "target_dev", &start[1]);
				}
			}
			else if(strstr(token,"mb_user_config_reg1") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != usr_config_devices)
						cJSON_AddStringToObject(usr_config_devices, "src_reg", &start[1]);
				}
			}
			else if(strstr(token,"mb_user_config_reg2") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != usr_config_devices)
						cJSON_AddStringToObject(usr_config_devices, "target_reg", &start[1]);
				}
			}
			token = strtok(NULL, ",");
		}
		jsonData = cJSON_Print(usr_config_devices);
		fprintf(fp, "%s", jsonData);
		fclose(fp);
	}
}

int add_mb_user_config_devices(char *data)
{
	replace(data, "=", ":");

	if((NULL == strstr(data,"mb_user_config_dev1:")) || (NULL == strstr(data,"mb_user_config_dev2:")))
	{
		printf("<P>mb_user_config_devices not found!<P>");
		return 0;
	}

	if((data[strlen(data) - 1]) == '\n')
	{
		data[strlen(data) - 1] = '\0';
	}

	save_mb_user_config_devices(data);

	return 0;
}