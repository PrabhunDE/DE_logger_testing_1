/*
 * relay.c
 *
 *  Created on: 09-Aug-2021
 *      Author: anoop
 */

#include <string.h>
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

void include_peripheral_html()
{
	read_peripheral_config();

	printf("<div id=\"Peripheral\" class=\"tabcontent\">");
	printf("<div class=\"subtab\">");
	printf("<button class=\"subtablinks\" style=\"width:25%%\" onclick=\"openSubTab(event, 'relay')\">Relay</button>");
	//printf("<button class=\"subtablinks\" style=\"width:25%%\" onclick=\"openSubTab(event, 'port')\">Port</button>");
	printf("<button class=\"subtablinks\" style=\"width:25%%\" onclick=\"openSubTab(event, 'usb')\">USB</button>");
	printf("<button class=\"subtablinks\" style=\"width:25%%\" onclick=\"openSubTab(event, 'digital')\">Digital</button>");
	printf("</div>");

	printf("<div id=\"relay\" class=\"subtabcontent\">");
	printf("<h4>Relay</h4>");
	printf("<form action=\"config.cgi\" name=\"peripheral_form_relay\" method=\"POST\" onsubmit=\"submitNeedsRebootWarning();\">");
	printf("<table style=\"width:450px\">");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Status");
	printf("</td>");
	printf("<td>");
	printf("<select title=\"relay_en\" id=\"relay_en\" name=\"relay_en\" onChange=changetextbox();>");
	if(strcmp(relay_status, "enable") == 0)
	{
		printf("<option selected value=\"enable\">Enable</option>");
		printf("<option value=\"disable\">Disable</option>");
	}
	else
	{
		printf("<option value=\"enable\">Enable</option>");
		printf("<option selected value=\"disable\">Disable</option>");
	}
	printf("</select>");
	printf("</td>");
	printf("</tr>");
	printf("</table>");
	printf("<BR><BR>");
	add_html_nbsp(40);
	printf("<input type=\"submit\" style=\"width:80px\" value=\"Save\">");
	printf("</form>");
	printf("</div>");

	printf("<div id=\"port\" class=\"subtabcontent\">");
	printf("<h4>Port Settings</h4>");
	printf("<form action=\"config.cgi\" name=\"peripheral_form_rs232\" method=\"POST\" onsubmit=\"submitNeedsRebootWarning();\">");
	printf("<table style=\"width:450px\">");

	//Start Bit
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Start Bit");
	printf("</td>");
	printf("<td>");
	printf("<select title=\"rs232_start_bit\" id=\"rs232_start_bit\" name=\"rs232_start_bit\" onChange=changetextbox();>");
	printf("<option selected value=\"8\">8</option>");
	printf("</select>");
	printf("</td>");
	printf("</tr>");

	//Stop Bit
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Stop Bit");
	printf("</td>");
	printf("<td>");
	printf("<select title=\"rs232_stop_bit\" id=\"rs232_stop_bit\" name=\"rs232_stop_bit\" onChange=changetextbox();>");
	printf("<option selected value=\"1\">1</option>");
	printf("</select>");
	printf("</td>");
	printf("</tr>");

	//Parity
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Parity");
	printf("</td>");
	printf("<td>");
	printf("<select title=\"rs232_parity\" id=\"rs232_parity\" name=\"rs232_parity\" onChange=changetextbox();>");
	printf("<option selected value=\"none\">None</option>");
	printf("</select>");
	printf("</td>");
	printf("</tr>");

	//Baudrate
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Baudrate");
	printf("</td>");
	printf("<td>");
	printf("<select title=\"rs232_baudrate\" id=\"rs232_baudrate\" name=\"rs232_baudrate\" onChange=changetextbox();>");
	if(0 == strcmp(rs232_baudrate_value, "115200"))
	{
		printf("<option value=\"9600\">9600</option>");
		printf("<option selected value=\"115200\">115200</option>");
	}
	else
	{
		printf("<option selected value=\"9600\">9600</option>");
		printf("<option value=\"115200\">115200</option>");
	}
	printf("</select>");
	printf("</td>");
	printf("</tr>");
	printf("</table>");
	printf("<BR><BR>");
	add_html_nbsp(40);
	printf("<input type=\"submit\" style=\"width:80px\" value=\"Save\">");
	printf("</form>");
	printf("</div>");

	printf("<div id=\"usb\" class=\"subtabcontent\">");
	printf("<h4>USB</h4>");
	printf("<form action=\"config.cgi\" name=\"peripheral_form_usb\" method=\"POST\" onsubmit=\"submitNeedsRebootWarning();\">");
	printf("<table style=\"width:450px\">");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Status");
	printf("</td>");
	printf("<td>");
	printf("<select title=\"usb_en\" id=\"usb_en\" name=\"usb_en\" onChange=changetextbox();>");
	if(strcmp(usb_status, "enable") == 0)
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
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Port");
	printf("</td>");
	printf("<td>");
	printf("<select title=\"usb_port\" id=\"usb_port\" name=\"usb_port\" onChange=changetextbox();>");
	printf("<option selected value=\"USB0\">USB0</option>");
	/*
	if(strcmp(usb_port, "USB1") == 0)
	{
		printf("<option value=\"USB0\">USB0</option>");
		printf("<option selected value=\"USB1\">USB1</option>");
	}
	else
	{
		printf("<option selected value=\"USB0\">USB0</option>");
		printf("<option value=\"USB1\">USB1</option>");
	}
	*/
	printf("</td>");
	printf("</tr>");
	printf("</table>");
	printf("<BR><BR>");
	add_html_nbsp(40);
	printf("<input type=\"submit\" style=\"width:80px\" value=\"Save\">");
	printf("</form>");
	printf("</div>");

	printf("<div id=\"digital\" class=\"subtabcontent\">");
	printf("<h4>Digital Channel0</h4>");
	printf("<form action=\"config.cgi\" name=\"peripheral_form_digital\" method=\"POST\" onsubmit=\"submitNeedsRebootWarning();\">");
	printf("<table style=\"width:450px\">");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Status");
	printf("</td>");
	printf("<td>");
	printf("<select title=\"digital_ch0_en\" id=\"digital_ch0_en\" name=\"digital_ch0_en\" onChange=changetextbox();>");
	if(strcmp(digital_ch0_status,"enable") == 0)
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
	printf("<BR>");
	printf("<h4>Digital Channel1</h4>");
	printf("<table style=\"width:450px\">");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Status");
	printf("</td>");
	printf("<td>");
	printf("<select title=\"digital_ch1_en\" id=\"digital_ch1_en\" name=\"digital_ch1_en\" onChange=changetextbox();>");
	if(strcmp(digital_ch1_status,"enable") == 0)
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
	printf("</div>");
}
