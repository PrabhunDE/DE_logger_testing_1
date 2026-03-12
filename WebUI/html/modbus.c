/*
 * modbus.c
 *
 *  Created on: 29-Jun-2021
 *      Author: anoop
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <dirent.h>
#include "../css/style.h"
#include "../js/script.h"
#include "../utils/utils.h"
#include "../backend/cJSON.h"

void include_mb_read_write_html();
void include_mb_user_config_div();

void read_json_string(char *dev_id, char *json_string)
{
	char filename[128] = { 0 };
	FILE *fp = NULL;

	sprintf(filename, "%s/%s.json", MB_DEVICE_INFO_FILE_PATH, dev_id);
	fp = fopen(filename, "r");

	if(NULL != fp)
	{
		size_t newLen = fread(json_string, sizeof(char), 8192, fp);
		json_string[newLen++] = '\0';
	    fclose(fp);
	}
}

bool mb_rw_enabled()
{
#ifdef MB_RW_EN_BY_USER	//Can be used to enable/disable modbus read/write by user
	FILE *fp = NULL;
	fp = fopen(MB_RW_ENABLE_FILE, "r");
	if(NULL != fp)
	{
		fclose(fp);
		return true;
	}
	return false;
#else
	return true;
#endif
}

/*arguement mode specifies form opening mode
 * mode : 0 for view only mode
 * mode : 1 for editing
*/
void load_device_details(char *data, uint8_t mode)
{
	char device_id[32] = { 0 };
	char json_string[8192] = { 0 };
	char *token = NULL;
	cJSON *root = NULL;
	cJSON *comm_info[8] = { NULL };
	cJSON **param_info = NULL;
	cJSON **param_list = NULL;
	int array_size = 0;
	int i = 0;
	int j = 0;
	char param_key[16] = { 0 };

	token = strstr(data, "devID=");
	strcpy(device_id, &token[strlen("devID=")]);
	device_id[strlen(device_id) - 1] = '\0';

	read_json_string(device_id, json_string);

	root = cJSON_Parse(json_string);

    array_size = cJSON_GetArraySize(root);
    array_size -= 8;

    param_info = (cJSON **)malloc(array_size * sizeof(cJSON *));
    param_list = (cJSON **)malloc(array_size * sizeof(cJSON *) * 4);

	printf("<form action=\"config.cgi\" name=\"formDevAdd\" class=\"formPopupContainer\" method=\"POST\">");

	comm_info[0] = cJSON_GetObjectItem(root, "deviceId");

	printf("<div>");

	comm_info[6] = cJSON_GetObjectItem(root, "modbusBus");
	printf("<label style=\"padding-right : 58px;\"><B>Device Bus</B></label>");
	printf("<select style=\"width: 205px; text-align: center\" id=\"device_bus\" name=\"device_bus\" onChange=changetextbox();>");
	if(NULL != comm_info[6])
	{
		if(mode)
		{
			if(RTU_RS232  == comm_info[6]->valueint)
			{
				printf("<option value=\"rs485\">Modbus RTU (RS-485)</option>");
				//printf("<option selected=\"selected\" value=\"rs232\">Modbus RTU (RS-232)</option>");
				//printf("<option value=\"tcp\">Modbus TCP </option>");
			}
			else if(RTU_RS485 == comm_info[6]->valueint)
			{
				printf("<option selected=\"selected\" value=\"rs485\">Modbus RTU (RS-485)</option>");
				//printf("<option value=\"rs232\">Modbus RTU (RS-232)</option>");
			}
			else
			{
				printf("<option value=\"rs485\">Modbus RTU (RS-485)</option>");
				//printf("<option value=\"rs232\">Modbus RTU (RS-232)</option>");
			}
		}
		else
		{
			if(RTU_RS232  == comm_info[6]->valueint)
			{
				printf("<option value=\"rs232\">Modbus RTU (RS-232)</option>");
			}
			else if(RTU_RS485 == comm_info[6]->valueint)
			{
				printf("<option value=\"rs485\">Modbus RTU (RS-485)</option>");
			}
			else
			{
				printf("<option value=\"tcp\">Modbus TCP </option>");
			}
		}	
	}

	printf("</select>");
	printf("<BR><BR>");

	printf("<label style=\"padding-right : 39px;\"><B>Device Name</B></label>");
	if(mode)
		printf("<input type=\"text\" name=\"device_id\" style=\"margin-left:6px\" readonly maxlen=\"32\" value=\"%s\">", comm_info[0]->valuestring);
	else
		printf("<input type=\"text\" name=\"device_id\" style=\"margin-left:6px\" readonly maxlen=\"32\" value=\"%s\">", comm_info[0]->valuestring);

	comm_info[5] = cJSON_GetObjectItem(root, "slaveId");

	printf("<BR><BR>");
	printf("<label style=\"padding-right : 76px;\"><B>Slave ID</B></label>");
	if(mode)
		printf("<input type=\"number\" min=\"0\" max=\"255\" required name=\"slave_id\" maxlen=\"32\" value=\"%s\">", comm_info[5]->valuestring);
	else
		printf("<input type=\"number\" min=\"0\" max=\"255\" readonly required name=\"slave_id\" maxlen=\"32\" value=\"%s\">", comm_info[5]->valuestring);

	comm_info[6] = cJSON_GetObjectItem(root, "poll_interval");

	printf("<BR><BR>");
	printf("<label style=\"padding-right : 29px;\"><B>Polling Interval</B></label>");
	if(mode)
		printf("<input type=\"number\" min=\"0\" required name=\"poll_interval\" value=\"%s\">", comm_info[6]->valuestring);
	else
		printf("<input type=\"number\" min=\"0\" readonly required name=\"poll_interval\" value=\"%s\">", comm_info[6]->valuestring);

	printf("</div>");

	comm_info[1] = cJSON_GetObjectItem(root, "baudrate");

	printf("<div class=\"mbSelectBbox\">");
	printf("<h5 style=\"height: 0px;\">Baud rate</h5>");
	if(mode)
		printf("<select style=\"width: 84px; text-align: center\" title=\"baudrate\" id=\"baudrate\" name=\"baudrate\" onChange=changetextbox();>");
	else
		printf("<select style=\"width: 84px; text-align: center\" disabled title=\"baudrate\" id=\"baudrate\" name=\"baudrate\" onChange=changetextbox();>");

	if(0 == strcmp("1200", comm_info[1]->valuestring))
	{
		printf("<option selected=\"selected\" value=\"1200\">1200</option>");
		printf("<option value=\"4800\">4800</option>");
		printf("<option value=\"9600\">9600</option>");
		printf("<option value=\"19200\">19200</option>");
		printf("<option value=\"38400\">38400</option>");
		printf("<option value=\"57600\">57600</option>");
		printf("<option value=\"115200\">115200</option>");
	}
	else if(0 == strcmp("4800", comm_info[1]->valuestring))
	{
		printf("<option value=\"1200\">1200</option>");
		printf("<option selected=\"selected\" value=\"4800\">4800</option>");
		printf("<option value=\"9600\">9600</option>");
		printf("<option value=\"19200\">19200</option>");
		printf("<option value=\"38400\">38400</option>");
		printf("<option value=\"57600\">57600</option>");
		printf("<option value=\"115200\">115200</option>");
	}
	else if(0 == strcmp("9600", comm_info[1]->valuestring))
	{
		printf("<option value=\"1200\">1200</option>");
		printf("<option value=\"4800\">4800</option>");
		printf("<option selected=\"selected\" value=\"9600\">9600</option>");
		printf("<option value=\"19200\">19200</option>");
		printf("<option value=\"38400\">38400</option>");
		printf("<option value=\"57600\">57600</option>");
		printf("<option value=\"115200\">115200</option>");
	}
	else if(0 == strcmp("19200", comm_info[1]->valuestring))
	{
		printf("<option value=\"1200\">1200</option>");
		printf("<option value=\"4800\">4800</option>");
		printf("<option value=\"9600\">9600</option>");
		printf("<option selected=\"selected\" value=\"19200\">19200</option>");
		printf("<option value=\"38400\">38400</option>");
		printf("<option value=\"57600\">57600</option>");
		printf("<option value=\"115200\">115200</option>");
	}
	else if(0 == strcmp("19200", comm_info[1]->valuestring))
	{
		printf("<option value=\"1200\">1200</option>");
		printf("<option value=\"4800\">4800</option>");
		printf("<option value=\"9600\">9600</option>");
		printf("<option value=\"19200\">19200</option>");
		printf("<option selected=\"selected\" value=\"38400\">38400</option>");
		printf("<option value=\"57600\">57600</option>");
		printf("<option value=\"115200\">115200</option>");
	}
	else if(0 == strcmp("57600", comm_info[1]->valuestring))
	{
		printf("<option value=\"1200\">1200</option>");
		printf("<option value=\"4800\">4800</option>");
		printf("<option value=\"9600\">9600</option>");
		printf("<option value=\"19200\">19200</option>");
		printf("<option value=\"38400\">38400</option>");
		printf("<option selected=\"selected\" value=\"57600\">57600</option>");
		printf("<option value=\"115200\">115200</option>");
	}
	else if(0 == strcmp("115200", comm_info[1]->valuestring))
	{
		printf("<option value=\"1200\">1200</option>");
		printf("<option value=\"4800\">4800</option>");
		printf("<option value=\"9600\">9600</option>");
		printf("<option value=\"19200\">19200</option>");
		printf("<option value=\"38400\">38400</option>");
		printf("<option value=\"57600\">57600</option>");
		printf("<option selected=\"selected\" value=\"115200\">115200</option>");
	}
	else
	{
		printf("<option value=\"1200\">1200</option>");
		printf("<option value=\"4800\">4800</option>");
		printf("<option selected=\"selected\" value=\"9600\">9600</option>");
		printf("<option value=\"19200\">19200</option>");
		printf("<option value=\"38400\">38400</option>");
		printf("<option value=\"57600\">57600</option>");
		printf("<option value=\"115200\">115200</option>");
	}
	printf("</select>");
	printf("</div>");

	comm_info[2] = cJSON_GetObjectItem(root, "startbit");

	printf("<div class=\"mbSelectBbox\">");
	printf("<h5 style=\"height: 0px;\">Data Bit<h5>");
	if(mode)
		printf("<select style=\"width: 84px; text-align: center\" title=\"start_bit\" id=\"start_bit\" name=\"start_bit\" onChange=changetextbox();>");
	else
		printf("<select style=\"width: 84px; text-align: center\" title=\"start_bit\" disabled id=\"start_bit\" name=\"start_bit\" onChange=changetextbox();>");

	if(5 == comm_info[2]->valueint)
	{
		printf("<option selected=\"selected\" value=\"5\">5</option>");
		printf("<option value=\"6\">6</option>");
		printf("<option value=\"7\">7</option>");
		printf("<option value=\"8\">8</option>");
	}
	else if(6 == comm_info[2]->valueint)
	{
		printf("<option value=\"5\">5</option>");
		printf("<option selected=\"selected\" value=\"6\">6</option>");
		printf("<option value=\"7\">7</option>");
		printf("<option value=\"8\">8</option>");
	}
	else if(7 == comm_info[2]->valueint)
	{
		printf("<option value=\"5\">5</option>");
		printf("<option value=\"6\">6</option>");
		printf("<option selected=\"selected\" value=\"7\">7</option>");
		printf("<option value=\"8\">8</option>");
	}
	else
	{
		printf("<option value=\"5\">5</option>");
		printf("<option value=\"6\">6</option>");
		printf("<option value=\"7\">7</option>");
		printf("<option selected=\"selected\" value=\"8\">8</option>");
	}

	printf("</select>");
	printf("</div>");

	comm_info[3] = cJSON_GetObjectItem(root, "stopbit");

	printf("<div class=\"mbSelectBbox\">");
	printf("<h5 style=\"height: 0px;\">Stop Bit</h5>");
	if(mode)
		printf("<select  style=\"width: 84px; text-align: center;\" title=\"stop_bit\" id=\"stop_bit\" name=\"stop_bit\" onChange=changetextbox();>");
	else
		printf("<select  style=\"width: 84px; text-align: center;\" title=\"stop_bit\" disabled id=\"stop_bit\" name=\"stop_bit\" onChange=changetextbox();>");

	if(0 == comm_info[3]->valueint)
	{
		printf("<option selected=\"selected\" value=\"1\">1</option>");
		printf("<option value=\"2\">2</option>");
	}
	else
	{
		printf("<option value=\"1\">1</option>");
		printf("<option selected=\"selected\" value=\"2\">2</option>");
	}

	printf("</select>");
	printf("</div>");

	comm_info[4] = cJSON_GetObjectItem(root, "parity");

	printf("<div class=\"mbSelectBbox\" style=\"padding-right : 0px;\">");
	printf("<h5 style=\"height: 0px;\">Parity</h5>");
	if(mode)
		printf("<select style=\"width: 84px; text-align: center\"  title=\"parity\" id=\"parity\" name=\"parity\" onChange=changetextbox();>");
	else
		printf("<select style=\"width: 84px; text-align: center\"  disabled title=\"parity\" id=\"parity\" name=\"parity\" onChange=changetextbox();>");

	if(0 == strcmp("none", comm_info[4]->valuestring))
	{
		printf("<option selected=\"selected\" value=\"none\">none</option>");
		printf("<option value=\"even\">even</option>");
		printf("<option value=\"odd\">odd</option>");
	}
	else if(0 == strcmp("even", comm_info[4]->valuestring))
	{
		printf("<option value=\"none\">none</option>");
		printf("<option selected=\"selected\" value=\"even\">even</option>");
		printf("<option value=\"odd\">odd</option>");
	}
	else if(0 == strcmp("odd", comm_info[4]->valuestring))
	{
		printf("<option value=\"none\">none</option>");
		printf("<option value=\"even\">even</option>");
		printf("<option selected=\"selected\" value=\"odd\">odd</option>");
	}
	else
	{
		printf("<option selected=\"selected\" value=\"none\">none</option>");
		printf("<option value=\"even\">even</option>");
		printf("<option value=\"odd\">odd</option>");
	}

	printf("</select>");
	printf("</div>");

	printf("<table id=\"devAddTable\" style=\"width:450px\">");
	printf("<tr>");
	printf("<th style=\"padding: 2px;font-size: 13px;\">");
	printf("Starting Address");
	printf("</th>");
	printf("<th style=\"padding: 2px;font-size: 13px;\">");
	printf("Function Code");
	printf("</th>");
	printf("<th style=\"padding: 2px;font-size: 13px;\">");
	printf("Number of Bytes");
	printf("</th>");
//	printf("<th style=\"padding: 2px;font-size: 13px;\">");
//	printf("Description");
//	printf("</th>");
	if(mode)
	{
		printf("<th style=\"padding: 2px;font-size: 13px;\">");
		printf("<input type=\"button\" value=\" +  \" style=\"width:35px\" onclick=\"addRowInDevAdd()\">");
		printf("</th>");
	}
	printf("</tr>");

	while(1)
	{
		printf("<tr>");
		sprintf(param_key, "param%d", i);

		param_info[i] = cJSON_GetObjectItem(root, param_key);

		param_list[j++] = cJSON_GetObjectItem(param_info[i], "starting_address");

		if(mode)
		{
			printf("<td><input type=\"number\" required id=\"regAddress%d\" name=\"regAddress%d\""
				" style=\"width: 150px;\" value=\"%d\"></td>", i + 1, i + 1, param_list[j - 1]->valueint);
		}
		else
		{
			printf("<td><input type=\"number\" readonly id=\"regAddress%d\" name=\"regAddress%d\""
				" style=\"width: 163px;\" value=\"%d\"></td>", i + 1, i + 1, param_list[j - 1]->valueint);
		}

		param_list[j++] = cJSON_GetObjectItem(param_info[i], "function_code");

		if(mode)
		{
			printf("<td><select style=\"width: 120px;\" id=\"funCode%d\" name=\"funCode%d\">", i + 1, i + 1);
			if(0 == (strcmp("0x02", (param_list[j - 1]->valuestring))))
			{
				printf("<option value=\"0x01\">0x01</option>");
				printf("<option selected=\"selected\" value=\"0x02\">0x02</option>");
				printf("<option value=\"0x03\">0x03</option>");
				printf("<option value=\"0x04\">0x04</option>");
			}
			else if(0 == (strcmp("0x03", (param_list[j - 1]->valuestring))))
			{
				printf("<option value=\"0x01\">0x01</option>");
				printf("<option value=\"0x02\">0x02</option>");
				printf("<option selected=\"selected\" value=\"0x03\">0x03</option>");
				printf("<option value=\"0x04\">0x04</option>");
			}
			else if(0 == (strcmp("0x04", (param_list[j - 1]->valuestring))))
			{
				printf("<option value=\"0x01\">0x01</option>");
				printf("<option value=\"0x02\">0x02</option>");
				printf("<option value=\"0x03\">0x03</option>");
				printf("<option selected=\"selected\" value=\"0x04\">0x04</option>");
			}
			else
			{
				printf("<option selected=\"selected\"  value=\"0x01\">0x01</option>");
				printf("<option value=\"0x02\">0x02</option>");
				printf("<option value=\"0x03\">0x03</option>");
				printf("<option value=\"0x04\">0x04</option>");
			}
			printf("</select></td>");
		}
		else
		{
			printf("<td><input type=\"text\" readonly required id=\"funCode%d\" name=\"funCode%d\""
				" style=\"width: 133px;\" value=\"%s\"></td>", i + 1, i + 1, param_list[j - 1]->valuestring);
		}

		param_list[j++] = cJSON_GetObjectItem(param_info[i], "data_type");

		if(mode)
		{
			printf("<td><select style=\"width: 150px;\" id=\"regCnt%d\" name=\"regCnt%d\">", i + 1, i + 1);
			if(0 == (strcmp("FP64", (param_list[j - 1]->valuestring))))
			{
				printf("<option value=\"INT16\">INT16</option>");
				printf("<option value=\"INT32\">INT32</option>");
				printf("<option value=\"INT64\">INT64</option>");
				printf("<option value=\"FP32\">FP32</option>");
				printf("<option selected=\"selected\" value=\"FP64\">FP64</option>");
			}
			else if(0 == (strcmp("FP32", (param_list[j - 1]->valuestring))))
			{
				printf("<option value=\"INT16\">INT16</option>");
				printf("<option value=\"INT32\">INT32</option>");
				printf("<option value=\"INT64\">INT64</option>");
				printf("<option selected=\"selected\" value=\"FP32\">FP32</option>");
				printf("<option value=\"FP64\">FP64</option>");
			}
			else if(0 == (strcmp("INT64", (param_list[j - 1]->valuestring))))
			{
				printf("<option value=\"INT16\">INT16</option>");
				printf("<option value=\"INT32\">INT32</option>");
				printf("<option selected=\"selected\" value=\"INT64\">INT64</option>");
				printf("<option value=\"FP32\">FP32</option>");
				printf("<option value=\"FP64\">FP64</option>");
			}
			else if(0 == (strcmp("INT32", (param_list[j - 1]->valuestring))))
			{
				printf("<option value=\"INT16\">INT16</option>");
				printf("<option selected=\"selected\" value=\"INT32\">INT32</option>");
				printf("<option value=\"INT64\">INT64</option>");
				printf("<option value=\"FP32\">FP32</option>");
				printf("<option value=\"FP64\">FP64</option>");
			}
			else
			{
				printf("<option selected=\"selected\" value=\"INT16\">INT16</option>");
				printf("<option value=\"INT32\">INT32</option>");
				printf("<option value=\"INT64\">INT64</option>");
				printf("<option value=\"FP32\">FP32</option>");
				printf("<option value=\"FP64\">FP64</option>");
			}
			printf("</select></td>");
		}
		else
		{
			printf("<td><input type=\"text\" readonly id=\"regCnt%d\" name=\"regCnt%d\""
				" style=\"width: 163px;\" value=\"%s\"></td>", i + 1, i + 1, param_list[j - 1]->valuestring);
		}
		param_list[j++] = cJSON_GetObjectItem(param_info[i], "parameter_name");
/*
		if(mode)
		{
			printf("<td><input type=\"text\" required id=\"paramName%d\" name=\"paramName%d\""
				" style=\"width: 133px;\" value=\"%s\"></td>", i + 1, i + 1, param_list[j - 1]->valuestring);
		}
		else
		{
			printf("<td><input type=\"text\" readonly id=\"paramName%d\" name=\"paramName%d\""
				" style=\"width: 178px;\" value=\"%s\"></td>", i + 1, i + 1, param_list[j - 1]->valuestring);
		}
*/
		if(mode)
		{
			printf("<td><input type=\"button\" value=\" - \" style=\"width:40px\" onclick=\"delRowInDevAdd(this)\"></td>");
		}
	
		printf("</tr>");

		if(++i >= array_size)
		{
			break;
		}
	}

	printf("</table>");
	printf("<BR><BR>");
	if(mode)
	{
		add_html_nbsp(40);
		printf("<input type=\"submit\" style=\"width: 60px; margin-left:26px\" value=\"Submit\">");
		add_html_nbsp(10);
		printf("<input type=\"button\" value=\"Cancel\" style=\"width: 60px\" onclick=\"popupNewdevAdd(0)\">");
	}
	else
	{
		add_html_nbsp(50);
		printf("<input type=\"button\" value=\"Close\" style=\"width: 80px; margin-left:26px\" onclick=\"popupNewdevAdd(0)\">");
	}
	printf("<form>");
}

void construct_mb_resp_div()
{
	cJSON *root = NULL;
	FILE *fp = NULL;
	char json_string[2048] = { 0 };

	printf("<div id=\"popupMbResp\" style=\"height:175px; margin-top:40px; padding:30px \" class=\"formPopup\">");
	printf("<table>");

	fp = fopen(MB_RESPONSE_FILE_PATH, "r");
	if(NULL != fp)
	{
		size_t newLen = fread(json_string, sizeof(char), 2048, fp);
		json_string[newLen++] = '\0';
		fclose(fp);
		root = cJSON_Parse(json_string);
		cJSON *action = cJSON_GetObjectItem(root, "action");
		if(NULL != action)
			printf("<tr><td style=\"width:125px\">Action</td><td style=\"width:400px\">%s</td></tr>", action->valuestring);

		cJSON *resp_status = cJSON_GetObjectItem(root, "status");
		if(NULL != resp_status)
			printf("<tr><td>Status</td><td>%s</td></tr>", resp_status->valuestring);

		cJSON *address = cJSON_GetObjectItem(root, "address");
		if(NULL != address)
			printf("<tr><td>Address</td><td>%s</td></tr>", address->valuestring);
		if(0 == strcmp("Success", resp_status->valuestring))
		{
			cJSON *val = cJSON_GetObjectItem(root, "value");
			if(NULL != val)
				printf("<tr><td>Value</td><td>%s</td></tr>", val->valuestring);
		}
		else
		{
			if(0 == strcmp("write", action->valuestring))
			{
				cJSON *val = cJSON_GetObjectItem(root, "value");
				if(NULL != val)
					printf("<tr><td>Value</td><td>%s</td></tr>", val->valuestring);
			}
			cJSON *error = cJSON_GetObjectItem(root, "error");
			if(NULL != error)
				printf("<tr><td>Error</td><td>%s</td></tr>", error->valuestring);
		}
	}
	else
	{
		printf("<tr><td style=\"width:125px\">Action</td><td style=\"width:400px\">%s</td></tr>", "Nil");
		printf("<tr><td>Response</td><td>%s</td></tr>", "Nil");
		printf("<tr><td>Status</td><td>%s</td></tr>", "Failed");
		if(0 == strcmp("Success", ""))
		{
			printf("<tr><td>Value</td><td>%s</td></tr>", "Nil");
		}
		else
		{
			printf("<tr><td>Error</td><td>%s</td></tr>", "Internal error : Response file not found!");
		}
	}

	cJSON_Delete(root);
	printf("</table>");
	printf("<BR><BR><input type=\"button\" value=\"Close\" style=\"width:80px; margin-left:220px; margin-top: -16px\" onclick=\"popupMbResp(0)\">");
	printf("</div>");
}

static bool isDevEnabled(char *devId)
{
	FILE *fp = NULL;
	bool status = false;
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
					status = true;
					break;
				}
			}
		}
		fclose(fp);
	}

	return status;
}

void list_registered_devices()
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

			printf("<div>");
    		printf("<form action=\"config.cgi\" id=\"manageDeviceForm%d\" method=\"POST\">", i);

			printf("<input type=\"hidden\" id=\"mb_dev_action%d\" name=\"action\">", i);
			printf("<input type=\"hidden\" id=\"devID\" name=\"devID\" value=\"%s\">", token);

			printf("<label style=\"width: 307px;display: inline-block;\"><b><i>%s</i></b></label>", token);
			add_html_nbsp(5);
			printf("<button type=\"button\" title=\"View\" style=\"margin-left:12px\" onclick=\"viewDevice(%d)\"><i class=\"fa fa-eye\"></i></button>", i);
			printf("<button type=\"button\" title=\"Edit\" style=\"margin-left:12px\" onclick=\"editDevice(%d)\"><i class=\"fa fa-edit\"></i></button>", i);
			printf("<button type=\"button\" title=\"Delete\" style=\"margin-left:12px\" onclick=\"deleteDevice(%d)\"><i class=\"fa fa-trash\"></i></button>", i);

			if(isDevEnabled(token))
			{
				printf("<button type=\"button\" title=\"Disable\" style=\"margin-left:12px\" onclick=\"swapStatus(%d)\"><i class=\"fa fa-toggle-on\"></i></button>", i);
			}
			else
			{
				printf("<button type=\"button\" title=\"Enable\" style=\"margin-left:12px\" onclick=\"swapStatus(%d)\"><i class=\"fa fa-toggle-off\"></i></button>", i);
			}
    		printf("</form>");

			printf("</div>");
    	 }

    	 closedir(d);
    }
}

void list_mb_db_file_datalist()
{
    DIR *d;
    struct dirent *dir;
    char *token = NULL;
    uint8_t i = 0;
    d = opendir(MB_DEVICE_DATABASE_PATH);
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

void include_modbus_html(char *data)
{

	include_modbus_page_js();

	printf("<div id=\"Modbus\" class=\"tabcontent\">");
	printf("<div class=\"subtab\">");
	printf("<button class=\"subtablinks\" style=\"width:25%%\" onclick=\"openSubTab(event, 'MBConfig')\">Configuration</button>");
	printf("<button class=\"subtablinks\" style=\"width:25%%\" onclick=\"openSubTab(event, 'MBReadWrite')\">Tester</button>");
	printf("<button class=\"subtablinks\" style=\"width:25%%\" onclick=\"openSubTab(event, 'UserConfig')\">User Config</button>");
	printf("</div>");

	printf("<div id=\"MBConfig\" class=\"subtabcontent\">");
	printf("<h3>Modbus configuration</h3>");
	printf("<form action=\"config.cgi\" name=\"formNewdevAdd\" method=\"POST\">");
	printf("<button type=\"submit\" style=\"width: 70px; height :35px; border-radius:7px;\" >ADD</button>");
	printf("<input type=\"hidden\" name=\"action\" value=\"add\">");
	printf("</form>");
	printf("<h3>Registered Devices</h3>");

	list_registered_devices();

	printf("</div>");

	printf("<div id=\"popup_fullscreen\" class=\"fullscreenContainer\">");
	printf("<div id=\"formDevAdd\" class=\"formPopup\">");
	printf("<form action=\"config.cgi\" id=\"mbNewDevAddForm\" name=\"formDevAdd\" class=\"formPopupContainer\" method=\"POST\">");

	if(NULL != strstr(data,"action=edit"))
	{
		printf("<h3 style=\"text-align:center\">Edit Devices</h3>");

		load_device_details(data, 1);
	}
	else if(NULL != strstr(data,"action=view"))
	{
		printf("<h3 style=\"text-align:center\">View Device</h3>");

		load_device_details(data, 0);
	}
	else
	{
		printf("<h3 style=\"text-align:center\">Add Device</h3>");
		printf("<div>");
		printf("<label style=\"padding-right : 58px;\"><B>Device Bus</B></label>");
		printf("<select style=\"width: 205px; text-align: center\" id=\"device_bus\" name=\"device_bus\" onChange=changetextbox();>");
		printf("<option value=\"rs485\">Modbus RTU (RS-485)</option>");
		//printf("<option value=\"rs232\">Modbus RTU (RS-232)</option>");
		//printf("<option value=\"tcp\">Modbus TCP </option>");

		printf("</select>");
		printf("<BR><BR>");
		printf("<label style=\"padding-right : 39px;\"><B>Device Name</B></label>");
		printf("<input type=\"text\" style=\"margin-left:6px\" required name=\"device_id\" maxlen=\"32\">");
		printf("<BR><BR>");
		printf("<label style=\"padding-right : 76px;\"><B>Slave ID</B></label>");
		printf("<input type=\"number\" min=\"0\" max=\"255\" required name=\"slave_id\" maxlen=\"32\">");
		printf("<BR><BR>");
		printf("<label style=\"padding-right : 29px;\"><B>Polling Interval</B></label>");
		printf("<input type=\"number\" min=\"0\" required name=\"poll_interval\">");
		printf("</div>");

		printf("<div class=\"mbSelectBbox\">");
		printf("<h5 style=\"height: 0px;\">Baud rate</h5>");
		printf("<select style=\"width: 84px; text-align: center\" title=\"baudrate\" id=\"baudrate\" name=\"baudrate\" onChange=changetextbox();>");

		printf("<option value=\"1200\">1200</option>");
		printf("<option value=\"4800\">4800</option>");
		printf("<option selected=\"selected\" value=\"9600\">9600</option>");
		printf("<option value=\"19200\">19200</option>");
		printf("<option value=\"38400\">38400</option>");
		printf("<option value=\"57600\">57600</option>");
		printf("<option value=\"115200\">115200</option>");

		printf("</select>");
		printf("</div>");

		printf("<div class=\"mbSelectBbox\">");
		printf("<h5 style=\"height: 0px;\">Data Bit<h5>");
		printf("<select  style=\"width: 84px; text-align: center\" title=\"start_bit\" id=\"start_bit\" name=\"start_bit\" onChange=changetextbox();>");
		printf("<option value=\"5\">5</option>");
		printf("<option value=\"6\">6</option>");
		printf("<option value=\"7\">7</option>");
		printf("<option selected=\"selected\" value=\"8\">8</option>");
		printf("</select>");
		printf("</div>");

		printf("<div class=\"mbSelectBbox\">");
		printf("<h5 style=\"height: 0px;\">Stop Bit</h5>");

		printf("<select  style=\"width: 84px; text-align: center;\" title=\"stop_bit\" id=\"stop_bit\" name=\"stop_bit\" onChange=changetextbox();>");
		printf("<option value=\"0\">0</option>");
		printf("<option selected=\"selected\" value=\"1\">1</option>");
		printf("</select>");
		printf("</div>");

		printf("<div class=\"mbSelectBbox\" style=\"padding-right : 0px;\">");
		printf("<h5 style=\"height: 0px;\">Parity</h5>");
		printf("<select  style=\"width: 84px; text-align: center\"  title=\"parity\" id=\"parity\" name=\"parity\" onChange=changetextbox();>");
		printf("<option selected=\"selected\" value=\"none\">none</option>");
		printf("<option value=\"even\">even</option>");
		printf("<option value=\"odd\">odd</option>");
		printf("</select>");
		printf("</div>");
		
		printf("<table></table><BR>");
		printf("<label style=\"padding-right : 0px;\"><B>Register Configuration</B></label><BR><BR>");
		printf("<select  style=\"width: 225px; text-align: center;\" id=\"mb_config_mode\" name=\"mb_config_mode\" onChange=changeMbDevAddMode();>");
		printf("<option value=\"regConfFromDb\">Pick Configuration from Databse</option>");
		printf("<option selected=\"1\" value=\"regConfFromUser\">Add Configuration Manually</option>");
		printf("</select>");
		printf("<BR><BR>");

		printf("<div id=\"mb_db_items\" hidden=\"true\">");
		printf("<p style=\"padding-right : 0px;\"><B>Select Configuration</B></p> ");
		printf("<select style=\"width: 225px; text-align: left;\" id=\"mb_db_item\" name=\"mb_db_item\">");
		printf("<option selected=\"1\" value=\"--select--\"> -- select -- </option>");
		list_mb_db_file_datalist();
		printf("</select>");
		printf("</div>");

		printf("<table id=\"devAddTable\" style=\"width:450px\">");
		printf("<tr>");
		printf("<th style=\"padding: 2px;font-size: 13px;\">");
		printf("Starting Address");
		printf("</th>");
		printf("<th style=\"padding: 2px;font-size: 13px;\">");
		printf("Function Code");
		printf("</th>");
		printf("<th style=\"padding: 2px;font-size: 13px;\">");
		printf("Data type");
		printf("</th>");
	//	printf("<th style=\"padding: 2px;font-size: 13px;\">");
	//	printf("Description");
	//	printf("</th>");
		printf("<th style=\"padding: 2px;font-size: 13px;\">");
		printf("<input type=\"button\" value=\" +  \" style=\"width:35px\" onclick=\"addRowInDevAdd()\">");

		printf("</th>");
		printf("</tr>");

		printf("</table>");
		printf("<BR><BR>");
		add_html_nbsp(40);
		printf("<input type=\"submit\" style=\"width: 60px; margin-left:26px\" value=\"Submit\">");
		add_html_nbsp(10);
		printf("<input type=\"button\" value=\"Cancel\" style=\"width:60px\" onclick=\"popupNewdevAdd(0)\">");
	}

	printf("</form>");
	printf("</div>");
	printf("</div>");

	printf("<form action=\"config.cgi\" id=\"form_mb_dev_refresh\" name=\"form_mb_dev_refresh\" method=\"POST\">");
	printf("<input type=\"hidden\" name=\"action\" value=\"refresh\">");
	printf("</form>");

	include_mb_read_write_html();

	construct_mb_resp_div();

	include_mb_user_config_div();

	printf("</div>");

}
