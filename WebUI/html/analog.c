/*
 * analog.c
 *
 *  Created on: 09-Aug-2021
 *      Author: anoop
 */

#include "../css/style.h"
#include "../js/script.h"
#include "../utils/utils.h"
#include "../backend/cJSON.h"
#include <string.h>


void read_analog_config(analog_channel_config_t *config)
{
	FILE *fp = NULL;
	cJSON *root = NULL;
	cJSON *ch0 = NULL;
	cJSON *ch0_status = NULL;
	cJSON *ch1 = NULL;
	cJSON *ch1_status = NULL;
	cJSON *ch2 = NULL;
	cJSON *ch2_status = NULL;
	cJSON *ch2_calib_low_limit = NULL;
	cJSON *ch2_calib_high_limit = NULL;

	char json_string[512] = { 0 };

	fp = fopen(ANALOG_CHANNEL_CFG_PATH, "r");

	if(NULL != fp)
	{
		size_t newLen = fread(json_string, sizeof(char), 512, fp);
		json_string[newLen++] = '\0';
	    fclose(fp);

		root = cJSON_Parse(json_string);
		ch0 = cJSON_GetObjectItem(root, "ch0");
		ch0_status = cJSON_GetObjectItem(ch0, "status");
		if(NULL != ch0_status)
		{
			strcpy(config->ch0.status, ch0_status->valuestring);
		}

		ch1 = cJSON_GetObjectItem(root, "ch1");
		ch1_status = cJSON_GetObjectItem(ch1, "status");
		if(NULL != ch1_status)
		{
			strcpy(config->ch1.status, ch1_status->valuestring);
		}

		ch2 = cJSON_GetObjectItem(root, "ch2");
		ch2_status = cJSON_GetObjectItem(ch2, "status");
		if(NULL != ch2_status)
		{
			strcpy(config->ch2.status, ch2_status->valuestring);
		}
		ch2_calib_low_limit = cJSON_GetObjectItem(ch2, "calib_low_limit");
		if(NULL != ch2_calib_low_limit)
		{
			config->ch2.calib_low_limit = ch2_calib_low_limit->valueint;
		}
		ch2_calib_high_limit = cJSON_GetObjectItem(ch2, "calib_high_limit");
		if(NULL != ch2_calib_high_limit)
		{
			config->ch2.calib_high_limit = ch2_calib_high_limit->valueint;
		}
	}

}

void include_analog_channel_html()
{
	analog_channel_config_t analog_channel_config = { 0 };

	read_analog_config(&analog_channel_config);

	printf("<div id=\"Analog\" class=\"tabcontent\">");
	printf("<div class=\"subtab\">");
	printf("<button class=\"subtablinks\" style=\"width:25%%\" onclick=\"openSubTab(event, 'zero2ten')\">0-10 V</button>");
	printf("<button class=\"subtablinks\" style=\"width:25%%\" onclick=\"openSubTab(event, 'four2twenty')\">4-20 mA</button>");
	printf("</div>");

	printf("<div id=\"zero2ten\" class=\"subtabcontent\">");
	printf("<form action=\"config.cgi\" name=\"analog_config_form\" method=\"POST\" onsubmit=\"submitNeedsRebootWarning();\">");
	printf("<h4>CHANNEL 0</h4>");
	printf("<table style=\"width:450px\">");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Status");
	printf("</td>");
	printf("<td>");
	printf("<select title=\"analog_ch0_en\" id=\"analog_ch0_en\" name=\"analog_ch0_en\" onChange=changetextbox();>");
	if(strcmp(analog_channel_config.ch0.status,"enable") == 0)
	{
		printf("<option selected value=\"enable\">Enable</option>");
		printf("<option value=\"disable\">Disable</option>");
	}
	else
	{
		printf("<option value=\"enable\">Enable</option>");
		printf("<option selected value=\"disable\">Disable</option>");
	}
	printf("</td>");
	printf("</tr>");

	printf("</table>");

	printf("<BR>");
	printf("<h4>CHANNEL 1</h4>");
	printf("<table style=\"width:450px\">");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Status");
	printf("</td>");
	printf("<td>");
	printf("<select title=\"analog_ch1_en\" id=\"analog_ch1_en\" name=\"analog_ch1_en\" onChange=changetextbox();>");
	if(strcmp(analog_channel_config.ch1.status,"enable") == 0)
	{
		printf("<option selected value=\"enable\">Enable</option>");
		printf("<option value=\"disable\">Disable</option>");
	}
	else
	{
		printf("<option value=\"enable\">Enable</option>");
		printf("<option selected value=\"disable\">Disable</option>");
	}	printf("</td>");
	printf("</tr>");

	printf("</table>");
	printf("<BR><BR>");
	add_html_nbsp(40);
	printf("<input type=\"submit\" style=\"width:80px\" value=\"Save\">");
	printf("</form>");
	printf("</div>");

	printf("<div id=\"four2twenty\" class=\"subtabcontent\">");
	printf("<h4>4-20 mA</h4>");
	printf("<form action=\"config.cgi\" name=\"analog_config_form_4_20\" method=\"POST\" onsubmit=\"submitNeedsRebootWarning();\">");
	printf("<table style=\"width:450px\">");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Status");
	printf("</td>");
	printf("<td>");
	printf("<select title=\"analog_ch2_en\" id=\"analog_ch2_en\" name=\"analog_ch2_en\" onChange=changetextbox();>");
	if(strcmp(analog_channel_config.ch2.status,"enable") == 0)
	{
		printf("<option selected value=\"enable\">Enable</option>");
		printf("<option value=\"disable\">Disable</option>");
	}
	else
	{
		printf("<option value=\"enable\">Enable</option>");
		printf("<option selected value=\"disable\">Disable</option>");
	}	printf("</td>");
	printf("</tr>");
	printf("</table>");
	printf("<BR><BR>");

	printf("<h5>Calibration</h5>");
	printf("<table style=\"width:450px\">");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("4 mA");
	printf("</td>");
	printf("<td>");
	if(0 == analog_channel_config.ch2.calib_low_limit)
	{
		analog_channel_config.ch2.calib_low_limit = 177;
	}
	printf("<input type=\"number\" min=\"175\" max=\"180\" value=\"%d\" name=\"ch2_calib_low_limit\">",
																		analog_channel_config.ch2.calib_low_limit);
	printf("</td>");
	printf("</tr>");

	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("20 mA");
	printf("</td>");
	printf("<td>");
	if(0 == analog_channel_config.ch2.calib_high_limit)
	{
		analog_channel_config.ch2.calib_high_limit = 868;
	}
	printf("<input type=\"number\" min=\"860\" max=\"870\" value=\"%d\" name=\"ch2_calib_high_limit\">",
																		analog_channel_config.ch2.calib_high_limit);
	printf("</td>");
	printf("</tr>");

	printf("</table>");
	printf("<BR><BR>");
	add_html_nbsp(40);
	printf("<input type=\"submit\" style=\"width:80px\" value=\"Save\">");
	printf("</form>");
	printf("</div>");


	printf("</div>");
}
