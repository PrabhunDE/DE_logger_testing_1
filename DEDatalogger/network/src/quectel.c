/*
 * quectel.c
 *
 *  Created on: 16-Aug-2021
 *      Author: innostech
 */

#include <pthread.h>
#include "../inc/quectel.h"
#include "../../config/inc/config_parser.h"
#include "../../app/inc/core.h"

static int fd_ql_ec25 = 0;

static ql_info_t ql_info = { 0 };

static char txBuff[MAX_JSON_LEN] = { 0 };

static bool data_send_success = false;

/**
 * @brief:function to send a command to quectel module
 * @param:char *command:command string
 * uint16_t len:length of command
 * @retval:boolean
 */
bool send_command(char *command, uint16_t len)
{
	tcflush(fd_ql_ec25, TCIOFLUSH);
	if(-1 == write(fd_ql_ec25, command, len))
	{
		return false;
	}

	return true;
}

/**
 * @brief:function to receive data from quectel module
 * @param:char *rx_data : pointer to receive buffer
 * char *resp_expctd : expected data from quectel
 * int timeout : timeout value in Milliseconds
 */
bool recv_responce(char *rx_data, char *resp_expctd, int timeout)
{
	uint8_t count = 0;
	uint8_t read_count = 0;

	timeout /= 100;

	memset(rx_data, 0, GSM_BUF_SIZE);

	while(read_count < (GSM_BUF_SIZE - 1))
	{

		read_count += read(fd_ql_ec25, (char*)rx_data + read_count, 128);

		if(NULL != strstr((char *)rx_data, resp_expctd))
		{
			return true;
		}

		usleep(100000);
		count++;

		if (count >= timeout)
		{
			break;
		}

	}

	return false;
}

/**
 * @brief:function to execute an AT command through UART
 * @param:command:AT command
 * response:pointer to store expected response
 * resp_data:pointer to store actual response
 * response_wait:timeout in Milliseconds
 * @retval:true/false
 */
bool execute_at_command(char *command, char *rsp_expctd,char *rsp_rcvd, uint16_t timeout)
{
	uint8_t retry = 0;
	bool status = false;

	while(retry < 3)
	{
		if(send_command(command, strlen(command)))
		{
			if(recv_responce(rsp_rcvd, rsp_expctd, timeout))
			{
				status = true;
				break;
			}
		}
		retry++;
	}

	remove_character(rsp_rcvd, '\n');

	if(NULL == strstr(command, "QIACT"))
	{
		DBG_PRINT("%s\t\t\t\t\t\t\t\t\t%s\t\t%s\n",command, status ? "Success" : "Failed", rsp_rcvd);
		//DBG_PRINT("%s\t\t\t\t\t\t\t\t\t%s\n",command, status ? "Success" : "Failed");
	}

	return status;
}

/**
 * @brief:function to check network registration of the module
 *  *AT       - check for communication
 *  *ATE0     - Disable module echo response
 *  *AT+CPIN? - Indicates whether any password is required or not
 *  *AT+CREG? - check status of network registration,
 *  	1:Registered, home network
 *  	5:Registered, roaming
 * @param:void
 * @retval:boolean
 */
static bool quectel_check_network_registration(void)
{
	char resp_buf[GSM_BUF_SIZE] = { 0 };
	uint8_t retry_count = 0;

	for (retry_count = 0; retry_count <= INIT_CMD_RETRY_COUNT; retry_count++)
	{
		if((execute_at_command("AT\r", "OK", resp_buf, 200)) && (execute_at_command("ATE0\r", "OK", resp_buf, 200)) &&
		   (execute_at_command("AT+CPIN?\r", "OK", resp_buf, 200)) && (execute_at_command("AT+CREG?\r", "1", resp_buf, 200)
		   || (execute_at_command("AT+CREG?\r", "5", resp_buf, 200))))
		{
			return true;
		}
	}
	return false;
}

/**
 * @brief:function to attach to the GPRS service
 * Indicates the state of PS attachment
 * 	0 - Detached
 * 	1 - Attached
 * @param:void
 * @retval:boolean
 */
static bool quectel_attach_to_gprs_service(void)
{
	uint8_t retry_count;
	char resp_buf[GSM_BUF_SIZE] = { 0 };
	for (retry_count = 0; retry_count < INIT_CMD_RETRY_COUNT; retry_count++)
	{
	    if(execute_at_command("AT+CGATT?\r", "+CGATT: 1", resp_buf, 300))
	    {
	    	return true;
	    }
	    execute_at_command("AT+CGATT=1\r", "OK", resp_buf, 300);
	}

	DBG_ERR("%s\n", "Failed to attach GPRS service!");
	return false;
}

static bool pdp_attach_timer_expired()
{
	static time_t time_start = 0;
	time_t time_now = time(NULL);
	if(10 <= (time_now - time_start))
	{
		time_start = time_now;
		return true;
	}

	return false;
}

/**
 * @brief:function to attach pdp
 * 	AT+QIACT? :query the context state
 * 	AT+QIACT=1:Acticate the context 1
 * @param:void
 * @retval:boolean
 */
static bool quectel_attach_to_pdp(void)
{
	uint8_t retry_count = 0;
	char resp_buf[GSM_BUF_SIZE] = { 0 };

	for (retry_count = 0; retry_count < INIT_CMD_RETRY_COUNT; retry_count++)
	{
		if(execute_at_command("AT+QIACT?\r", "1", resp_buf, 1000))
		{
			return true;
		}

		execute_at_command("AT+QIACT=1\r", "OK", resp_buf, 1000);
	}

	return false;
}

/**
 * @brief:function to fetch signal strength
 * @param:pointer to store signal strength
 * @retval:boolean
 */
static bool quectel_get_signal_strength(char *signal)
{
	char *signal_ptr = NULL;
	char resp_buf[GSM_BUF_SIZE] = { 0 };

	if(!execute_at_command("AT+CSQ\r", "+CSQ:", resp_buf, 1000))
	{
		return false;
	}

	signal_ptr = strstr(resp_buf, "+CSQ:");
	if(signal_ptr == NULL)
	{
		printf("\nsignal_ptr == NULL\n");
		strcpy(signal, "00-00");
		return false;
	}
	strncpy(signal, (signal_ptr + QUECTEL_SIGNAL_STRENGTH_START_LOC), QUECTEL_SIGNAL_STRENGTH_SIZE);
	remove_character(signal,'\n');
	remove_character(signal,'\r');
	remove_character(signal,' ');

	/*replace ',' character from signal string to avoid conflict in JSON*/
	replace_character(signal,',','-');
	return true;
}

/**
 * @brief:function to activate wireless connection
 * @param:APN
 * @retval:boolean
 */
static bool quectel_activate_wireless_connection(char *apn)
{
	uint8_t retry_count = 0;
	char qicsgp_command[64] = { 0 };
	char resp_buf[GSM_BUF_SIZE] = { 0 };
    sprintf(qicsgp_command,"AT+QICSGP=1,1,\"%s\",\"\",\"\",1\r", apn);
	for (retry_count = 0; retry_count < INIT_CMD_RETRY_COUNT; retry_count++)
	{
		if(execute_at_command(qicsgp_command, "OK", resp_buf, 1000))
		{
			return true;
		}
	}
	return false;
}

/**
 * @brief:function to set system time from Quectel GSM module
 * set system time using system command
 * @param:void
 * @retval:boolean
 */
bool fetch_time_from_qlec25(char *ntp)
{
	char resp_buff[GSM_BUF_SIZE] = { 0 };
	char cmd[128] = { 0 };
	char *timestring = NULL;
	char *datestring = NULL;
	struct tm time_info = { 0 };
	time_t local_time = 0;
	time_t utc_time = 0;

	sprintf(cmd, "AT+QNTP=1,\"%s\",%d\r", ntp, 123); //Using default NTP port (123)

	tcflush(fd_ql_ec25, TCIOFLUSH);
	usleep(100000);

	if(write(fd_ql_ec25, cmd, strlen(cmd)))
	{
		usleep(2000000);
		read(fd_ql_ec25, resp_buff, sizeof(resp_buff));
		printf("\n%s\n", resp_buff);

		timestring = strstr(resp_buff, "+QNTP: 0,");
		if(NULL != timestring)
		{
			timestring = strtok(timestring, "+");
			if(NULL != timestring)
				timestring = strtok(timestring, "\"");
			if(NULL != timestring)
				timestring = strtok(NULL, "\"");
			if(NULL != timestring)
				timestring = strtok(timestring, ",");

			datestring = strtok(NULL, ",");

			if(NULL != timestring)
			{
				time_info.tm_year = atoi(strtok(timestring, "/")) - 1900;
				time_info.tm_mon = atoi(strtok(NULL, "/")) - 1;
				time_info.tm_mday = atoi(strtok(NULL, "/"));
			}

			if(NULL != datestring)
			{
				time_info.tm_hour = atoi(strtok(datestring, ":"));
				time_info.tm_min = atoi(strtok(NULL, ":"));
				time_info.tm_sec = atoi(strtok(NULL, ":"));
			}

			memset(cmd, 0, sizeof(cmd));
			DBG_PRINT("\nTime received from Quectel (UTC) -> %d-%d-%d %d:%d:%d\n",time_info.tm_year + 1900,
					time_info.tm_mon + 1, time_info.tm_mday, time_info.tm_hour, time_info.tm_min, time_info.tm_sec);

			/*Converting UTC to Localtime*/
			utc_time = mktime(&time_info);
			local_time = convert_utc_to_localtime(utc_time);
			struct tm *local_tm_info = localtime(&local_time);

			DBG_PRINT("\nTime converted to Local time -> %d-%d-%d %d:%d:%d\n", local_tm_info->tm_year + 1900,
					local_tm_info->tm_mon + 1, local_tm_info->tm_mday, local_tm_info->tm_hour, local_tm_info->tm_min, local_tm_info->tm_sec);

			sprintf(cmd, "date --set \"%d-%d-%d %d:%d:%d\"", local_tm_info->tm_year + 1900, local_tm_info->tm_mon + 1,
					local_tm_info->tm_mday, local_tm_info->tm_hour, local_tm_info->tm_min, local_tm_info->tm_sec);
			DBG_PRINT("\nSetting system time -> %s\n", cmd);
			system(cmd);
			/*set the time in external RTC also*/
			mcp7940_time_t rtc_time = {
				.year = local_tm_info->tm_year + 1900,
				.month = local_tm_info->tm_mon + 1,
				.day = local_tm_info->tm_mday,
				.hour = local_tm_info->tm_hour,
				.min = local_tm_info->tm_min,
				.sec = local_tm_info->tm_sec
			};

			if(!set_time_in_external_rtc(rtc_time))
			{
				DBG_ERR("%s\n", "Failed to set time in external RTC");
			}
		}
	}
	return false;
}

/**
 * @brief:Function to initialize Quectel module
 * @param:char *apn:APN eg:"airtelgprs.com"
 * @retval:boolean
 */
bool initialize_quectel(char *apn)
{
	char sig_strength[16] = { 0 };

	if(apn == NULL)
	{
		DBG_ERR("%s\n", "APN not found QLEC25 Error!");
		return false;
	}

	DBG_INFO("%s\n", "Initializing QLEC25.....");

	if(quectel_check_network_registration())
	{
		if(quectel_get_signal_strength(sig_strength))
		{
			DBG_ERR("Signal strength : %s\n", sig_strength);
		}

		return true;
	}

	DBG_ERR("%s\n", "Failed to initialize quectel!");

	return false;
}

static bool sms_check_timer_expired()
{
	static time_t time_start = 0;
	time_t time_now = time(NULL);
	if(QL_SMS_CHECK_INTERVAL <= (time_now - time_start))
	{
		DBG_PRINT("%s\n", "SMS Check timer expired");
		time_start = time_now;
		return true;
	}

	return false;
}
/**
 * @brief function to check whether any new SMS is received or not
 * @param void
 * @return uint8_t number of new SMS messages
 */
static int16_t check_for_new_sms(void)
{
	char resp_buf[GSM_BUF_SIZE] = { 0 };
	char *token = NULL;

	if(!sms_check_timer_expired())
	{
		return 0;
	}

	if(execute_at_command("AT+CPMS?\r", "OK", resp_buf, 2000))
	{
		//Response will be like "+CPMS: "ME",98,255,"ME",98,255,"ME",98,255"
		if(NULL != strstr(resp_buf, "+CPMS"))
		{
			token = strtok(resp_buf, ",");
			if(NULL != token)
			{
				token = strtok(NULL, ",");
				if(NULL != token)
				{
					DBG_PRINT("%d SMS found\n", atoi(token));
					return atoi(token);
				}
			}
		}
	}
	else
	{
		DBG_ERR("%s\n", "Failed to check whether new SMS received or not!");
	}

	return 0;
}

/**
 * @brief function to read an SMS using the SMS id
 * 
 * @param sms_id 
 * @return true 
 * @return false 
 */
static bool read_sms(int16_t sms_id, char *resp_buf)
{
	char sms_read_cmd[16] = { 0 };
	sprintf(sms_read_cmd, "AT+CMGR=%d\r", sms_id);
	if(execute_at_command(sms_read_cmd, "OK", resp_buf, 2000))
	{
		return true;
	}

	return false;
}

/**
 * @brief function to delete an SMS using the SMS id
 * 
 * @param sms_id 
 * @param resp_buf 
 * @return true 
 * @return false 
 */
static bool delete_sms(int16_t sms_id)
{
	char resp_buf[GSM_BUF_SIZE] = { 0 };
	char sms_read_cmd[16] = { 0 };
	sprintf(sms_read_cmd, "AT+CMGD=%d\r", sms_id);
	DBG_INFO("Deleting SMS %d\n", sms_id);
	if(execute_at_command(sms_read_cmd, "OK", resp_buf, 2000))
	{
		return true;
	}

	return false;
}

/**
 * @brief parse the SMS msg string and stores in sms_data
 * 
 * @param msg 
 * @param sms_data 
 * @return true 
 * @return false 
 */
static bool parse_sms_message(char *msg, ql_sms_data_t *sms_data)
{
	char *start = NULL;
	uint16_t i = 0;
	//Msg will be like +CMGR: "REC UNREAD","+919567884626",,"22/01/26,00:32:55+22"Testing by anoopOK

	start = strstr(msg, "+CMGR: \"REC UNREAD\",");
	if(NULL != start)
	{
		start += strlen("+CMGR: \"REC UNREAD\",");

		while((*start != '"') && (*start != '\0')) { start++; }
		start++;
		while((*start != '"') && (*start != '\0'))
		{
			sms_data->sender_number[i++] = *start;
			start++;
		}

		start++;
		while((*start != '"') && (*start != '\0')) { start++; }
		start++;

		i = 0;
		while((*start != '"') && (*start != '\0'))
		{
			sms_data->timestamp[i++] = *start;
			start++;
		}

		start++;
		strcpy(sms_data->msg_payload, start);
		sms_data->msg_payload[strlen(sms_data->msg_payload) - 2] = '\0'; //Removing the OK

		return true;
	}

	return false;
}

/**
 * @brief function to check authenticity of the SMS
 * Check the sender's phone number for authenticity
 * The sender's phone number should be the registered one.
 * 
 * @param msg 
 * @param sms_data 
 * @return true 
 * @return false 
 */
static bool check_sms_authenticity(ql_sms_data_t *sms_data)
{
	if((0 == strcmp(sms_data->sender_number, device_conf.gsm_conf.sms_user1)) ||
	   (0 == strcmp(sms_data->sender_number, device_conf.gsm_conf.sms_user2)))
	{
		return true;
	}

	return false;
}

/**
 * @brief function to send an SMS to a number
 * 
 * @param recepient 
 * @param message 
 * @return true 
 * @return false 
 */
static bool send_sms(char *recepient, char *message)
{
	char resp_buf[GSM_BUF_SIZE] = { 0 };
	char send_command[32] = { 0 };
	uint8_t CTRLZ[] = {0x1a, 0};

	if(execute_at_command("AT+CMGF=1\r", "OK", resp_buf, 2000))
	{
		sprintf(send_command, "AT+CMGS=\"%s\"\r", recepient);
		if(execute_at_command(send_command, ">", resp_buf, 3000))
		{
			write(fd_ql_ec25, message, strlen(message));
			write(fd_ql_ec25, CTRLZ, sizeof(CTRLZ));
			if(recv_responce(resp_buf, "OK", 2000))
			{
				DBG_PRINT("%s\n", "Send SMS Success!");
				return true;
			}
		}
	}

	return false;
}

/**
 * @brief function to handle received SMS command 
 * 
 * @return true 
 * @return false 
 */
static bool handle_sms_command(ql_sms_data_t sms_info, int16_t sms_count)
{
	char dev_status[512] = { 0 };
	char reply_msg[64] = { 0 };
	if(0 == strcasecmp(sms_info.msg_payload, "\"dl status\""))
	{
		get_device_status(dev_status);
		if(!send_sms(sms_info.sender_number, dev_status))
		{
			DBG_ERR("%s\n", "Failed to send ACK SMS back!");
		}
		return true;
	}
	else if(0 == strcasecmp(sms_info.msg_payload, "\"dl reboot\""))
	{
		if(!delete_sms(sms_count))
		{
			DBG_ERR("Failed to delete SMS %d\n", sms_count);
		}
		if(!send_sms(sms_info.sender_number, "Rebooting now!"))
		{
			DBG_ERR("%s\n", "Failed to send ACK SMS back!");
		}
		DBG_PRINT("%s\n", "Rebooting device now...");
		system("reboot");
		sleep(5);
	}
	else if(0 == strcasecmp(sms_info.msg_payload, "\"dl relayon\""))
	{
		int ret = set_relay_status(true);
		memset(reply_msg, 0, sizeof(reply_msg));
		if(1 == ret)
			strcpy(reply_msg, "No need, Relay is already ON");
		else if(-1 == ret)
			strcpy(reply_msg, "Failed to turn ON the relay");
		else
			strcpy(reply_msg, "Relay turned ON");

		if(!send_sms(sms_info.sender_number, reply_msg))
		{
			DBG_ERR("%s\n", "Failed to send ACK SMS back!");
		}
		return true;
	}
	else if(0 == strcasecmp(sms_info.msg_payload, "\"dl relayoff\""))
	{
		int ret = set_relay_status(false);
		memset(reply_msg, 0, sizeof(reply_msg));
		if(1 == ret)
			strcpy(reply_msg, "No need, Relay is already OFF");
		else if(-1 == ret)
			strcpy(reply_msg, "Failed to turn OFF the relay");
		else
			strcpy(reply_msg, "Relay turned OFF");

		if(!send_sms(sms_info.sender_number, reply_msg))
		{
			DBG_ERR("%s\n", "Failed to send ACK SMS back!");
		}
		return true;
	}
	else
	{
		DBG_ERR("%s\n", "SMS received in unknown format");
	}

	return false;
}

/**
 * @brief function to process the pending SMS messages
 * 
 * @param sms_count 
 * @return true 
 * @return false 
 */
static bool process_pending_sms(int16_t sms_count)
{
	char resp_buf[GSM_BUF_SIZE] = { 0 };
	ql_sms_data_t sms_data = { 0 };

	if(execute_at_command("AT+CMGF=1\r", "OK", resp_buf, 2000)) //Set SMS message format as text mode 
	{
		while(sms_count >= 0)
		{
			if(read_sms(sms_count, resp_buf))
			{
				memset(&sms_data, 0, sizeof(sms_data));
				if(parse_sms_message(resp_buf, &sms_data))
				{
					DBG_PRINT("SMS %d\n", sms_count);
					DBG_PRINT("Sender : %s\n", sms_data.sender_number);
					DBG_PRINT("Timestamp : %s\n", sms_data.timestamp);
					DBG_PRINT("Payload : %s\n", sms_data.msg_payload);
					DBG_PRINT("SMS %d\n", sms_count);

					if(check_sms_authenticity(&sms_data))
					{
						DBG_PRINT("Message %d is valid\n", sms_count);
						if(!handle_sms_command(sms_data, sms_count))
						{
							DBG_ERR("%s\n", "Failed to handle SMS message");
						}
					}
				}
				else
				{
					DBG_ERR("%s\n", "Failed to parse SMS message");
				}
			}

			if(!delete_sms(sms_count))
			{
				DBG_ERR("Failed to delete SMS %d\n", sms_count);
			}

			usleep(500000);
			sms_count--;
		}

		return true;
	}

	return false;
}

/**
 * @brief:function to connect with an HTTPS server
 * @param:remote_ip:hostIP, remote_port:port number, url_length:length of URL
 * @retval:boolean
 */
static bool ql_connect_to_http_server(char *remote_ip, uint16_t remote_port)
{
	char http_url[128] = { 0 };
	char http_cmd[128] = { 0 };
	char resp_buf[GSM_BUF_SIZE] = { 0 };

	sprintf(http_url, "http://%s:%d/\r", remote_ip, remote_port);
	sprintf(http_cmd,"AT+QHTTPURL=%d,80\r",strlen(http_url));

	if(execute_at_command(http_cmd,"CONNECT", resp_buf, 2000))
	{
	    if(execute_at_command(http_url, "OK", resp_buf, 3000))
		{
		   return true;
		}
	}

    return false;
}

/**
 * @brief:function to connect with an HTTPS server
 * @param:remote_ip:hostIP, remote_port:port number, url_length:length of URL
 * @retval:boolean
 */
static bool ql_send_data_to_http_server(char *remote_ip, uint16_t remote_port, char *data)
{
	char httppost[128] = { 0 };
	char resp_buf[GSM_BUF_SIZE] = { 0 };

	sprintf(httppost,"AT+QHTTPPOST=%d,60,60\r",strlen(data));

	if(execute_at_command(httppost, "CONNECT", resp_buf, 2000))
	{
		if(0 < write(fd_ql_ec25, (const char *)data, strlen(data)))
		{
			if(recv_responce(resp_buf, "+QHTTPPOST: 0,200", 3000))
			{
				return true;
			}
		}
	}

	return false;
}



static bool open_mqtt_connection(char *broker_url, char *port)
{
	char resp_buf[GSM_BUF_SIZE] = { 0 };
	char cmd[128] = { 0 };

	if((NULL == broker_url) || (NULL == port))
	{
		return false;
	}

	sprintf(cmd, "AT+QMTOPEN=0,\"%s\",%s\r", broker_url, port);

	execute_at_command("AT+QMTCFG=\"recv/mode\",0,0,1\r", "OK", resp_buf, 400);

	if(execute_at_command(cmd, "+QMTOPEN: 0,0", resp_buf, 1000))
	{
		return true;
	}

	return false;
}

static bool connect_mqtt_client(mqtt_server_conf_t conf)
{
	char resp_buf[GSM_BUF_SIZE] = { 0 };
	char cmd[256] = { 0 };

	sprintf(cmd, "AT+QMTCONN=0,\"%s\",\"%s\",\"%s\"\r", conf.mqtt_client_id, conf.mqtt_uname, conf.mqtt_passwd);

	if(execute_at_command(cmd, "+QMTCONN: 0", resp_buf, 1000))
	{
		return true;
	}

	return false;
}

static bool publish_payload(char *topic, char *payload, int qos)
{
	char resp_buf[GSM_BUF_SIZE] = { 0 };
	char cmd[128] = { 0 };

	if((NULL == topic) || (NULL == payload))
	{
		return false;
	}

	sprintf(cmd, "AT+QMTPUBEX=%d,%d,%d,%d,\"%s\",%d\r", 0, qos, qos, 0, topic, strlen(payload));

	if(execute_at_command(cmd, ">", resp_buf, 500))
	{
		if(execute_at_command(payload, "+QMTPUBEX: 0", resp_buf, 1000))
		{
			return true;
		}
	}

	return false;
}

static bool close_mqtt_connection()
{
	char resp_buf[GSM_BUF_SIZE] = { 0 };

	if(execute_at_command("AT+QMTDISC=0\r", "OK", resp_buf, 500))
	{
		return true;
	}

	return false;
}

bool send_data_http(char *data)
{
	DBG_INFO("%s\n", "Sending data to HTTP server...");
	if(ql_connect_to_http_server(device_conf.http_server_conf.ipaddress,
			atoi(device_conf.http_server_conf.port)))
	{
		if(ql_send_data_to_http_server(device_conf.http_server_conf.ipaddress,
				atoi(device_conf.http_server_conf.port), data))
		{
			return true;
		}
	}

	return false;
}

bool send_data_mqtt(char *data)
{
	bool status = false;
	uint8_t i = 3;

	while(i--)
	{
		if(open_mqtt_connection(device_conf.mqtt_server_conf.mqtt_server_url, device_conf.mqtt_server_conf.mqtt_server_port))
		{
			if(connect_mqtt_client(device_conf.mqtt_server_conf))
			{
				if(publish_payload(device_conf.mqtt_server_conf.mqtt_topic, data,
						atoi(device_conf.mqtt_server_conf.mqtt_qos)))
				{
					DBG_PRINT("%s\n", "Message published successfully");
					status = true;
					close_mqtt_connection();
					break;
				}
			}
			close_mqtt_connection();
		}
	}

	return status;
}

bool send_data(char *data_to_send)
{
	uint8_t status = 0;
	if(0 == strcmp(device_conf.http_server_conf.status, "enable"))
	{
		status += send_data_http(data_to_send);
	}
	if(0 == strcmp(device_conf.mqtt_server_conf.mqtt_status, "enable"))
	{
		status += send_data_mqtt(data_to_send);
	}
	return status;
}

void reboot_quectel()
{
	SET_GPIO_VALUE(GSM_RESET_PIN,GPIO_VAL_1);
	sleep(1);
	SET_GPIO_VALUE(GSM_RESET_PIN,GPIO_VAL_0);
	sleep(30);
}

void ql_set_nxt_state(ql_states_t next_state)
{
	ql_info.ql_state = next_state;
	ql_info.ql_state_retry = 0;
}

void check_ql_sm_state()
{
	if(ql_info.ql_state_retry >= QL_SM_STATE_MAX_RETRY)
	{
		ql_info.ql_state = QL_SM_STATE_RESTART_MODULE;
		ql_info.ql_state_retry = 0;
	}
}

void run_ql_statemachine()
{
	check_ql_sm_state();

	switch(ql_info.ql_state)
	{
	case QL_STATE_INIT:
	{
		if(initialize_quectel(device_conf.gsm_conf.apn))
			ql_set_nxt_state(QL_STATE_SYNC_NTP);
		else
			ql_info.ql_state_retry++;

		break;
	}
	case QL_STATE_ATTACH_GPRS:
	{
		if(quectel_attach_to_gprs_service())
			ql_set_nxt_state(QL_STATE_CONNECT_WIRELESS);
		else
			ql_info.ql_state_retry++;

		break;
	}
	case QL_STATE_CONNECT_WIRELESS:
	{
		if(quectel_activate_wireless_connection(device_conf.gsm_conf.apn))
			ql_set_nxt_state(QL_STATE_CHECK_FOR_SMS);
		else
			ql_info.ql_state_retry++;

		break;
	}
	case QL_STATE_ATTACH_PDP:
	{
		if(!pdp_attach_timer_expired() || (quectel_attach_to_pdp()))
			ql_set_nxt_state(QL_STATE_WAIT_FOR_DATA);
		else
			ql_info.ql_state_retry++;

		break;
	}
	case QL_STATE_SYNC_NTP:
	{
		fetch_time_from_qlec25(device_conf.ntp_conf.ntp_server);
		ql_set_nxt_state(QL_STATE_ATTACH_GPRS);
		break;
	}
	case QL_STATE_SYNC_GPS:
	{
		//TODO:-
		break;
	}
	case QL_STATE_CHECK_FOR_SMS:
	{
		ql_info.pending_sms_count = check_for_new_sms();
		if(ql_info.pending_sms_count > 0)
		{
			if(!process_pending_sms(ql_info.pending_sms_count))
			{
				DBG_ERR("%s\n", "Failed to process pending SMS messages");
			}
		}
		ql_set_nxt_state(QL_STATE_ATTACH_PDP);
		break;
	}
	case QL_STATE_WAIT_FOR_DATA:
	{
		if(ql_info.tx_ready)
		{
			ql_set_nxt_state(QL_STATE_SEND_DATA);
			ql_info.tx_ready = false;
		}
		else
		{
			ql_set_nxt_state(QL_STATE_CHECK_FOR_SMS);
		}

		break;
	}
	case QL_STATE_SEND_DATA:
	{
		if(send_data(txBuff))
		{
			data_send_success = true;
			DBG_PRINT("%s\n", "Data sent to server");
		}
		else
		{
			DBG_PRINT("%s\n", "Failed to sent data to server");
		}

		ql_set_nxt_state(QL_STATE_WAIT_FOR_DATA);
		break;
	}
	case QL_SM_STATE_RESTART_MODULE:
	{
		DBG_INFO("%s\n", "Rebooting quectel");
		reboot_quectel();
		ql_set_nxt_state(QL_STATE_INIT);
		break;
	}
	default:
	{
		break;
	}
	}
}

void *gsm_communication_task(void *none)
{
	ql_info.ql_state = QL_STATE_INIT;

	while(1)
	{
		run_ql_statemachine();

		usleep(100000);
	}

	return NULL;
}

bool start_gsm_comm_task(int uart_fd)
{
	fd_ql_ec25 = uart_fd;

	if(0 != access("/tmp/debug", F_OK))
	{
		system("touch /tmp/debug");
		if(0 != strcmp("enable", device_conf.gsm_conf.status))
		{
			LOG("%s\n", "Turning OFF GSM module...");
			SET_GPIO_VALUE(GSM_ENABLE_PIN, GPIO_VAL_1);
			return true;
		}

		//Turn ON GSM module
		LOG("%s\n", "Turning ON GSM module...");
		SET_GPIO_VALUE(GSM_ENABLE_PIN, GPIO_VAL_0);
		sleep(30);	//Initialization time for GSM
	}
	else
	{
		DBG_INFO("%s\n", "Not Turning ON/OFF Quectel module (\"/tmp/debug\" found)");
	}

#ifdef QL_MODE_AT_CMD
	pthread_t gsm_thrtead_id = NULL;

	if(pthread_create(&gsm_thrtead_id, NULL, gsm_communication_task, NULL))
	{
	    perror("ERROR creating thread.");
	    return false;
	}
#endif

	return true;
}

bool send_data_to_server_via_gsm(char *data_to_send)
{
	uint8_t cnt = 0;

	if(NULL != data_to_send)
	{
		memset(txBuff, 0, sizeof(txBuff));
		strncpy(txBuff, data_to_send, sizeof(txBuff));
		txBuff[sizeof(txBuff) - 1] = '\0';
		data_send_success = false;
		ql_info.tx_ready = true;
	}

	/* Wait until data send success with a timeout of 15 seconds */
	while(1)
	{
		if((data_send_success) || (cnt++ > 15))
		{
			break;
		}
		sleep(1);
	}
	return data_send_success;
}

