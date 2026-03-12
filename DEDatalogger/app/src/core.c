/*
 * core.c
 *
 *  Created on: 16-Aug-2021
 *      Author: innostech
 */

#include <pthread.h>
#include <time.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/time.h>
#include "../inc/core.h"

datalogger_data_t datalogger_data = { 0 };

/*Static varibales used by both main thread and led_handler thread*/
#if ENABLE_FACTORY_RESET_LED
static bool factory_reset_runnning_flag = false;
#endif
#if ENABLE_WIFI_STATUS_LED
static bool wifi_connected_flag = false;
#endif

static pthread_t led_handler_id = NULL;
static pthread_t wifi_monitor_tid = NULL;
pthread_mutex_t led_handler_mutex;

/**
 * @brief Mutex lock for the global datalogger_data_t structures
 * Used in read_mb_data_from_slaves
 * Used in build_json
 * Used in save_data_to_sd_card
 */
pthread_mutex_t datalogger_data_mutex;

/**
 * @brief reset the datalogger device to factory configuration
 * Function will reboot the device after resetting to factory
 * @param void
 * @retval void
 */
void reset_to_factory(void)
{
	DBG_PRINT("\n\n%s\n", "Resetting Datalogger to factory configuration...");

	DBG_PRINT("%s\n", "Restoring network configurations...");
	copy_file(OPENWRT_NETWORK_CONFIG_BACKUP_FILE, OPENWRT_NETWORK_CONFIG_DIR);
	copy_file(OPENWRT_WIRELESS_CONFIG_BACKUP_FILE, OPENWRT_WIRELESS_CONFIG_DIR);
	copy_file(OPENWRT_SYSTEM_CONFIG_BACKUP_FILE, OPENWRT_SYSTEM_CONFIG_DIR);

	DBG_PRINT("%s\n", "Deleting Datalogger configurations...");
	delete_file("/etc/Datalogger/*.conf");
	delete_file("/etc/Datalogger/*.json");
	delete_file("/etc/Datalogger/mb_devices/*.json");
	delete_file("/etc/Datalogger/network/*.conf");
	delete_file("/etc/Datalogger/settings/*.conf");

	DBG_PRINT("%s\n", "Restoring device configurations...");
	copy_file(DATALOGGER_LAN_CONFIG_BACKUP_FILE, DATALOGGER_NETWORK_CONFIG_DIR);
	copy_file(DATALOGGER_WLAN_CONFIG_BACKUP_FILE, DATALOGGER_NETWORK_CONFIG_DIR);
	copy_file(DATALOGGER_VERSION_INFO_BACKUP_FILE, DATALOGGER_CONF_ROOT_DIR);

	DBG_PRINT("%s\n", "Rebooting system...");
	reboot();
}

/**
 * @brief Function to poll the file based watchdog
 * @param void
 * @retval void
 */
void wdg_refresh(void)
{
	FILE *fp = NULL;
	fp = fopen(ALIVE_FLAG_NAME, "w");
	if(NULL != fp)
	{
		fclose(fp);
	}
}

/**
 * @brief function to check whether a factory reset is running or not
 * 
 * @return true 
 * @return false 
 */
bool is_factory_reset_running(void)
{
	bool status = false;
#if ENABLE_FACTORY_RESET_LED
	pthread_mutex_lock(&led_handler_mutex);
	status = factory_reset_runnning_flag;
	pthread_mutex_unlock(&led_handler_mutex);
#endif
	return status;
}

/**
 * @brief funtion to check whether wifi is connected or not
 * 
 * @return true 
 * @return false 
 */
bool is_wifi_connected()
{
	bool status = false;
#if ENABLE_WIFI_STATUS_LED
	pthread_mutex_lock(&led_handler_mutex);
	status = wifi_connected_flag;
	pthread_mutex_unlock(&led_handler_mutex);
#endif
	return status;
}

/**
 * @brief function to blink LED during wifi events
 * @return void 
 * @return void 
 */
void blink_wifi_sequence(void)
{
	static time_t last_blink_time = 0;
	time_t current_time = time(NULL);
	if(5 < (current_time - last_blink_time))
	{
		SET_GPIO_VALUE(WIFI_STATUS_LED, GPIO_VAL_0);
		usleep(200000);
		SET_GPIO_VALUE(WIFI_STATUS_LED, GPIO_VAL_1);
		usleep(200000);
		SET_GPIO_VALUE(WIFI_STATUS_LED, GPIO_VAL_0);
		usleep(200000);
		SET_GPIO_VALUE(WIFI_STATUS_LED, GPIO_VAL_1);
		usleep(200000);
		last_blink_time = current_time;
	}
}

/**
 * @brief handle the system LEDs based on events
 * 
 * @param none 
 * @return void* 
 */
void *led_handler(void *none)
{
	while(1)
	{
#if ENABLE_FACTORY_RESET_LED
		if(is_factory_reset_running())
		{
			SET_GPIO_VALUE(HEALTH_STATUS_LED, GPIO_VAL_1);
			usleep(200000);
			SET_GPIO_VALUE(HEALTH_STATUS_LED, GPIO_VAL_0);
			usleep(200000);
		}
		else if(is_wifi_connected())
#else
		if(is_wifi_connected())
#endif
		{
			blink_wifi_sequence();
		}
		else
		{
#if ENABLE_WIFI_STATUS_LED
			SET_GPIO_VALUE(WIFI_STATUS_LED, GPIO_VAL_1);
#endif
			usleep(10000);
		}
	}
	return NULL;
}

/**
 * @brief function to monitor the status of wifi connection
 * 
 * @param args 
 * @return void* 
 */
void *wifi_status_monitor(void *args)
{
#if ENABLE_WIFI_STATUS_LED
	FILE *fp = NULL;
	char wifi_status[16] = { 0 };
	/**
	 * Using the command [ubus call network.interface.wan1 status | jsonfilter -e '$.up']
	 */
	while(1)
	{
		fp = popen("ubus call network.interface.wan1 status | jsonfilter -e '$.up'", "r");
		fscanf(fp, "%s", wifi_status);
		pclose(fp);
		pthread_mutex_lock(&led_handler_mutex);
		if(0 == strcmp(wifi_status, "true"))
		{
			wifi_connected_flag = true;
		}
		else
		{
			wifi_connected_flag = false;
		}
		pthread_mutex_unlock(&led_handler_mutex);
		sleep(10);
	}
#endif
	return NULL;
}

/**
 * @brief function to invoke factory reset based on factory reset button events
 * 
 * @param args 
 * @return void* 
 */
void *factory_reset_handler(void *args)
{
	time_t start_time = 0;
	time_t stop_time = 0;
	while(1)
	{
		time(&start_time);
		while(0 == gpio_get_level(FACTORY_RESET_PIN))
		{
			time(&stop_time);
			if(((stop_time - start_time) >= 3))
			{
				factory_reset_runnning_flag = true;
				reset_to_factory();
			}
			usleep(1000);
		}
	 	usleep(100000);
	}
	return NULL;
}

bool start_factory_reset_handler(void)
{
	pthread_t factory_reset_handler_id = NULL;

	if(pthread_create(&factory_reset_handler_id, NULL, factory_reset_handler, NULL))
	{
	    perror("ERROR creating thread.");
	    return false;
	}

	return true;
}

bool start_led_handler()
{
	
#if ENABLE_WIFI_STATUS_LED
	EXPORT_GPIO(WIFI_STATUS_LED);
	SET_GPIO_DIR(WIFI_STATUS_LED, GPIO_DIRECTION_OUT);
	SET_GPIO_VALUE(WIFI_STATUS_LED, GPIO_VAL_1);//Keep LED off
#endif

    if (0 != pthread_mutex_init(&led_handler_mutex, NULL))
	{
        DBG_ERR("%s\n", "led_handler_mutex init failed!");
        return false;
    }

	if(pthread_create(&led_handler_id, NULL, led_handler, NULL))
	{
	    perror("ERROR creating thread for led_handler");
	    return false;
	}

	/*Creating thread to monitor the Wi-Fi status to control the Wi-Fi LED*/
	if(pthread_create(&wifi_monitor_tid, NULL, wifi_status_monitor, NULL))
	{
	    perror("ERROR creating thread for wifi_status_monitor");
	    return false;
	}

	return true;
}

/**
 * @brief Set the relay status object
 * 
 * @param status 
 * @return int8_t 0 if success, -1 if failed, 1 if status remains the same
 */
int8_t set_relay_status(bool status)
{
	FILE *fp = NULL;
	char *jsonData = NULL;
	cJSON *peripheral_info = NULL;
	cJSON *ch0_info = NULL;
	cJSON *ch1_info = NULL;
	cJSON *ch2_info = NULL;
	cJSON *ch3_info = NULL;
	peripheral_conf_t newconf = { 0 };

	DBG_INFO("%s%d\n", "Setting relay status to ", status);
	if(status)
	{
		/*Check whther relay is already disabled*/
		if(0 == strcmp(device_conf.peripheral_conf.relay_status, "disable"))
		{
			SET_GPIO_VALUE(RELAY_ENABLE_PIN, "1");
			strcpy(device_conf.peripheral_conf.relay_status, "enable");
		}
		else
		{
			/*returning 1 if relay status is same (No need to update)*/
			return 1;
		}
	}
	else
	{
		if(0 == strcmp(device_conf.peripheral_conf.relay_status, "enable"))
		{
			SET_GPIO_VALUE(RELAY_ENABLE_PIN, "0");
			strcpy(device_conf.peripheral_conf.relay_status, "disable");
		}
		else
		{
			return 1;
		}
	}

	memcpy(&newconf, &(device_conf.peripheral_conf), sizeof(peripheral_conf_t));

	fp = fopen(PERIPHERAL_CONFIG_FILE, "w");
	if(NULL != fp)
	{
	    peripheral_info = cJSON_CreateObject();
		if(NULL != peripheral_info)
		{
			cJSON_AddItemToObject(peripheral_info, "relay", ch0_info = cJSON_CreateObject());
			cJSON_AddStringToObject(ch0_info, "status", newconf.relay_status);
			cJSON_AddItemToObject(peripheral_info, "usb", ch1_info = cJSON_CreateObject());
			cJSON_AddStringToObject(ch1_info, "status", newconf.usb_status);
			cJSON_AddStringToObject(ch1_info, "port", newconf.usb_port);
			cJSON_AddItemToObject(peripheral_info, "digital_ch0", ch2_info = cJSON_CreateObject());
			cJSON_AddStringToObject(ch2_info, "status", newconf.dig_ch0_status);
			cJSON_AddItemToObject(peripheral_info, "digital_ch1", ch3_info = cJSON_CreateObject());
			cJSON_AddStringToObject(ch3_info, "status", newconf.dig_ch1_status);
			jsonData = cJSON_Print(peripheral_info);
			fprintf(fp, "%s", jsonData);
			cJSON_Delete(peripheral_info);
		}
	    fclose(fp);
		return 0;
	}

	return -1;
}

/**
 * @brief Function to initialize the following interfaces,
 * I2C, UART, GPIO, RTC and GSM module
 * Also initializes the threads that handles LED and Factory reset
 * 
 * @return true 
 * @return false 
 */
bool initialize_interfaces()
{
#ifdef I2C_DEV_ENABLE
	if(!open_i2c_dev(I2C_DEV_NAME))
	{
		DBG_ERR("Failed to open device -> %s\n", I2C_DEV_NAME);
	}
#endif

#ifdef UART1_DEV_ENABLE
	if(!uart_open_port(UART1_DEV_NAME, &fd_uart1, UART1_BAUD_RATE, UART1_MODE))
	{
		DBG_ERR("Failed to open device -> %s\n", UART1_DEV_NAME);
	}
#endif

#ifdef UART2_DEV_ENABLE
	if(0 == strcmp(device_conf.peripheral_conf.rs232_baudrate, "115200"))
	{
		DBG_INFO("%s\n", "Opening RS232 UART at 115200 Baudrate");
		if(!uart_open_port(UART2_DEV_NAME, &fd_uart2, B115200 , UART2_MODE))
		{
			DBG_ERR("Failed to open device -> %s\n", UART2_DEV_NAME);
		}
	}
	else
	{
		DBG_INFO("%s\n", "Opening RS232 UART at 9600 Baudrate");
		if(!uart_open_port(UART2_DEV_NAME, &fd_uart2, B9600 , UART2_MODE))
		{
			DBG_ERR("Failed to open device -> %s\n", UART2_DEV_NAME);
		}
	}
#endif

#ifdef USB2_DEV_ENABLE
	if(!uart_open_port(USB2_DEV_NAME, &fd_usb2, USB2_BAUD_RATE , USB2_MODE))
	{
		DBG_ERR("Failed to open device -> %s\n", USB2_DEV_NAME);
	}
#endif

	/*Configure GPIOs*/

	//Digital Input
	EXPORT_GPIO(DIG_CH0_INPUT);
	SET_GPIO_DIR(DIG_CH0_INPUT, GPIO_DIRECTION_IN);

	EXPORT_GPIO(DIG_CH1_INPUT);
	SET_GPIO_DIR(DIG_CH1_INPUT, GPIO_DIRECTION_IN);

	if(0 != access("/tmp/debug", F_OK))
	{
		//GSM Reset
		EXPORT_GPIO(GSM_RESET_PIN);
		SET_GPIO_DIR(GSM_RESET_PIN, GPIO_DIRECTION_OUT);

		//GSM Enable
		EXPORT_GPIO(GSM_ENABLE_PIN);
		SET_GPIO_DIR(GSM_ENABLE_PIN, GPIO_DIRECTION_OUT);
		SET_GPIO_VALUE(GSM_ENABLE_PIN, GPIO_VAL_1);
	}

	//USB Enable
	EXPORT_GPIO(USB_ENABLE_PIN);
	SET_GPIO_DIR(USB_ENABLE_PIN, GPIO_DIRECTION_OUT);

	EXPORT_GPIO(USB_PORT_SELECT_PIN);
	SET_GPIO_DIR(USB_PORT_SELECT_PIN, GPIO_DIRECTION_OUT);

	/**
	 * LED Indications
	 */
	EXPORT_GPIO(HEALTH_STATUS_LED);
	SET_GPIO_DIR(HEALTH_STATUS_LED, GPIO_DIRECTION_OUT);
	SET_GPIO_VALUE(HEALTH_STATUS_LED, GPIO_VAL_1);

	EXPORT_GPIO(DIGITAL_CH_LED);
	SET_GPIO_DIR(DIGITAL_CH_LED, GPIO_DIRECTION_OUT);
	if((0 == strcmp("enable", device_conf.peripheral_conf.dig_ch0_status)) ||
	   (0 == strcmp("enable", device_conf.peripheral_conf.dig_ch0_status)))
	{
		SET_GPIO_VALUE(DIGITAL_CH_LED, GPIO_VAL_1);
	}
	else
	{
		SET_GPIO_VALUE(DIGITAL_CH_LED, GPIO_VAL_0);
	}

	EXPORT_GPIO(RELAY_ENABLE_PIN);
	SET_GPIO_DIR(RELAY_ENABLE_PIN, GPIO_DIRECTION_OUT);
	if(0 == strcmp("enable", device_conf.peripheral_conf.relay_status))
	{
		SET_GPIO_VALUE(RELAY_ENABLE_PIN, GPIO_VAL_1);
	}
	else
	{
		SET_GPIO_VALUE(RELAY_ENABLE_PIN, GPIO_VAL_0);
	}

	EXPORT_GPIO(ANALOG_CH_LED);
	SET_GPIO_DIR(ANALOG_CH_LED, GPIO_DIRECTION_OUT);
	if((0 == strcmp("enable", device_conf.analog_conf.status_ch0)) ||
	   (0 == strcmp("enable", device_conf.analog_conf.status_ch1)) ||
	   (0 == strcmp("enable", device_conf.analog_conf.status_ch2)))
	{
		SET_GPIO_VALUE(ANALOG_CH_LED, GPIO_VAL_1);
	}
	else
	{
		SET_GPIO_VALUE(ANALOG_CH_LED, GPIO_VAL_0);
	}

	EXPORT_GPIO(USB_STATUS_LED);
	SET_GPIO_DIR(USB_STATUS_LED, GPIO_DIRECTION_OUT);

	EXPORT_GPIO(GSM_RESET_LED);
	SET_GPIO_DIR(GSM_RESET_LED, GPIO_DIRECTION_OUT);


	//Factory Reset
	EXPORT_GPIO(FACTORY_RESET_PIN);
	SET_GPIO_DIR(FACTORY_RESET_PIN, GPIO_DIRECTION_IN);

	//Modbus RTU Mux
	EXPORT_GPIO(MODBUS_RTU_MUX_PIN);
	SET_GPIO_DIR(MODBUS_RTU_MUX_PIN, GPIO_DIRECTION_OUT);
	SET_GPIO_VALUE(MODBUS_RTU_MUX_PIN, GPIO_VAL_1);

	if(!start_factory_reset_handler())
	{
		DBG_ERR("%s\n", "Failed to initiate factory reset handler");
	}

	if(!start_led_handler())
	{
		DBG_ERR("%s\n", "Failed to initiate LED handler");
	}

	return true;
}

/**
 * @brief Function to read the analog channels
 * 
 * @return true 
 * @return false 
 */
bool read_analog_channels()
{
	bool status = true;

	/**
	 * Mapping voltage according to voltage divider
	 * 0mV - 0v
	 * 1780mv - 10V
	 *
	 * NewValue = (((OldValue - OldMin) * (NewMax - NewMin)) / (OldMax - OldMin)) + NewMin
	 */

	if(0 == strcmp(device_conf.analog_conf.status_ch0, "enable"))
	{
		status = read_mcp_3428(0, &(datalogger_data.analog_ch_data.ch0_value));
		if(status)
		{
			datalogger_data.analog_ch_data.f_ch0_value = (float)((datalogger_data.analog_ch_data.ch0_value) * 10.0) / 1780.0;
			DBG_PRINT("Analog CH0 Voltage -> %f V\n", datalogger_data.analog_ch_data.f_ch0_value);
		}
	}

	if(0 == strcmp(device_conf.analog_conf.status_ch1, "enable"))
	{
		status = read_mcp_3428(1, &(datalogger_data.analog_ch_data.ch1_value));
		if(status)
		{
			datalogger_data.analog_ch_data.f_ch1_value = (float)((datalogger_data.analog_ch_data.ch1_value) * 10.0) / 1780.0;
			DBG_PRINT("Analog CH1 Voltage -> %f V\n", datalogger_data.analog_ch_data.f_ch1_value);
		}
	}

	if(0 == strcmp(device_conf.analog_conf.status_ch2, "enable"))
	{
		status = read_mcp_3428(2, &(datalogger_data.analog_ch_data.ch2_value));
		if(status)
		{
			DBG_PRINT("Analog CH2 Voltage -> %d mV\n", datalogger_data.analog_ch_data.ch2_value);

			/**
			 * Mapping voltage to current
			 * 180mV - 4mA
			 * 620mV - 20mA
			 *
			 * NewValue = (((Value - OldMin) * (NewMax - NewMin)) / (OldMax - OldMin)) + NewMin
			 */
			// 108:540 -> 4:20
			//NewValue = (((Value - 108) * 16) / 432) + 4
			 // = ((value - 108) /27)) + 4
			if(datalogger_data.analog_ch_data.ch2_value < 108)
			{
				datalogger_data.analog_ch_data.ch2_current = 0;
			}
			else if(datalogger_data.analog_ch_data.ch2_value > 540)
			{
				datalogger_data.analog_ch_data.ch2_current = 20;
			}
			else
			{
				datalogger_data.analog_ch_data.ch2_current = ((datalogger_data.analog_ch_data.ch2_value - 108.0) / 27.0) + 4.0;
			}

			DBG_PRINT("Analog CH2 Value -> %d mA\n", datalogger_data.analog_ch_data.ch2_value);
			DBG_PRINT("Analog CH2 Current -> %f mA\n", datalogger_data.analog_ch_data.ch2_current);
			sleep(2);

		}
	}

#if ENABLE_TEMPERATURE
	if(read_mcp_3428(3, &(datalogger_data.analog_ch_data.ch3_value)))
	{
		DBG_PRINT("Analog CH3 Voltage -> %d mV\n", datalogger_data.analog_ch_data.ch3_value);
		DBG_PRINT("Temperature -> %0.2f\n", (float)(datalogger_data.analog_ch_data.ch3_value - 500) / 10);
	}
#endif

	return status;
}

/**
 * @brief Function to read the status of digital channels
 * 
 * @return true 
 * @return false 
 */
bool read_digital_inputs()
{
	FILE *fp_ch0 = NULL;
	FILE *fp_ch1 = NULL;
	int status;

	fp_ch0 = fopen("/sys/class/gpio/gpio15/value","r");

	if(NULL != fp_ch0)
	{
		fscanf(fp_ch0,"%d",&status);
		datalogger_data.digital_input_data.ch0_value = (status) ? 1 : 0;
		DBG_PRINT("Digital CH0 Status -> %d\n", status);
	}

	fp_ch1 = fopen("/sys/class/gpio/gpio16/value","r");

	if(NULL != fp_ch1)
	{
		fscanf(fp_ch1,"%d",&status);
		datalogger_data.digital_input_data.ch1_value = (status) ? 1 : 0;
		DBG_PRINT("Digital CH1 Status -> %d\n", status);
	}

	return true;
}

bool set_time_in_external_rtc(mcp7940_time_t new_time)
{
	mcp7940_time_t current_time = { 0 };

	DBG_INFO("%s\n", "Setting time in external RTC (MCP7940)");
	if(-1 != get_mcp7940_time(&current_time))
	{
		if(difftime_mcp7940(current_time, new_time) > RTC_GSM_TIME_SYNC_DIFFERENCE)
		{
			DBG_PRINT("Setting MCP7940 time time with \"%d-%d-%d %d:%d:%d\"\n", new_time.year, new_time.month, new_time.day,
																				new_time.hour, new_time.min, new_time.sec);
			set_mcp7940_time(&new_time);
			return true;
		}
		else
		{
			DBG_INFO("%s\n", "Skipping RTC Time update");
			DBG_INFO("Time difference between newtime and RTC time is less than %d seconds\n\n", RTC_GSM_TIME_SYNC_DIFFERENCE);
			return true;
		}
	}

	return false;
}

bool sync_time_with_rtc()
{
	mcp7940_time_t time = { 0 };
	char cmd[256] = { 0 };
	DBG_INFO("%s\n", "Syncing time from MCP7940");
	if(-1 != get_mcp7940_time(&time))
	{
		sprintf(cmd, "date --set \"%d-%d-%d %d:%d:%d\"", time.year, time.month, time.day,
				time.hour, time.min, time.sec);

		DBG_PRINT("%s\n", cmd);

		system(cmd);
		return true;
	}

	return false;
}

bool allocate_memory_for_mb_slaves(device_conf_t *dev_conf, datalogger_data_t *data_out)
{
	uint8_t i = 0;
	uint8_t j = 0;
	while(i < MAX_MB_SLAVE_PER_DEVICE)
	{
		if(NULL != dev_conf->mb_slave_info[i])
		{
			data_out->mb_slave_data[i] = (mb_slaves_data_t*)calloc(1, sizeof(mb_slaves_data_t));
			if(NULL != data_out->mb_slave_data[i])
			{
				j = 0;
				while((j < MAX_PARAM_PER_MB_SLAVE) && (NULL != dev_conf->mb_slave_info[i]->reg_info[j]))
				{
					if(INT16 == dev_conf->mb_slave_info[i]->reg_info[j]->datatype)
					{
						data_out->mb_slave_data[i]->value[j] = calloc(1, sizeof(int16_t));
					}
					else if(UINT16 == dev_conf->mb_slave_info[i]->reg_info[j]->datatype)
					{
						data_out->mb_slave_data[i]->value[j] = calloc(1, sizeof(uint16_t));
					}
					else if(INT32 == dev_conf->mb_slave_info[i]->reg_info[j]->datatype)
					{
						data_out->mb_slave_data[i]->value[j] = calloc(1, sizeof(int32_t));
					}
					else if(INT64 == dev_conf->mb_slave_info[i]->reg_info[j]->datatype)
					{
						data_out->mb_slave_data[i]->value[j] = calloc(1, sizeof(int64_t));
					}
					else if(FLOAT32 == dev_conf->mb_slave_info[i]->reg_info[j]->datatype)
					{
						data_out->mb_slave_data[i]->value[j] = calloc(1, sizeof(float));
					}
					else if(FLOAT64 == dev_conf->mb_slave_info[i]->reg_info[j]->datatype)
					{
						data_out->mb_slave_data[i]->value[j] = calloc(1, sizeof(double));
					}
					j++;
				}
			}
		}
		i++;
	}
	return true;
}

bool initialize_mutex_for_datalogger_data(void)
{
    if(0 != pthread_mutex_init(&datalogger_data_mutex, NULL))
	{
        DBG_ERR("%s\n", "datalogger_data_mutex init failed!");
        return false;
    }
	return true;
}

/**
 * @brief Function to read data from the registers of configured devices
 * 
 * @param dev_conf 
 * @param data_out 
 * @return true 
 * @return false 
 */
bool read_data_from_mb_slaves(device_conf_t *dev_conf, datalogger_data_t *data_out)
{
	uint8_t i = 0;
	static bool is_mem_allocated_for_slaves = false;
	static bool is_mutex_initialized = false;
	if(!is_mem_allocated_for_slaves)
	{
		allocate_memory_for_mb_slaves(dev_conf, data_out);
		is_mem_allocated_for_slaves = true;
	}
	if(!is_mutex_initialized)
	{
		initialize_mutex_for_datalogger_data();
		is_mutex_initialized = true;
	}

	while(i < MAX_MB_SLAVE_PER_DEVICE)
	{
		if(NULL != dev_conf->mb_slave_info[i])
		{
			read_data_from_slave(dev_conf->mb_slave_info[i], data_out->mb_slave_data[i]);
		}
		i++;
	}
	return true;
}

/**
 * @brief function to keep the main thread idle until the next clock-aligned boundary
 * Aligns to exact multiples of the sampling interval (e.g., :00, :05, :10 for 5-min interval)
 * @param void 
 * @return void 
 */
void wait_for_next_interval(void)
{
	time_t current_time;
	time_t next_boundary;
	time_t wait_seconds;
	time_t count = 0;
	uint8_t i = 0;
	
	/* Get current time */
	current_time = time(NULL);
	
	/* Safety check: ensure sampling interval is valid */
	if(device_conf.device_settings.sampling_interval <= 0)
	{
		DBG_ERR("Invalid sampling interval: %d. Using default 60 seconds.\n", 
		        device_conf.device_settings.sampling_interval);
		device_conf.device_settings.sampling_interval = 60;
	}
	
	/* Calculate next clock boundary aligned to sampling interval
	 * Formula: next_boundary = ((current_time / interval) + 1) * interval
	 * This ensures timestamps are always at exact multiples: :00, :05, :10, etc.
	 */
	next_boundary = ((current_time / device_conf.device_settings.sampling_interval) + 1) 
	                 * device_conf.device_settings.sampling_interval;
	
	/* Calculate how many seconds to wait */
	wait_seconds = next_boundary - current_time;
	
	/* Safety check: ensure wait_seconds is valid */
	if(wait_seconds <= 0 || wait_seconds > device_conf.device_settings.sampling_interval)
	{
		DBG_ERR("Invalid wait time calculated: %ld seconds. Using default interval.\n", wait_seconds);
		wait_seconds = device_conf.device_settings.sampling_interval;
	}
	
	DBG_PRINT("Waiting for next clock boundary (%ld seconds)\n", wait_seconds);

	/* Wait until the next boundary */
	for (count = wait_seconds; count > 0; count--)
	{
		printf("\rTime remaining: %ld Min %ld Sec   ", count/60, count%60);
		sleep(1);
		fflush(stdout);
		if(i++ > 10)
		{
			i = 0;
			wdg_refresh();
		}
	}
}

/**
 * @brief Start the handler for external commands
 * The external commands includes Modbus read/write request from CGI, MQTT and SMS
 * 
 * @param void 
 * @return false 
 */
bool initialize_external_cmd_handlers(void)
{
	return start_modbus_rw_cmd_handler();
}

/**
 * @brief Pick timezone from device_conf and convert it to time_t
 * eg: For [(UTC-9:30) Marquesas Islands], Convert 9:30 to its epoch equivalent and substract from given UTC
 * 
 * @param utc_time 
 * @return time_t 
 */
time_t convert_utc_to_localtime(time_t utc_time)
{
	time_t local_time = 0;
	time_t offset = 0;
	struct tm local_tm = { 0 };

	sscanf(device_conf.ntp_conf.timezone, "(UTC%d:%d)", &(local_tm.tm_hour), &(local_tm.tm_min));
	DBG_PRINT("Conversion offsets [Hour : %d and Minute %d]", local_tm.tm_hour, local_tm.tm_min);

	if(local_tm.tm_hour < 0)
	{
		offset = (local_tm.tm_hour * 3600) - (local_tm.tm_min * 60);
	}
	else
	{
		offset = (local_tm.tm_hour * 3600) + (local_tm.tm_min * 60);
	}	

	local_time = utc_time + offset;

	return local_time;
}

/**
 * @brief Callback function to be executed at every sample_interval_timer timeout event
 * 
 * @param args 
 */
void sampling_interval_cb(void *args)
{
	/**
	 * Copying rs232 date from trmp buffer to the  global datalogger_data
	 * Clearing the temp buffer after copying
	 * Sharing pthread mutex with rs232_read_thread()
	 */
	LOG("%s\n\n", "---------------------- RS232 DATA ----------------------");
	pthread_mutex_lock(&rs232_data_mutex);
	LOG("%s\n\n", (char*)rs232_temp_buff);
	strcat((char *)datalogger_data.rs232_data.rs232_data_buff, (char *)rs232_temp_buff);
	data_copied = true;
	memset(rs232_temp_buff, 0, RS232_READ_BUFF_SIZE);
	pthread_mutex_unlock(&rs232_data_mutex);
	LOG("%s\n", "--------------------------------------------------------");

	/* Constructing the JSON frame and stores it in a global buffer */
	build_json();

	/* Send the constructed JSON frame to the server */
	if(!send_data_to_server(&device_conf))
	{
		DBG_ERR("%s\n", "Failed to send data to server");
	}

	/* Log the captured data to SDCard */
	if(!save_data_to_sd_card())
	{
		DBG_ERR("%s\n", "Failed to save data in SD Card");
	}

	/* Start the sample interval timer again for next timer event */
	start_sampling_interval_timer();

	memset(datalogger_data.rs232_data.rs232_data_buff, 0, sizeof(datalogger_data.rs232_data.rs232_data_buff));
}

/**
 * @brief Starting the sample interval timer.
 * On every timer event the callback "sampling_interval_cb()" will be executed
 * 
 * @return true 
 * @return false 
 */
bool start_sampling_interval_timer()
{
	struct timeval tv = {.tv_sec = device_conf.device_settings.sampling_interval, .tv_usec = 0};
	if(start_callback_timer(tv, sampling_interval_cb, NULL))
	{
		return true;
	}
	return false;
}

/**
 * @brief Responsible for Copying configuration from SD Crad,
 *  Update firmware from SD Card, etc if available
 * 
 * @return void
 */
void system_init()
{
	/**
	 * Initialize the system logger module
	 * 
	 */
	init_logger();

	/**
	 * Copying mb_database from SD card to Internal storage if files are avaialble
	 * 
	 */
	DIR* dir = NULL;
    struct dirent *dir_entry;
	char cmd[512] = { 0 };
	opendir(MODBUS_DATABASE_FOLDER);
	if(ENOENT == errno)
	{
		int var = mkdir(MODBUS_DATABASE_FOLDER, S_IRWXU | S_IRWXG | S_IRWXO | S_IXOTH);
		if(!var)
		{
			//Directory created
		}
	}

	DBG_PRINT("%s\n", "Checking for configuration in SD Card...");
	dir = opendir(SD_CARD_FOLDER);
	if(NULL != dir)
	{
		DBG_PRINT("Copying configuration from SD Card to [ %s ]\n", MODBUS_DATABASE_FOLDER);
		closedir(dir);
		dir = opendir(SD_CARD_CONF_FOLDER);
		if(NULL != dir)
		{
			while ((dir_entry = readdir(dir)) != NULL)
			{
				if((0 == strcmp(dir_entry->d_name, ".")) ||
				   (0 == strcmp(dir_entry->d_name, "..")) ||
				   (NULL == strstr(dir_entry->d_name, ".json")))
				{
					continue;
				}

				memset(cmd, 0, sizeof(cmd));
				//DBG_PRINT("Copying configuration [ %s ] to [ %s ]\n", dir_entry->d_name, MODBUS_DATABASE_FOLDER);
			}

			sprintf(cmd, "cp %s/*.json %s", SD_CARD_CONF_FOLDER, MODBUS_DATABASE_FOLDER);
			system(cmd);
			closedir(dir);
		}
		else
		{
			DBG_ERR("%s", "Configuration not found in SD card!");
		}
	}
	else
	{
		DBG_ERR("%s\n", "SD Card not found!");
	}

	DBG_PRINT("%s", "\n");
}
