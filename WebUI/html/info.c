/*
 * info.c
 *
 *  Created on: 09-Aug-2021
 *      Author: anoop
 */

#include <stdint.h>
#include "../css/style.h"
#include "../js/script.h"
#include "../utils/utils.h"
#include "../backend/cJSON.h"

#define DEVICE_INFO_FILE			"/etc/Datalogger/device_info.json"

typedef struct version_info_s
{
	uint8_t major;
	uint8_t minor;
	uint8_t patch;
}version_info_t;

uint8_t read_version_info(version_info_t *sw_version, version_info_t *hw_version)
{
	cJSON *root = NULL;
	cJSON *obj_sw_version = NULL;
	cJSON *obj_hw_version = NULL;
	cJSON *obj_version_number = NULL;

	char read_buffer[256] = { 0 };
	FILE *fp = NULL;

	fp = fopen(DEVICE_INFO_FILE, "r");
	if(NULL != fp)
	{
		size_t newLen = fread(read_buffer, sizeof(char), 256, fp);
		read_buffer[newLen++] = '\0';
	    fclose(fp);
		root = cJSON_Parse(read_buffer);
		if(NULL != root)
		{
			obj_sw_version = cJSON_GetObjectItem(root, "sw_version");
			if(NULL != obj_sw_version)
			{
				obj_version_number = cJSON_GetObjectItem(obj_sw_version, "major");
				sw_version->major = obj_version_number->valueint;
				obj_version_number = cJSON_GetObjectItem(obj_sw_version, "minor");
				sw_version->minor = obj_version_number->valueint;
				obj_version_number = cJSON_GetObjectItem(obj_sw_version, "patch");
				sw_version->patch = obj_version_number->valueint;
			}

			obj_hw_version = cJSON_GetObjectItem(root, "hw_version");
			if(NULL != obj_hw_version)
			{
				obj_version_number = cJSON_GetObjectItem(obj_hw_version, "major");
				hw_version->major = obj_version_number->valueint;
				obj_version_number = cJSON_GetObjectItem(obj_hw_version, "minor");
				hw_version->minor = obj_version_number->valueint;
				obj_version_number = cJSON_GetObjectItem(obj_hw_version, "patch");
				hw_version->patch = obj_version_number->valueint;
			}

			return 1;
		}
	}

	return 0;
}

void print_device_model()
{
	char read_buffer[256] = { 0 };
	FILE *fp = NULL;
	cJSON *root = NULL;
	cJSON *dev_model = NULL;

	fp = fopen(DEVICE_INFO_FILE, "r");
	if(NULL != fp)
	{
		size_t newLen = fread(read_buffer, sizeof(char), 256, fp);
		read_buffer[newLen++] = '\0';
	    fclose(fp);
		root = cJSON_Parse(read_buffer);
		if(NULL != root)
		{
			dev_model = cJSON_GetObjectItem(root, "device_model");
			printf("<BR><B>Model<B><BR><BR>");
			printf("<table style=\"width:450px;border:none\">");
			printf("<tr>");
			printf("<td style=\"width:200px;border:none;padding-left:0px\">");
			printf("Device Model");
			printf("</td>");
			printf("<td style=\"width:200px;border:none;padding-left:0px\">");
			if(NULL != dev_model)
			{
				printf("%s", dev_model->valuestring);
			}
			printf("</td>");
			printf("</tr>");
			printf("</table>");
		}
	}
}

void print_version_info()
{
	version_info_t sw_version = { 0 };
	version_info_t hw_version = { 0 };
	if(read_version_info(&sw_version, &hw_version))
	{
		printf("<BR><B>Version Info<B><BR><BR>");
		printf("<table style=\"width:450px;border:none\">");
		printf("<tr>");
		printf("<td style=\"width:200px;border:none;padding-left:0px\">");
		printf("Firmware Version");
		printf("</td>");
		printf("<td style=\"width:200px;border:none;padding-left:0px\">");
		printf("%d.%d.%d", sw_version.major, sw_version.minor, sw_version.patch);
		printf("</td>");
		printf("</tr>");
		printf("<tr>");
		printf("<td style=\"width:200px;border:none;padding-left:0px\">");
		printf("Hardware Version");
		printf("</td>");
		printf("<td style=\"width:200px;border:none;padding-left:0px\">");
		printf("%d.%d.%d", hw_version.major, hw_version.minor, hw_version.patch);
		printf("</td>");
		printf("</tr>");
		printf("</table>");
	}
}

void print_mac_address()
{
	char lan_mac_address[24] = { 0 };
	char wlan_mac_address[24] = { 0 };
	FILE *fp = NULL;

	fp = fopen("/sys/class/net/eth0/address", "r");
	if(NULL != fp)
	{
		fscanf(fp, "%s", lan_mac_address);
		fclose(fp);
	}

	fp = fopen("/sys/class/net/apcli0/address", "r");
	if(NULL != fp)
	{
		fscanf(fp, "%s", wlan_mac_address);
		fclose(fp);
	}

	printf("<BR><B>MAC Address<B><BR><BR>");
	printf("<table style=\"width:450px;border:none\">");
	printf("<tr>");
	printf("<td style=\"width:200px;border:none;padding-left:0px\">");
	printf("LAN");
	printf("</td>");
	printf("<td style=\"width:200px;border:none;padding-left:0px\">");
	printf("%s", lan_mac_address);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td style=\"width:200px;border:none;padding-left:0px\">");
	printf("Wireless LAN");
	printf("</td>");
	printf("<td style=\"width:200px;border:none;padding-left:0px\">");
	printf("%s", wlan_mac_address);
	printf("</td>");
	printf("</tr>");
	printf("</table>");
}

void include_device_info_html()
{
	printf("<div id=\"Info\" class=\"tabcontent\">");
	printf("<h3>Device Info</h3>");

	print_device_model();
	print_version_info();
	print_mac_address();

	printf("</div>");

}
