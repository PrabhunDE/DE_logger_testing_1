/*
 * peripheral.c
 *
 *  Created on: 12-Aug-2021
 *      Author: anoop
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "../css/style.h"
#include "../js/script.h"
#include "../utils/utils.h"
#include "../backend/cJSON.h"

static char relay_status[16] = { 0 };
static char usb_status[16] = { 0 };
static char usb_port[16] = { 0 };
static char digital_ch0_status[16] = { 0 };
static char digital_ch1_status[16] = { 0 };
static char rs232_baudrate_value[16] = { 0 };

static void read_peripheral_config()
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

	fp = fopen(PERIPHERAL_CFG_PATH, "r");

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
					strcpy(relay_status, relay_en->valuestring);
				}
			}

			usb = cJSON_GetObjectItem(root, "usb");
			if(NULL != usb)
			{
				usb_en = cJSON_GetObjectItem(usb, "status");
				usb_port_name = cJSON_GetObjectItem(usb, "port");
			}
			if(NULL != usb_en)
			{
				strcpy(usb_status, usb_en->valuestring);
			}
			if(NULL != usb_port_name)
			{
				strcpy(usb_port, usb_port_name->valuestring);
			}

			dig_ch0 = cJSON_GetObjectItem(root, "digital_ch0");
			if(NULL != dig_ch0)
			{
				dig_ch0_status = cJSON_GetObjectItem(dig_ch0, "status");
				if(NULL != dig_ch0_status)
				{
					strcpy(digital_ch0_status, dig_ch0_status->valuestring);
				}
			}

			dig_ch1 = cJSON_GetObjectItem(root, "digital_ch1");
			if(NULL != dig_ch1)
			{
				dig_ch1_status = cJSON_GetObjectItem(dig_ch1, "status");
				if(NULL != dig_ch1_status)
				{
					strcpy(digital_ch1_status, dig_ch1_status->valuestring);
				}
			}

			rs232 = cJSON_GetObjectItem(root, "rs232");
			if(NULL != rs232)
			{
				rs232_baudrate = cJSON_GetObjectItem(rs232, "baudrate");
				if(NULL != rs232_baudrate)
				{
					strcpy(rs232_baudrate_value, rs232_baudrate->valuestring);
				}
			}
		}
	}
}

static void save_data_in_json()
{
	FILE *fp = NULL;
	char *jsonData = NULL;
	cJSON *root = NULL;
	cJSON *ch0_info = NULL;
	cJSON *ch1_info = NULL;
	cJSON *ch2_info = NULL;
	cJSON *ch3_info = NULL;
	cJSON *rs232_info = NULL;

	fp = fopen(PERIPHERAL_CFG_PATH, "w");
	if(NULL != fp)
	{
	    root = cJSON_CreateObject();
		cJSON_AddItemToObject(root, "relay", ch0_info = cJSON_CreateObject());
		cJSON_AddStringToObject(ch0_info, "status", relay_status);

		cJSON_AddItemToObject(root, "usb", ch1_info = cJSON_CreateObject());
		cJSON_AddStringToObject(ch1_info, "status", usb_status);
		cJSON_AddStringToObject(ch1_info, "port", usb_port);

		cJSON_AddItemToObject(root, "digital_ch0", ch2_info = cJSON_CreateObject());
		cJSON_AddStringToObject(ch2_info, "status", digital_ch0_status);

		cJSON_AddItemToObject(root, "digital_ch1", ch3_info = cJSON_CreateObject());
		cJSON_AddStringToObject(ch3_info, "status", digital_ch1_status);

		cJSON_AddItemToObject(root, "rs232", rs232_info = cJSON_CreateObject());
		cJSON_AddStringToObject(rs232_info, "start_bit", "8");
		cJSON_AddStringToObject(rs232_info, "stop_bit", "1");
		cJSON_AddStringToObject(rs232_info, "parity", "N");
		cJSON_AddStringToObject(rs232_info, "baudrate", rs232_baudrate_value);

	    jsonData = cJSON_Print(root);

	    fprintf(fp, "%s", jsonData);

	    fclose(fp);

	    cJSON_Delete(root);
	}
}

static void parse_data(char *data)
{
	char *token = NULL;
	char *start = NULL;

	token = strtok(data, ",");
	while(NULL != token)
	{
		if(strstr(token,"relay_en") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				strcpy(relay_status, &start[1]);
			}
		}
		else if(strstr(token,"usb_en") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				strcpy(usb_status, &start[1]);
			}
		}
		else if(strstr(token,"usb_port") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				strcpy(usb_port, &start[1]);
			}
		}
		else if(strstr(token,"digital_ch0_en") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				strcpy(digital_ch0_status, &start[1]);
			}
		}
		else if(strstr(token,"digital_ch1_en") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				strcpy(digital_ch1_status, &start[1]);
			}
		}
		else if(strstr(token,"rs232_baudrate") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				strcpy(rs232_baudrate_value, &start[1]);
			}
		}
		token = strtok(NULL, ",");
	}

	save_data_in_json();
}

int update_peripheral_config(char *data)
{
	replace(data, "=", ":");
	replace(data, "\n", "\0");

	if((NULL == strstr(data,"relay_en:")) &&
	   (NULL == strstr(data,"usb_en:")) &&
	   (NULL == strstr(data,"rs232_baudrate:")) &&
	   (NULL == strstr(data,"digital_ch0_en:")))
	{
		printf("<P>Error in invocation<P>");
		return 0;
	}

	read_peripheral_config();
	parse_data(data);

	return 0;
}
