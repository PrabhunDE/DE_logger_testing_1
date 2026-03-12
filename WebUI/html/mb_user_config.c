/*
 * mb_user_config.c
 *
 *  Created on: 30-Dec-2021
 *      Author: innostech
 */

#include <stdio.h>
#include <dirent.h>
#include <string.h>
#include "../css/style.h"
#include "../js/script.h"
#include "../utils/utils.h"
#include "../backend/cJSON.h"

typedef struct mb_user_config_s
{
	char src_dev[32];
	uint32_t src_reg;
	char target_dev[32];
	uint32_t target_reg;
}mb_user_config_t;

void include_mb_devices_list()
{
	DIR *d;
    struct dirent *dir;
    char *token = NULL;
    uint8_t i = 0;
    d = opendir(MB_DEVICE_INFO_FILE_PATH);
    if(d)
    {
    	 while ((dir = readdir(d)) != NULL)
    	 {
    		if((0 == strcmp(dir->d_name, ".")) || (0 == strcmp(dir->d_name, "..")))
    		{
    			continue;
    		}
    		if(NULL == strstr(dir->d_name, ".json"))
    		{
    			continue;
    		}
    		i++;
    		token = strtok(dir->d_name, ".");
			printf("<option value=\"%s\">%s</option>", token, token);
		 }
	}
}

void restore_mb_user_config(mb_user_config_t *config)
{
	FILE *fp = NULL;
	cJSON *root = NULL;
	char json_string[512] = { 0 };
	fp = fopen(MB_USER_CONFIG_DEVICE_LIST, "r");
	if(NULL != fp)
	{
		size_t newLen = fread(json_string, sizeof(char), 512, fp);
		json_string[newLen++] = '\0';
	    fclose(fp);
		root = cJSON_Parse(json_string);
		if(NULL != root)
		{
			cJSON *src_dev = cJSON_GetObjectItem(root, "src_dev");
			if(NULL != src_dev)
			{
				strcpy(config->src_dev, src_dev->valuestring);
			}
			cJSON *src_reg = cJSON_GetObjectItem(root, "src_reg");
			if(NULL != src_reg)
			{
				config->src_reg = src_reg->valueint;
			}
			cJSON * target_dev = cJSON_GetObjectItem(root, "target_dev");
			if(NULL != target_dev)
			{
				strcpy(config->target_dev, target_dev->valuestring);
			}
			cJSON *target_reg = cJSON_GetObjectItem(root, "target_reg");
			if(NULL != target_reg)
			{
				config->target_reg = target_reg->valueint;
			}
		}
	}
}

void include_mb_user_config_div()
{
	mb_user_config_t mb_user_config = { 0 };
	restore_mb_user_config(&mb_user_config);
	printf("<div id=\"UserConfig\" class=\"subtabcontent\">");
	printf("<h3>User Configuration</h3>");
	printf("<form action=\"config.cgi\" id=\"form_mb_user_config\" name=\"form_mb_user_config\" method=\"POST\" onsubmit=\"submitNeedsRebootWarning();\">");
	printf("<input type=\"hidden\" name=\"mb_user_config\" value=\"done\">");

	printf("<table id=\"mbUserConfigTable\" style=\"width:450px\">");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Source Device");
	printf("</td>");
	printf("<td style=\"width:200px\">");
	printf("<select style=\"width: 206px;text-align: center;\" id=\"mb_user_config_dev1\" name=\"mb_user_config_dev1\" onChange=changeMbDevAddMode();>");
	if(0 < strlen(mb_user_config.src_dev))
	{
		printf("<option selected value=\"%s\"> %s </option>", mb_user_config.src_dev, mb_user_config.src_dev);
	}
	else
	{
		printf("<option value=\"--select--\"> --select-- </option>");
	}
	include_mb_devices_list();
	printf("</select>");
	printf("</td>");
	printf("</tr>");

	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Source Register");
	printf("</td>");
	printf("<td style=\"width:200px\">");
	printf("<input type=\"number\" min=\"0\" required name=\"mb_user_config_reg1\" value=\"%d\" maxlen=\"32\">", mb_user_config.src_reg);
	printf("</td>");
	printf("</tr>");

	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Target Device");
	printf("</td>");
	printf("<td style=\"width:200px\">");
	printf("<select style=\"width: 206px;text-align: center;\" id=\"mb_user_config_dev2\" name=\"mb_user_config_dev2\" onChange=changeMbDevAddMode();>");
	if(0 < strlen(mb_user_config.target_dev))
	{
		printf("<option selected value=\"%s\"> %s </option>", mb_user_config.target_dev, mb_user_config.target_dev);
	}
	else
	{
		printf("<option value=\"--select--\"> --select-- </option>");
	}
	include_mb_devices_list();
	printf("</select>");
	printf("</td>");
	printf("</tr>");

	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Target Register");
	printf("</td>");
	printf("<td style=\"width:200px\">");
	printf("<input type=\"number\" min=\"0\" required name=\"mb_user_config_reg2\" value=\"%d\" maxlen=\"32\">", mb_user_config.target_reg);
	printf("</td>");
	printf("</tr>");

	printf("</table>");
	printf("<BR><BR>");
	printf("<input type=\"submit\" style=\"width: 60px; margin-left:194px\" value=\"Submit\">");
	printf("</form>");
	printf("</div>");
}
