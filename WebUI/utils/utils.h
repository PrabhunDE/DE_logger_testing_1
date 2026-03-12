/*
 * utils.h
 *
 *  Created on: 20-Jun-2021
 *      Author: anoop
 */

#ifndef UTILS_UTILS_H_
#define UTILS_UTILS_H_

#include <stdio.h>
#include <stdint.h>
#include <stdint.h>

#define MAXLEN 						16384
#define EXTRA						5
#define CREDEN_LEN 					32
/* 4 for field name "data", 1 for "=" */
#define MAXINPUT 					(MAXLEN + EXTRA + 2)

#define MB_DEVICE_INFO_FILE_PATH					"/etc/Datalogger/mb_devices"
#define MB_DEVICE_DATABASE_PATH						"/etc/Datalogger/mb_database"
#define ANALOG_CHANNEL_CFG_PATH						"/etc/Datalogger/analog_channel.json"
#define PERIPHERAL_CFG_PATH							"/etc/Datalogger/peripheral.json"
#define LIST_ENABLED_DEVICES_PATH					"/etc/Datalogger/enabled_dev_list.json"
#define MB_RESPONSE_FILE_PATH			    		"/etc/Datalogger/mb_response.json"
#define MB_USER_CONFIG_DEVICE_LIST					"/etc/Datalogger/mb_user_config.json"
#define WIFI_SCANNED_LIST			        		"/tmp/wifi_list.json"
#define MB_RW_ENABLE_FILE							"/tmp/mb_rw_enable"

/*Network configuration*/
#define LAN_SYSTEM_CONF_FILE 					    "/etc/config/network"
#define WLAN_SYSTEM_CONF_FILE					    "/etc/config/wireless"
#define NTP_SYSTEM_CONF_FILE			    		"/etc/config/system"
#define	CONF_ROOT_DIR			        			"/etc/Datalogger/"
#define	NETWORK_CONF_ROOT_DIR			        	"/etc/Datalogger/network"
#define LAN_LOCAL_CONF_FILE                         "/etc/Datalogger/network/lan.conf"
#define WLAN_LOCAL_CONF_FILE                        "/etc/Datalogger/network/wlan.conf"
#define GSM_LOCAL_CONF_FILE                         "/etc/Datalogger/network/gsm.conf"
#define NTP_LOCAL_CONF_FILE                         "/etc/Datalogger/network/ntp.conf"
#define	SETTINGS_CONF_ROOT_DIR			        	"/etc/Datalogger/settings"
#define HTTP_LOCAL_CONF_FILE                        "/etc/Datalogger/settings/http.conf"
#define MQTT_LOCAL_CONF_FILE                        "/etc/Datalogger/settings/mqtt.conf"
#define DEVICE_LOCAL_CONF_FILE                      "/etc/Datalogger/settings/device.conf"

#define	MAX_REG_COUNT				(64)

#define MB_RW_SHARED_MEMORY_KEY		(0x123)
#define MB_RW_TIMEOUT				(30)

#define MB_CONFIG_FILE_SIZE_MAX			(16384)

typedef enum conf_type_e
{
    LAN_CONF = 0,
    WLAN_CONF,
    GSM_CONF,
    NTP_CONF,
	HTTP_CONF,
	MQTT_CONF,
	DEVICE_CONF
}conf_type_t;

typedef enum mb_reg_conf_mode_s
{
	REG_CONF_FROM_DB = 0,
	REG_CONF_FROM_CGI
}mb_reg_conf_mode_t;

typedef enum form_action_type_e
{
	FORM_ACTION_UNKNOWN = 0,
	FORM_ACTION_LOGIN,
	FORM_ACTION_MODBUS_DEV_NEW,
	FORM_ACTION_MODBUS_DEV_VIEW,
	FORM_ACTION_MODBUS_DEV_EDIT,
	FORM_ACTION_MODBUS_DEV_DELETE,
	FORM_ACTION_MODBUS_DEV_REFRESH,
	FORM_ACTION_MODBUS_DEV_SWAP_STATUS,
	FORM_ACTION_MODBUS_DEV_UPDATE,
	FORM_ACTION_MODBUS_RW_RESP,
	FORM_ACTION_MODBUS_USER_CONFIG,
	FORM_ACTION_LAN_UPDATE,
	FORM_ACTION_WLAN_UPDATE,
	FORM_ACTION_GSM_UPDATE,
	FORM_ACTION_NTP_UPDATE,
	FORM_ACTION_HTTP_UPDATE,
	FORM_ACTION_MQTT_UPDATE,
	FORM_ACTION_DEV_SETTINGS_UPDATE,
	FORM_ACTION_WIFI_SCAN_OPEN,
	FORM_ACTION_WIFI_SCAN_CLOSE,
	FORM_ACTION_WIFI_SCAN_SELECT,
	FORM_ACTION_ANALOG_UPDATE_0_10_V,
	FORM_ACTION_ANALOG_UPDATE_4_20_mA,
	FORM_ACTION_PERIPHERAL_UPDATE_RELAY,
	FORM_ACTION_PERIPHERAL_UPDATE_USB,
	FORM_ACTION_PERIPHERAL_UPDATE_DIGITAL,
	FORM_ACTION_PERIPHERAL_UPDATE_RS232,
	FORM_ACTION_REBOOT
}form_action_type_t;

typedef enum modbus_bus_e
{
	RTU_RS232 = 0,
	RTU_RS485,
	TCP
}modbus_bus_t;

typedef struct dev_conf_s
{
	char wifi_stat[16];
	char eth_mode[16];
	char ip_eth[16];
	char netmask_eth[16];
	char gateway_eth[16];
	char dns_eth[16];
	char ip_wifi[16];
	char netmask_wifi[16];
	char gateway_wifi[16];
	char dns_wifi[16];
	char wifi_mode[16];
	char WiFi_SSID[32];
	char wifi_pass[32];
	char wifi_security[16];
	char ntp_server[32];
	char timezone[64];
	char tz_utc_offset[64];
	char gsm_stat[16];
	char gsm_apn[16];
	char sms_service_center[32];
	char sms_user1[32];
	char sms_user2[32];
	char http_status[16];
	char http_server_IP[16];
	char http_server_Port[16];
	char mqtt_status[16];
	char mqtt_url[128];
	char mqtt_port[16];
	char mqtt_client_id[64];
	char mqtt_username[64];
	char mqtt_passwd[64];
	char mqtt_topic[128];
	char mqtt_qos[16];
	char interval[16];
	char device_id[32];
}dev_conf_t;

typedef struct mb_device_comm_info_s
{
	char device_id[64];
	char slave_id[16];
	char poll_interval[16];
	char baudrate[16];
	char parity[16];
	char db_file_name[256];
	uint8_t start_bit;
	uint8_t stop_bit;
	modbus_bus_t modbus_bus;
}mb_device_comm_info_t;

typedef struct mb_device_param_info_s
{
	char param_name[128];
	char function_code[16];
	uint32_t starting_address;
	char data_type[32];
}mb_device_param_info_t;

typedef struct mb_device_info_s
{
	mb_device_comm_info_t communication_info;
	mb_device_param_info_t *parameter_info[100];
}mb_device_info_t;

typedef struct analog_channel_s
{
	char status[16];
	char scale[16];
	char offset[16];
	int calib_low_limit;
	int calib_high_limit;
}analog_channel_t;

typedef struct analog_channel_config_s
{
	analog_channel_t ch0;
	analog_channel_t ch1;
	analog_channel_t ch2;
}analog_channel_config_t;

typedef struct wifi_ap_info_s
{
	char ssid[64];
	char sig_strength[16];
	char rssi[16];
	char encryption[16];
}wifi_ap_info_t;

typedef struct modbus_rw_shm_s
{
	uint8_t tx_ready;
	uint8_t rx_ready;
	uint8_t data_bit;
	uint8_t stop_bit;
	uint8_t parity;
	uint8_t slave_id;
	uint8_t function_code;
	uint8_t length;
	uint8_t data_type; //0 for int, 1 for float
	uint8_t resp_len;
	uint32_t start_address;
	uint16_t baudrate;
	uint16_t value[4];
	uint16_t resp_buff[32];
}__attribute__((__packed__)) modbus_rw_shm_t;

void replace(char * o_string, char * s_string, char * r_string);
void unencode(char *src, char *last, char *dest);
void add_html_nbsp(int count);
void load_device_details(char *data, uint8_t mode);
void debug_log(char *data);
void read_analog_config(analog_channel_config_t *config);

#endif /* UTILS_UTILS_H_ */
