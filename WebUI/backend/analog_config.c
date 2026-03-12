/*
 * analog_config.c
 *
 *  Created on: 09-Aug-2021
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

static void save_data_in_json(analog_channel_config_t *config)
{
	FILE *fp = NULL;
	char *jsonData = NULL;
	cJSON *analog_info = NULL;
	cJSON *ch0_info = NULL;
	cJSON *ch1_info = NULL;
	cJSON *ch2_info = NULL;

	fp = fopen(ANALOG_CHANNEL_CFG_PATH, "w");
	if(NULL != fp)
	{
	    analog_info = cJSON_CreateObject();
		cJSON_AddItemToObject(analog_info, "ch0", ch0_info = cJSON_CreateObject());
		cJSON_AddStringToObject(ch0_info, "status", config->ch0.status);
#ifdef ENABLE_SCALE_OFFSET
		cJSON_AddStringToObject(ch0_info, "scale", config->ch0.scale);
		cJSON_AddStringToObject(ch0_info, "offset", config->ch0.offset);
#endif
		cJSON_AddItemToObject(analog_info, "ch1", ch1_info = cJSON_CreateObject());
		cJSON_AddStringToObject(ch1_info, "status", config->ch1.status);
#ifdef ENABLE_SCALE_OFFSET
		cJSON_AddStringToObject(ch1_info, "scale", config->ch1.scale);
		cJSON_AddStringToObject(ch1_info, "offset", config->ch1.offset);
#endif
		cJSON_AddItemToObject(analog_info, "ch2", ch2_info = cJSON_CreateObject());
		cJSON_AddStringToObject(ch2_info, "status", config->ch2.status);
		cJSON_AddNumberToObject(ch2_info, "calib_low_limit", config->ch2.calib_low_limit);
		cJSON_AddNumberToObject(ch2_info, "calib_high_limit", config->ch2.calib_high_limit);

	    jsonData = cJSON_Print(analog_info);

	    fprintf(fp, "%s", jsonData);

	    fclose(fp);

	    cJSON_Delete(analog_info);
	}
}

static void parse_data(char *data)
{
	char *token = NULL;
	char *start = NULL;

	analog_channel_config_t analog_config = { 0 };

	read_analog_config(&analog_config);

	token = strtok(data, ",");
	while(NULL != token)
	{
		//printf("<BR>%s", token);
		if(strstr(token,"analog_ch0_en") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				strcpy(analog_config.ch0.status, &start[1]);
			}
		}
		else if(strstr(token,"analog_ch0_scale") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				strcpy(analog_config.ch0.scale, &start[1]);
			}
		}
		else if(strstr(token,"analog_ch0_offset") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				strcpy(analog_config.ch0.offset, &start[1]);
			}
		}
		else if(strstr(token,"analog_ch1_en") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				strcpy(analog_config.ch1.status, &start[1]);
			}
		}
		else if(strstr(token,"analog_ch1_scale") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				strcpy(analog_config.ch1.scale, &start[1]);
			}
		}
		else if(strstr(token,"analog_ch1_offset") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				strcpy(analog_config.ch1.offset, &start[1]);
			}
		}
		else if(strstr(token,"analog_ch2_en") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				strcpy(analog_config.ch2.status, &start[1]);
			}
		}
		else if(strstr(token,"ch2_calib_low_limit") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				analog_config.ch2.calib_low_limit = atoi(&start[1]);
			}
		}
		else if(strstr(token,"ch2_calib_high_limit") != NULL)
		{
			if((start = strstr(token,":")) != NULL)
			{
				analog_config.ch2.calib_high_limit = atoi(&start[1]);
			}
		}
		token = strtok(NULL, ",");
	}

	save_data_in_json(&analog_config);
}

int update_analog_config(char *data)
{
	replace(data, "=", ":");
	replace(data, "\n", "\0");

	if(NULL == strstr(data, "analog_ch"))
	{
		printf("%s", data);
		printf("<P>Error in invocation<P>");
		return 0;
	}

	parse_data(data);

	return 0;
}
