/*
 * config_parser.c
 *
 *  Created on: 16-Aug-2021
 *      Author: innostech
 */
#include "../inc/config.h"
#include "../inc/config_parser.h"
#include "../../platform/onion_omega2/utils/inc/cJSON.h"
#include "../../platform/onion_omega2/utils/inc/debugger.h"
#include "../../app/inc/main.h"

device_conf_t device_conf = { 0 };

bool read_device_settings(device_conf_t *device_conf)
{
	FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(DEVICE_LOCAL_CONF_FILE,"r");
	if(NULL == fp)
	{
		return false;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line, "\n");
		while(NULL != token)
		{
			if(strstr(token,"interval") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					device_conf->device_settings.sampling_interval = atoi(&start[1]);
				}
			}
			else if(strstr(token,"deviceid") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(device_conf->device_settings.device_id, &start[1]);
					}
				}
			}
			token = strtok(NULL,"\n");
		}
	}

	return true;
}

void read_peripheral_configuration(device_conf_t *device_conf)
{
	FILE *fp = NULL;
	cJSON *root = NULL;
	cJSON *relay = NULL;
	cJSON *usb = NULL;
	cJSON *relay_en = NULL;
	cJSON *usb_en = NULL;
	cJSON *usb_port_name = NULL;
	cJSON *dig_ch0 = NULL;
	cJSON *dig_ch0_status = NULL;
	cJSON *dig_ch1 = NULL;
	cJSON *dig_ch1_status = NULL;
	cJSON *rs232 = NULL;
	cJSON *rs232_baudrate = NULL;

	char json_string[512] = { 0 };

	fp = fopen(PERIPHERAL_CONFIG_FILE, "r");

	if(NULL != fp)
	{
		size_t newLen = fread(json_string, sizeof(char), 512, fp);
		json_string[newLen++] = '\0';
	    fclose(fp);

		root = cJSON_Parse(json_string);
		if(NULL != root)
		{
			relay = cJSON_GetObjectItem(root, "relay");
			if(NULL != relay)
			{
				relay_en = cJSON_GetObjectItem(relay, "status");
				if(NULL != relay_en)
				{
					strcpy(device_conf->peripheral_conf.relay_status, relay_en->valuestring);
				}
			}

			usb = cJSON_GetObjectItem(root, "usb");
			if(NULL != usb)
			{
				usb_en = cJSON_GetObjectItem(usb, "status");
				if(NULL != usb_en)
				{
					strcpy(device_conf->peripheral_conf.usb_status, usb_en->valuestring);
				}
				usb_port_name = cJSON_GetObjectItem(usb, "port");
				if(NULL != usb_port_name)
				{
					strcpy(device_conf->peripheral_conf.usb_port, usb_port_name->valuestring);
				}
			}

			dig_ch0 = cJSON_GetObjectItem(root, "digital_ch0");
			if(NULL != dig_ch0)
			{
				dig_ch0_status = cJSON_GetObjectItem(dig_ch0, "status");
				if(NULL != dig_ch0_status)
				{
					strcpy(device_conf->peripheral_conf.dig_ch0_status, dig_ch0_status->valuestring);
				}
			}

			dig_ch1 = cJSON_GetObjectItem(root, "digital_ch1");
			if(NULL != dig_ch1)
			{
				dig_ch1_status = cJSON_GetObjectItem(dig_ch1, "status");
				if(NULL != dig_ch1_status)
				{
					strcpy(device_conf->peripheral_conf.dig_ch1_status, dig_ch1_status->valuestring);
				}
			}

			rs232 = cJSON_GetObjectItem(root, "rs232");
			if(NULL != rs232)
			{
				rs232_baudrate = cJSON_GetObjectItem(rs232, "baudrate");
				if(NULL != rs232_baudrate)
				{
					strcpy(device_conf->peripheral_conf.rs232_baudrate, rs232_baudrate->valuestring);
				}
			}
		}
	}
	else
	{
		DBG_ERR("Failed to open file [filename -> %s]\n", PERIPHERAL_CONFIG_FILE);
	}

	cJSON_Delete(root);
}

void read_analog_configuration(device_conf_t *device_conf)
{
	FILE *fp = NULL;
	cJSON *root = NULL;
	cJSON *ch0 = NULL;
	cJSON *ch0_status = NULL;
	cJSON *ch1 = NULL;
	cJSON *ch1_status = NULL;
	cJSON *ch2 = NULL;
	cJSON *ch2_status = NULL;
#ifdef EN_ANALOG_OFFSET_SCALE
	cJSON *ch0_scale = NULL;
	cJSON *ch0_offset = NULL;
	cJSON *ch1_scale = NULL;
	cJSON *ch1_offset = NULL;
#endif
	char json_string[512] = { 0 };

	fp = fopen(ANALOG_CONFIG_FILE, "r");

	if(NULL != fp)
	{
		size_t newLen = fread(json_string, sizeof(char), 512, fp);
		json_string[newLen++] = '\0';
	    fclose(fp);

		root = cJSON_Parse(json_string);
		ch0 = cJSON_GetObjectItem(root, "ch0");
		ch0_status = cJSON_GetObjectItem(ch0, "status");
		strcpy(device_conf->analog_conf.status_ch0, ch0_status->valuestring);
#ifdef EN_ANALOG_OFFSET_SCALE
		ch0_scale = cJSON_GetObjectItem(ch0, "scale");
		strcpy(device_conf->analog_conf.scale_ch0, ch0_scale->valuestring);
		ch0_offset = cJSON_GetObjectItem(ch0, "offset");
		strcpy(device_conf->analog_conf.offset_ch0, ch0_offset->valuestring);
#endif
		ch1 = cJSON_GetObjectItem(root, "ch1");
		ch1_status = cJSON_GetObjectItem(ch1, "status");
		strcpy(device_conf->analog_conf.status_ch1, ch1_status->valuestring);
#ifdef EN_ANALOG_OFFSET_SCALE
		ch1_scale = cJSON_GetObjectItem(ch1, "scale");
		strcpy(device_conf->analog_conf.scale_ch1, ch1_scale->valuestring);
		ch1_offset = cJSON_GetObjectItem(ch1, "offset");
		strcpy(device_conf->analog_conf.offset_ch1, ch1_offset->valuestring);
#endif
		ch2 = cJSON_GetObjectItem(root, "ch2");
		ch2_status = cJSON_GetObjectItem(ch2, "status");
		strcpy(device_conf->analog_conf.status_ch2, ch2_status->valuestring);
	}
	else
	{
		//DBG_ERR("Failed to open file [filename -> %s]\n", ANALOG_CONFIG_FILE);
	}

	cJSON_Delete(root);
}

void print_mb_configuration(device_conf_t *device_conf)
{
	DBG_PRINT("\n%s\n", "===================  Modbus Configuration ===================");
	uint8_t i = 0;
	uint8_t j = 0;
	while(i < MAX_MB_SLAVE_PER_DEVICE)
	{
		if(NULL != device_conf->mb_slave_info[i])
		{
			DBG_PRINT("\n####################### Device[%d] #######################\n", i);
			DBG_PRINT("Device Name  		: %s\n", device_conf->mb_slave_info[i]->comm_info.device_id);
			DBG_PRINT("Modbus Bus	  	: %s\n", (device_conf->mb_slave_info[i]->comm_info.modbus_bus) ? "RS485" : "RS232");
			DBG_PRINT("Slave ID     		: %d\n", device_conf->mb_slave_info[i]->comm_info.slave_id);
			DBG_PRINT("Polling Interval     	: %d\n", device_conf->mb_slave_info[i]->comm_info.polling_interval);
			DBG_PRINT("Baudrate     		: %s\n", device_conf->mb_slave_info[i]->comm_info.baudrate);
			DBG_PRINT("Data Bit     		: %d\n", device_conf->mb_slave_info[i]->comm_info.data_bit);
			DBG_PRINT("Stop Bit     		: %d\n", device_conf->mb_slave_info[i]->comm_info.stop_bit);
			DBG_PRINT("Parity       		: %s\n", device_conf->mb_slave_info[i]->comm_info.parity);

			j = 0;

			DBG_PRINT("\n%s\t%s\t%s\n", "Starting Address", "Function Code", "Data Type");//, "Parameter Name");
			while(j < MAX_PARAM_PER_MB_SLAVE)
			{
				if(NULL != device_conf->mb_slave_info[i]->reg_info[j])
				{
					DBG_PRINT("%d\t\t\t", device_conf->mb_slave_info[i]->reg_info[j]->starting_address);
					DBG_PRINT("0x%02X\t\t", device_conf->mb_slave_info[i]->reg_info[j]->function_code);

					if(INT16 == device_conf->mb_slave_info[i]->reg_info[j]->datatype)
						DBG_PRINT("%s\t", "INT16");
					else if(UINT16 == device_conf->mb_slave_info[i]->reg_info[j]->datatype)
						DBG_PRINT("%s\t", "UINT16");
					else if(INT32 == device_conf->mb_slave_info[i]->reg_info[j]->datatype)
						DBG_PRINT("%s\t", "INT32");
					else if(INT64 == device_conf->mb_slave_info[i]->reg_info[j]->datatype)
						DBG_PRINT("%s\t", "INT64");
					else if(FLOAT32 == device_conf->mb_slave_info[i]->reg_info[j]->datatype)
						DBG_PRINT("%s\t", "FP32");
					else if(FLOAT64 == device_conf->mb_slave_info[i]->reg_info[j]->datatype)
						DBG_PRINT("%s\t", "FP64");
					else
						DBG_PRINT("%s\t", "INT16");

					DBG_PRINT("%s",  "\n");//device_conf->mb_slave_info[i]->reg_info[j]->param_name);
				}

				j++;
			}

		}

		i++;
	}

}

void print_analog_configuration(device_conf_t *device_conf)
{
	DBG_PRINT("\n%s\n\n", "===================  Analog Configuration ===================");

	DBG_PRINT("Analog CH0 Status -> %s\n", device_conf->analog_conf.status_ch0);
	if(0 == strcmp(device_conf->analog_conf.status_ch0, "enable"))
	{
#ifdef EN_ANALOG_OFFSET_SCALE
		DBG_PRINT("CH0 Scale -> %s\n", device_conf->analog_conf.scale_ch0);
		DBG_PRINT("CH0 Offset -> %s\n", device_conf->analog_conf.offset_ch0);
#endif
	}
	DBG_PRINT("Analog CH1 Status -> %s\n", device_conf->analog_conf.status_ch1);
	if(0 == strcmp(device_conf->analog_conf.status_ch1, "enable"))
	{
#ifdef EN_ANALOG_OFFSET_SCALE
		DBG_PRINT("CH1 Scale -> %s\n", device_conf->analog_conf.scale_ch1);
		DBG_PRINT("CH1 Offset -> %s\n", device_conf->analog_conf.offset_ch1);
#endif
	}
	DBG_PRINT("4-20mA status -> %s\n", device_conf->analog_conf.status_ch2);
}

void print_peripheral_configuration(device_conf_t *device_conf)
{
	DBG_PRINT("\n%s\n\n", "=================  Peripheral Configuration =================");

	DBG_PRINT("USB Status -> %s\n", device_conf->peripheral_conf.usb_status);
	if(0 == strcmp(device_conf->peripheral_conf.usb_status, "enable"))
	{
		DBG_PRINT("USB Port -> %s\n", device_conf->peripheral_conf.usb_port);
	}
	DBG_PRINT("Relay Status -> %s\n", device_conf->peripheral_conf.relay_status);
	DBG_PRINT("Digital CH0 Status -> %s\n", device_conf->peripheral_conf.dig_ch0_status);
	DBG_PRINT("Digital CH1 Status -> %s\n", device_conf->peripheral_conf.dig_ch1_status);
}

void print_system_configuration(device_conf_t *device_conf)
{
	DBG_PRINT("\n%s\n\n", "=================  Device Configuration =================");
	DBG_PRINT("GSM Status -> %s\n", device_conf->gsm_conf.status);

	if(0 == strcmp(device_conf->gsm_conf.status, "enable"))
	{
		DBG_PRINT("GSM APN -> %s\n", device_conf->gsm_conf.apn);
		DBG_PRINT("SMS SC -> %s\n", device_conf->gsm_conf.sms_service_center);
		DBG_PRINT("SMS User1 -> %s\n", device_conf->gsm_conf.sms_user1);
		DBG_PRINT("SMS User2 -> %s\n", device_conf->gsm_conf.sms_user2);
	}

	DBG_PRINT("HTTP Status -> %s\n", device_conf->http_server_conf.status);

	if(0 == strcmp(device_conf->gsm_conf.status, "enable"))
	{
		DBG_PRINT("HTTP IPaddress -> %s\n", device_conf->http_server_conf.ipaddress);
		DBG_PRINT("HTTP Port -> %s\n", device_conf->http_server_conf.port);
	}

	DBG_PRINT("MQTT Status -> %s\n", device_conf->mqtt_server_conf.mqtt_status);

	if(0 == strcmp(device_conf->mqtt_server_conf.mqtt_status, "enable"))
	{
		DBG_PRINT("MQTT URL -> %s\n", device_conf->mqtt_server_conf.mqtt_server_url);
		DBG_PRINT("MQTT Port -> %s\n", device_conf->mqtt_server_conf.mqtt_server_port);
		DBG_PRINT("MQTT Client ID -> %s\n", device_conf->mqtt_server_conf.mqtt_client_id);
		DBG_PRINT("MQTT Topic -> %s\n", device_conf->mqtt_server_conf.mqtt_topic);
		DBG_PRINT("MQTT Username -> %s\n", device_conf->mqtt_server_conf.mqtt_uname);
		DBG_PRINT("MQTT Password -> %s\n", device_conf->mqtt_server_conf.mqtt_passwd);
		DBG_PRINT("MQTT QoS  -> %s\n", device_conf->mqtt_server_conf.mqtt_qos);
		DBG_PRINT("MQTT SSL  -> %s\n", device_conf->mqtt_server_conf.mqtts);
	}

	DBG_PRINT("NTP Address -> %s\n", device_conf->ntp_conf.ntp_server);
	DBG_PRINT("Timezone  -> %s\n", device_conf->ntp_conf.timezone);
	DBG_PRINT("Sampling Interval -> %d\n", device_conf->device_settings.sampling_interval);
	DBG_PRINT("Device ID -> %s\n", device_conf->device_settings.device_id);
}

void parse_mb_data_from_file(char *filename, uint8_t index)
{
	FILE *fp = NULL;
	char json_string[8192] = { 0 };
	cJSON *root = NULL;
	cJSON *communication_info[8] = { NULL };
	cJSON **param_info = NULL;
	cJSON **param_list = NULL;
	uint32_t array_size = 0;
	uint8_t i = 0;
	uint8_t j = 0;
	char param_key[16] = { 0 };

	fp = fopen(filename, "r");

	if(NULL != fp)
	{
		size_t newLen = fread(json_string, sizeof(char), MB_CONFIG_FILE_MAX_SIZE, fp);
		json_string[newLen++] = '\0';
	    fclose(fp);
	}

	root = cJSON_Parse(json_string);
    array_size = cJSON_GetArraySize(root);
    array_size -= 8;

    device_conf.mb_slave_info[index] = (mb_slave_info_t*)calloc(1, sizeof(mb_slave_info_t));

    /*Parsing modbus communication info*/
    communication_info[0] = cJSON_GetObjectItem(root, "deviceId");
	if(NULL != communication_info[0])
		strcpy(device_conf.mb_slave_info[index]->comm_info.device_id, communication_info[0]->valuestring);

	communication_info[1] = cJSON_GetObjectItem(root, "baudrate");
	if(NULL != communication_info[1])
		strcpy(device_conf.mb_slave_info[index]->comm_info.baudrate, communication_info[1]->valuestring);

	communication_info[2] = cJSON_GetObjectItem(root, "startbit");
	if(NULL != communication_info[2])
		device_conf.mb_slave_info[index]->comm_info.data_bit = communication_info[2]->valueint;

	communication_info[3] = cJSON_GetObjectItem(root, "stopbit");
	if(NULL != communication_info[3])
		device_conf.mb_slave_info[index]->comm_info.stop_bit = communication_info[3]->valueint;

	communication_info[4] = cJSON_GetObjectItem(root, "parity");
	if(NULL != communication_info[4])
		strcpy(device_conf.mb_slave_info[index]->comm_info.parity, communication_info[4]->valuestring);

	communication_info[5] = cJSON_GetObjectItem(root, "slaveId");
	if(NULL != communication_info[5])
		device_conf.mb_slave_info[index]->comm_info.slave_id = atoi(communication_info[5]->valuestring);

	communication_info[6] = cJSON_GetObjectItem(root, "poll_interval");
	if(NULL != communication_info[6])
		device_conf.mb_slave_info[index]->comm_info.polling_interval = atoi(communication_info[6]->valuestring);

	communication_info[7] = cJSON_GetObjectItem(root, "modbusBus");
	if(NULL != communication_info[7])
		device_conf.mb_slave_info[index]->comm_info.modbus_bus = communication_info[7]->valueint;

	/*Parsing modbus parameter info*/
    param_info = (cJSON **)malloc(array_size * sizeof(cJSON *));
    param_list = (cJSON **)malloc(array_size * sizeof(cJSON *) * 4);

	while(1)
	{
		sprintf(param_key, "param%d", i);

		device_conf.mb_slave_info[index]->reg_info[i] = (mb_slave_reg_info_t*)calloc(1, sizeof(mb_slave_reg_info_t));
		param_info[i] = cJSON_GetObjectItem(root, param_key);

		param_list[j++] = cJSON_GetObjectItem(param_info[i], "starting_address");
		device_conf.mb_slave_info[index]->reg_info[i]->starting_address = param_list[j - 1]->valueint;

		param_list[j++] = cJSON_GetObjectItem(param_info[i], "function_code");
		if(0 == strcmp(param_list[j - 1]->valuestring, "0x01"))
		{
			device_conf.mb_slave_info[index]->reg_info[i]->function_code = 1;
		}
		else if(0 == strcmp(param_list[j - 1]->valuestring, "0x02"))
		{
			device_conf.mb_slave_info[index]->reg_info[i]->function_code = 2;
		}
		else if(0 == strcmp(param_list[j - 1]->valuestring, "0x03"))
		{
			device_conf.mb_slave_info[index]->reg_info[i]->function_code = 3;
		}
		else if(0 == strcmp(param_list[j - 1]->valuestring, "0x04"))
		{
			device_conf.mb_slave_info[index]->reg_info[i]->function_code = 4;
		}
		else
		{
			//Default
			device_conf.mb_slave_info[index]->reg_info[i]->function_code = 3;
		}

		param_list[j++] = cJSON_GetObjectItem(param_info[i], "data_type");
		if(0 == strcmp(param_list[j - 1]->valuestring, "INT16"))
		{
			device_conf.mb_slave_info[index]->reg_info[i]->datatype = INT16;
		}
		else if(0 == strcmp(param_list[j - 1]->valuestring, "UINT16"))
		{
			device_conf.mb_slave_info[index]->reg_info[i]->datatype = UINT16;
		}
		else if(0 == strcmp(param_list[j - 1]->valuestring, "INT32"))
		{
			device_conf.mb_slave_info[index]->reg_info[i]->datatype = INT32;
		}
		else if(0 == strcmp(param_list[j - 1]->valuestring, "INT64"))
		{
			device_conf.mb_slave_info[index]->reg_info[i]->datatype = INT64;
		}
		else if(0 == strcmp(param_list[j - 1]->valuestring, "FP32"))
		{
			device_conf.mb_slave_info[index]->reg_info[i]->datatype = FLOAT32;
		}
		else if(0 == strcmp(param_list[j - 1]->valuestring, "FP64"))
		{
			device_conf.mb_slave_info[index]->reg_info[i]->datatype = FLOAT64;
		}
		else
		{
			//Default
			device_conf.mb_slave_info[index]->reg_info[i]->datatype = INT16;
		}

		//param_list[j++] = cJSON_GetObjectItem(param_info[i], "parameter_name");
		//strcpy(device_conf.mb_slave_info[index]->reg_info[i]->param_name, param_list[j - 1]->valuestring);

		if(++i >= array_size)
		{
			break;
		}
	}

	return;

    free(*param_info);
    free(param_info);
    param_info = NULL;

    free(*param_list);
    free(param_list);
    param_list = NULL;

    cJSON_Delete(root);
}

static bool is_device_disabled(char *devId)
{
	FILE *fp = NULL;
	bool status = true;
	cJSON *root = NULL;
	cJSON *array_item = NULL;
	char json_string[2048] = { 0 };
	uint8_t array_size = 0;

	fp = fopen(LIST_ENABLED_DEVICES_PATH, "r");
	if(NULL != fp)
	{
		size_t newLen = fread(json_string, sizeof(char), 2048, fp);
		json_string[newLen++] = '\0';
		root = cJSON_Parse(json_string);
		array_size = cJSON_GetArraySize(root);
		while(array_size--)
		{
			array_item = cJSON_GetArrayItem(root, array_size);
			if(NULL != array_item)
			{
				if(0 == strcmp(array_item->valuestring, devId))
				{
					status = false;
					break;
				}
			}
		}
		fclose(fp);
	}

	cJSON_Delete(root);
	return status;
}

void read_modbus_configuration(device_conf_t *device_conf)
{
    DIR *d;
    struct dirent *dir;
    char filename[512] = { 0 };
    uint8_t index = 0;

    d = opendir(MODBUS_CONFIG_FOLDER);

    if(d)
    {
    	 while ((dir = readdir(d)) != NULL)
    	 {
    		if((0 == strcmp(dir->d_name, ".")) ||
    		   (0 == strcmp(dir->d_name, "..")) ||
			   (NULL == strstr(dir->d_name, ".json")))
    		{
    			continue;
    		}

    		strcpy(filename, dir->d_name);
    		if(is_device_disabled(strtok(filename, ".")))
    		{
    			continue;
    		}

    		memset(filename, 0, sizeof(filename));
    		sprintf(filename, "%s/%s", MODBUS_CONFIG_FOLDER, dir->d_name);

    		parse_mb_data_from_file(filename, index++);
    	 }

    	 closedir(d);
    }
}

void print_device_configuration(device_conf_t *device_conf)
{
    print_analog_configuration(device_conf);
    print_peripheral_configuration(device_conf);
    print_system_configuration(device_conf);
    print_mb_configuration(device_conf);

    printf("\n");
}

void read_gsm_configuration(device_conf_t *device_conf)
{
	FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(GSM_LOCAL_CONF_FILE, "r");
	if(NULL == fp)
	{
		return;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line, "\n");
		while(NULL != token)
		{
			if(strstr(token,"gsm_en") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(device_conf->gsm_conf.status, &start[1]);
					}
				}
			}
			else if(strstr(token,"gsm_apn") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(device_conf->gsm_conf.apn, &start[1]);
					}
				}
			}
			else if(strstr(token,"sms_service_center") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(device_conf->gsm_conf.sms_service_center, &start[1]);
					}
				}
			}
			else if(strstr(token,"sms_user1") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(device_conf->gsm_conf.sms_user1, &start[1]);
					}
				}
			}
			else if(strstr(token,"sms_user2") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(device_conf->gsm_conf.sms_user2, &start[1]);
					}
				}
			}
			token = strtok(NULL,"\n");
		}
	}
}

void read_ntp_configuration(device_conf_t *device_conf)
{
	FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(NTP_LOCAL_CONF_FILE,"r");
	if(NULL == fp)
	{
		return;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line, "\n");
		while(NULL != token)
		{
			if(strstr(token,"ntp_server") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(device_conf->ntp_conf.ntp_server, &start[1]);
					}
				}
			}
			else if(strstr(token,"tz") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(device_conf->ntp_conf.timezone, &start[1]);
					}
				}
			}

			token = strtok(NULL,"\n");
		}
	}
}

void read_http_configuration(device_conf_t *device_conf)
{
	FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(HTTP_LOCAL_CONF_FILE,"r");
	if(NULL == fp)
	{
		return;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line, "\n");
		while(NULL != token)
		{
			if(strstr(token,"http_en") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(device_conf->http_server_conf.status, &start[1]);
				}
			}
			else if(strstr(token,"http_ip") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(device_conf->http_server_conf.ipaddress, &start[1]);
				}
			}
			else if(strstr(token,"http_port") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(device_conf->http_server_conf.port, &start[1]);
				}
			}

			token = strtok(NULL,"\n");
		}
	}
}

void read_mqtt_configuration(device_conf_t *device_conf)
{
	FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(MQTT_LOCAL_CONF_FILE,"r");
	if(NULL == fp)
	{
		return;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line, "\n");
		while(NULL != token)
		{
			if(strstr(token,"mqtt_en") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(device_conf->mqtt_server_conf.mqtt_status, &start[1]);
				}
			}
			else if(strstr(token,"mqtts") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(device_conf->mqtt_server_conf.mqtts, &start[1]);
				}
			}
			else if(strstr(token,"mqtt_url") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(device_conf->mqtt_server_conf.mqtt_server_url, &start[1]);
				}
			}
			else if(strstr(token,"mqtt_port") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(device_conf->mqtt_server_conf.mqtt_server_port, &start[1]);
				}
			}
			else if(strstr(token,"mqtt_id") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(device_conf->mqtt_server_conf.mqtt_client_id, &start[1]);
				}
			}
			else if(strstr(token,"mqtt_topic") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(device_conf->mqtt_server_conf.mqtt_topic, &start[1]);
				}
			}
			else if(strstr(token,"mqtt_qos") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(device_conf->mqtt_server_conf.mqtt_qos, &start[1]);
				}
			}
			else if(strstr(token,"mqtt_uname") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(device_conf->mqtt_server_conf.mqtt_uname, &start[1]);
				}
			}
			else if(strstr(token,"mqtt_passwd") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(device_conf->mqtt_server_conf.mqtt_passwd, &start[1]);
				}
			}
			token = strtok(NULL,"\n");
		}
	}
}

bool read_device_configuration(device_conf_t *device_conf)
{
	read_peripheral_configuration(device_conf);
	read_analog_configuration(device_conf);
	read_modbus_configuration(device_conf);
	read_gsm_configuration(device_conf);
	read_ntp_configuration(device_conf);
	read_http_configuration(device_conf);
	read_mqtt_configuration(device_conf);

	if(!read_device_settings(device_conf))
	{
		LOG("%s\t", "Device configuration not found!");
		DBG_PRINT("%s\n", "Please configure the device");
		sleep(10);
		return false;
	}

	return true;
}
