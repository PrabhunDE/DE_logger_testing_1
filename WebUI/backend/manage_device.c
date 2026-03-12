/*
 * manage_device.c
 *
 *  Created on: 29-Jul-2021
 *      Author: anoop
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>

#include "../utils/utils.h"
#include "cJSON.h"

void write_to_file(char *filename, char *data)
{
	FILE *fp = NULL;
	fp = fopen(filename, "w");
	if(NULL != fp)
	{
		fprintf(fp, "%s", data);
		fclose(fp);
	}
}

void delete_mb_device(char *devId)
{
	char filename[128] = { 0 };
	char json_string[2048] = { 0 };
	sprintf(filename, "%s/%s.json", MB_DEVICE_INFO_FILE_PATH, devId);
	remove(filename);

	/*Remove the device from the list of enabled devices (if the device was already enabled)*/
	FILE *fp = fopen(LIST_ENABLED_DEVICES_PATH, "r");
	if(NULL != fp)
	{
		size_t newLen = fread(json_string, sizeof(char), 2048, fp);
		fclose(fp);
		json_string[newLen++] = '\0';
		cJSON *root = cJSON_Parse(json_string);
		cJSON *array_item = NULL;
		uint8_t array_size = cJSON_GetArraySize(root);
		while(array_size--)
		{
			array_item = cJSON_GetArrayItem(root, array_size);
			if(NULL != array_item)
			{
				if(0 == strcmp(array_item->valuestring, devId))
				{
					cJSON_DetachItemFromArray(root, array_size);
					char *new_json = cJSON_Print(root);
					write_to_file(LIST_ENABLED_DEVICES_PATH, new_json);
					free(new_json);
					break;
				}
			}
		}
	}
}

void swap_device_status(char *devId)
{
	FILE *fp = NULL;
	cJSON *root = NULL;
	cJSON *array_item = NULL;
	bool status = false;
	char json_string[2048] = { 0 };
	uint8_t array_size = 0;

	if(0 != access(LIST_ENABLED_DEVICES_PATH, F_OK))
	{
		fp = fopen(LIST_ENABLED_DEVICES_PATH, "w");
		if(NULL != fp)
		{
			fprintf(fp, "[ \"%s\" ]", devId);
			fclose(fp);
		}
		return;
	}

	fp = fopen(LIST_ENABLED_DEVICES_PATH, "r");
	if(NULL != fp)
	{
		size_t newLen = fread(json_string, sizeof(char), 2048, fp);
		fclose(fp);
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
					cJSON_DetachItemFromArray(root, array_size);
					char *new_json = cJSON_Print(root);
					write_to_file(LIST_ENABLED_DEVICES_PATH, new_json);
					free(new_json);
					status = true;
					break;
				}
			}
		}
		if(!status)
		{
			cJSON *dev_to_enable = NULL;
			dev_to_enable = cJSON_CreateString(devId);
			cJSON_AddItemToArray(root, dev_to_enable);
			char *new_json = cJSON_Print(root);
			write_to_file(LIST_ENABLED_DEVICES_PATH, new_json);
			free(new_json);
		}
	}

	cJSON_Delete(root);
}

int manage_mb_devices(char *data)
{
	char dev_id[64] = { 0 };
	char *token = NULL;

    replace(data, "=", ":");

	if(NULL == strstr(data,"action:"))
	{
		printf("<P>Error in invocation<P>");
		return 0;
	}

	token = strstr(data,"devID:");
	if(NULL != token)
	{
		strcpy(dev_id, &token[strlen("devID:")]);
		dev_id[strlen(dev_id) - 1] = '\0';
	}

	if(NULL != strstr(data, "action:delete"))
	{
		delete_mb_device(dev_id);
	}
	else if(NULL != strstr(data, "action:swap"))
	{
		swap_device_status(dev_id);
	}

	return 0;
}
