/*
 * core.h
 *
 *  Created on: 16-Aug-2021
 *      Author: innostech
 */

#ifndef APP_INC_CORE_H_
#define APP_INC_CORE_H_

#include <time.h>
#include "main.h"

/*Configuration*/
#include "../../config/inc/config.h"
#include "../../config/inc/config_parser.h"

/*platform*/
#include "../../platform/onion_omega2/interfaces/inc/UART.h"
#include "../../platform/onion_omega2/interfaces/inc/I2C.h"
#include "../../platform/onion_omega2/interfaces/inc/GPIO.h"

/*Debugger*/
#include "../../platform/onion_omega2/utils/inc/debugger.h"

/*GSM*/
#include "../../network/inc/quectel.h"

/*Server*/
#include "../../server/inc/JSON.h"
#include "../../server/inc/http.h"
#include "../../server/inc/ntp_client.h"

/*Utils*/
#include "../../platform/onion_omega2/utils/inc/utils.h"

/*Datalog*/
#include "../../datalog/inc/datalog.h"

/*Modbus*/
#include "../../modbus/inc/modbus_rw.h"
#include "../../platform/external/mcp3428/inc/mcp3428.h"
#include "../../platform/external/mcp7940/inc/mcp7940.h"

/*RS232*/
#include "../../rs232/inc/rs232.h"

/*cJSON*/
#include "../../platform/onion_omega2/utils/inc/cJSON.h"

/*Timer*/
#include "../../platform/onion_omega2/utils/inc/callback_timer.h"

/**
 * Flag that is being monitored by the watchdog application
 */
#define ALIVE_FLAG_NAME				"/tmp/istd_alive"

/**
 * Enable/Disable LED's
 */
#define ENABLE_FACTORY_RESET_LED	1
#define ENABLE_WIFI_STATUS_LED		0

#define SD_CARD_FOLDER				"/mnt/mmcblk0p1"
#define SD_CARD_CONF_FOLDER			"/mnt/mmcblk0p1/Datalogger/mb_database"

#define RTC_GSM_TIME_SYNC_DIFFERENCE				(60)

typedef struct mb_slaves_data_s
{
	void *value[MAX_PARAM_PER_MB_SLAVE];
}mb_slaves_data_t;

typedef struct analog_ch_data_s
{
	uint16_t ch0_value;
	uint16_t ch1_value;
	uint16_t ch2_value;
	uint16_t ch3_value;
	float f_ch0_value;
	float f_ch1_value;
	float f_ch2_value;
	float f_ch3_value;
	float ch2_current;
}analog_ch_data_t;

typedef struct digital_input_data_s
{
	uint8_t ch0_value;
	uint8_t ch1_value;
}digital_input_data_t;

typedef struct rs232_data_s
{
	uint8_t rs232_data_buff[1048576]; //1MB buffer
}rs232_data_t;

typedef struct datalogger_data_s
{
	analog_ch_data_t analog_ch_data;
	digital_input_data_t digital_input_data;
	mb_slaves_data_t *mb_slave_data[MAX_MB_SLAVE_PER_DEVICE];
	rs232_data_t rs232_data;
}datalogger_data_t;

extern datalogger_data_t datalogger_data;

extern pthread_mutex_t datalogger_data_mutex;

/**
 * For Factory resetting
 */
#define OPENWRT_NETWORK_CONFIG_DIR							"/etc/config/"
#define OPENWRT_WIRELESS_CONFIG_DIR							"/etc/config/"
#define OPENWRT_SYSTEM_CONFIG_DIR							"/etc/config/"

#define DATALOGGER_CONF_ROOT_DIR							"/etc/Datalogger"
#define DATALOGGER_NETWORK_CONFIG_DIR						"/etc/Datalogger/network"

#define OPENWRT_NETWORK_CONFIG_BACKUP_FILE					"/etc/Datalogger/backup/conf/network"
#define OPENWRT_WIRELESS_CONFIG_BACKUP_FILE					"/etc/Datalogger/backup/conf/wireless"
#define OPENWRT_SYSTEM_CONFIG_BACKUP_FILE					"/etc/Datalogger/backup/conf/system"

#define DATALOGGER_LAN_CONFIG_BACKUP_FILE					"/etc/Datalogger/backup/conf/lan.conf"
#define DATALOGGER_WLAN_CONFIG_BACKUP_FILE					"/etc/Datalogger/backup/conf/wlan.conf"
#define DATALOGGER_VERSION_INFO_BACKUP_FILE					"/etc/Datalogger/backup/conf/version_info.json"

bool read_data_from_mb_slaves(device_conf_t *dev_conf, datalogger_data_t *data_out);
bool read_data_from_slave(mb_slave_info_t *mb_slave_info, mb_slaves_data_t *mb_slave_data);
bool initialize_interfaces();
bool sync_time_with_rtc();
bool read_analog_channels();
bool read_digital_inputs();
void wait_for_next_interval();
void wdg_refresh();
bool initialize_external_cmd_handlers();
time_t convert_utc_to_localtime(time_t utc_time);
void system_init();
bool set_time_in_external_rtc(mcp7940_time_t time);
int8_t set_relay_status(bool status);
bool start_sampling_interval_timer();

#endif /* APP_INC_CORE_H_ */
