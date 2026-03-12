/*
 * config_parser.h
 *
 *  Created on: 16-Aug-2021
 *      Author: innostech
 */

#ifndef CONFIG_INC_CONFIG_PARSER_H_
#define CONFIG_INC_CONFIG_PARSER_H_

#include "../../modbus/inc/modbus_rtu.h"
#include <stdbool.h>

#define MAX_MB_SLAVE_PER_DEVICE             (32)

#define MB_CONFIG_FILE_MAX_SIZE				(16384)

#define GSM_LOCAL_CONF_FILE                 "/etc/Datalogger/network/gsm.conf"
#define NTP_LOCAL_CONF_FILE                 "/etc/Datalogger/network/ntp.conf"
#define HTTP_LOCAL_CONF_FILE                "/etc/Datalogger/settings/http.conf"
#define MQTT_LOCAL_CONF_FILE                "/etc/Datalogger/settings/mqtt.conf"
#define DEVICE_LOCAL_CONF_FILE              "/etc/Datalogger/settings/device.conf"
#define PERIPHERAL_CONFIG_FILE			    "/etc/Datalogger/peripheral.json"
#define ANALOG_CONFIG_FILE					"/etc/Datalogger/analog_channel.json"
#define MODBUS_CONFIG_FOLDER				"/etc/Datalogger/mb_devices"
#define MODBUS_DATABASE_FOLDER				"/etc/Datalogger/mb_database"
#define LIST_ENABLED_DEVICES_PATH			"/etc/Datalogger/enabled_dev_list.json"

typedef struct gsm_conf_s
{
	char status[16];
	char apn[48];
	char sms_service_center[32];
	char sms_user1[32];
	char sms_user2[32];
}gsm_conf_t;

typedef struct http_server_conf_s
{
	char status[16];
	char ipaddress[128];
	char port[32];
}http_server_conf_t;

typedef struct mqtt_server_conf_s
{
	char mqtts[16];
	char mqtt_status[16];
	char mqtt_server_url[128];
	char mqtt_server_port[16];
	char mqtt_client_id[64];
	char mqtt_uname[64];
	char mqtt_passwd[64];
	char mqtt_topic[128];
	char mqtt_qos[16];
}mqtt_server_conf_t;

typedef struct analog_conf_s
{
	char status_ch0[16];
#ifdef EN_ANALOG_OFFSET_SCALE
	char scale_ch0[16];
	char offset_ch0[16];
#endif
	char status_ch1[16];
#ifdef EN_ANALOG_OFFSET_SCALE
	char scale_ch1[16];
	char offset_ch1[16];
#endif
	char status_ch2[16]; //4-20mA
}analog_conf_t;

typedef struct peripheral_conf_s
{
	char usb_status[16];
	char usb_port[16];
	char relay_status[16];
	char dig_ch0_status[16];
	char dig_ch1_status[16];
	char rs232_baudrate[16];
}peripheral_conf_t;

typedef struct ntp_conf_s
{
	char ntp_server[64];
	char timezone[64];
}ntp_conf_t;

typedef struct device_settings_s
{
	char device_id[64];
	uint16_t sampling_interval;
}device_settings_t;

typedef struct device_conf_s
{
	gsm_conf_t gsm_conf;
	http_server_conf_t http_server_conf;
	mqtt_server_conf_t mqtt_server_conf;
	peripheral_conf_t peripheral_conf;
	analog_conf_t analog_conf;
	ntp_conf_t ntp_conf;
	device_settings_t device_settings;
	mb_slave_info_t *mb_slave_info[MAX_MB_SLAVE_PER_DEVICE];
}__attribute__((__packed__)) device_conf_t;

extern device_conf_t device_conf;

bool read_device_configuration(device_conf_t *device_conf);
void print_device_configuration(device_conf_t *device_conf);

#endif /* CONFIG_INC_CONFIG_PARSER_H_ */
