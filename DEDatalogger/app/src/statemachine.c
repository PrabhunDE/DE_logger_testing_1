/*
 * statemachine.c
 *
 *  Created on: 16-Aug-2021
 *      Author: innostech
 */

#include "../inc/statemachine.h"
#include "../inc/core.h"

char *device_states[] = {
		"DEVICE_STATE_INIT",
		"DEVICE_STATE_READ_CONFIG",
		"DEVICE_STATE_INIT_INTERFACES",
		"DEVICE_STATE_INIT_EXTERNAL_CMD_HANDLERS",
		"DEVICE_STATE_INIT_NETWORK",
		"DEVICE_STATE_START_TIMERS",
		"DEVICE_STATE_START_RS232_THREAD",
		"DEVICE_STATE_READ_MB_SLAVES",
		"DEVICE_STATE_READ_ANALOG_CHANNELS",
		"DEVICE_STATE_READ_DIGITAL_INPUTS",
		"DEVICE_STATE_BUILD_JSON",
		"DEVICE_STATE_SEND_DATA_TO_SERVER",
		"DEVICE_STATE_SAVE_DATA_TO_SD_CARD",
		"DEVICE_STATE_WAIT_FOR_NEXT_INTERVAL"
};

static device_state_t device_state = DEVICE_STATE_INIT;

static void change_device_state(device_state_t old_state, device_state_t new_state)
{
	LOG("%s -> %s\n", device_states[old_state], device_states[new_state]);
	device_state = new_state;
}

void run_statemachine()
{
	wdg_refresh();

	switch(device_state)
	{
	case DEVICE_STATE_INIT:
	{
		change_device_state(DEVICE_STATE_INIT, DEVICE_STATE_READ_CONFIG);
		break;

	}
	case DEVICE_STATE_READ_CONFIG:
	{
		if(read_device_configuration(&device_conf))
		{
			print_device_configuration(&device_conf);
			change_device_state(DEVICE_STATE_READ_CONFIG, DEVICE_STATE_INIT_INTERFACES);
		}
		break;
	}
	case DEVICE_STATE_INIT_INTERFACES:
	{
		if(!initialize_interfaces())
		{
			DBG_ERR("%s\n", "Failed to initialize interfaces");
		}


		change_device_state(DEVICE_STATE_INIT_INTERFACES, DEVICE_STATE_INIT_EXTERNAL_CMD_HANDLERS);
		break;
	}
	case DEVICE_STATE_INIT_EXTERNAL_CMD_HANDLERS:
	{
		if(!initialize_external_cmd_handlers())
		{
			DBG_ERR("%s\n", "Failed to initialize external command handlers");
		}
		change_device_state(DEVICE_STATE_INIT_EXTERNAL_CMD_HANDLERS, DEVICE_STATE_INIT_NETWORK);
		break;
	}
	case DEVICE_STATE_INIT_NETWORK:
	{
		if(!sync_time_from_ntp(device_conf.ntp_conf.ntp_server, device_conf.ntp_conf.timezone))
		{
			LOG("%s\n", "Failed to sync time from NTP server");
			if(!sync_time_with_rtc())
			{
				LOG("%s\n", "Failed to synchronize time with RTC");
			}
		}

		if(!start_gsm_comm_task(fd_usb2))
		{
			LOG("%s\n", "Failed to initialize GSM network");
		}

		LOG("%s\n", "Checking status of USB port");

		if(0 == strcmp("enable", device_conf.peripheral_conf.usb_status))
		{
			DBG_PRINT("%s\n", "Enabling USB port...");
			SET_GPIO_VALUE(USB_ENABLE_PIN, GPIO_VAL_1);
			SET_GPIO_VALUE(USB_STATUS_LED, GPIO_VAL_1);
		}
		else
		{
			DBG_PRINT("%s\n", "Disabling USB port...");
			SET_GPIO_VALUE(USB_ENABLE_PIN, GPIO_VAL_0);
			SET_GPIO_VALUE(USB_STATUS_LED, GPIO_VAL_0);
		}

		change_device_state(DEVICE_STATE_INIT_NETWORK, DEVICE_STATE_START_TIMERS);
		break;
	}
	case DEVICE_STATE_START_TIMERS:
	{
#ifdef ENABLE_SAMPLING_INTERVAL_TIMER
		if(!start_sampling_interval_timer())
		{
			LOG("%s\n", "failed to start Sampling interval timer");
		}
#endif
		change_device_state(DEVICE_STATE_START_TIMERS, DEVICE_STATE_READ_MB_SLAVES);
		break;
	}
	case DEVICE_STATE_START_RS232_THREAD:
	{
#ifdef ENABLE_RS232
		if(!start_rs232_thread(&fd_uart2))
		{
			DBG_ERR("%s\n", "failed to start thread for RS232");
		}
#endif
		change_device_state(DEVICE_STATE_START_RS232_THREAD, DEVICE_STATE_READ_MB_SLAVES);
		break;
	}
	case DEVICE_STATE_READ_MB_SLAVES:
	{
		if(!read_data_from_mb_slaves(&device_conf, &datalogger_data))
		{
			DBG_ERR("%s\n", "failed to collect data from modbus slave devices");
		}
		change_device_state(DEVICE_STATE_READ_MB_SLAVES, DEVICE_STATE_READ_ANALOG_CHANNELS);
		break;
	}
	case DEVICE_STATE_READ_ANALOG_CHANNELS:
	{
		if(!read_analog_channels())
		{
			DBG_ERR("%s\n", "Failed to read the analog channels!");
		}
		change_device_state(DEVICE_STATE_READ_ANALOG_CHANNELS, DEVICE_STATE_READ_DIGITAL_INPUTS);
		break;
	}
	case DEVICE_STATE_READ_DIGITAL_INPUTS:
	{
		if(!read_digital_inputs())
		{
			DBG_ERR("%s\n", "Failed to read the digital inputs!");
		}
		change_device_state(DEVICE_STATE_READ_DIGITAL_INPUTS, DEVICE_STATE_BUILD_JSON);
		break;
	}
	case DEVICE_STATE_BUILD_JSON:
	{
		/* Store Modbus (and other) data as JSON in global buffer; next state will send or save to CSV */
		build_json();
		change_device_state(DEVICE_STATE_BUILD_JSON, DEVICE_STATE_SEND_DATA_TO_SERVER);
		break;
	}
	case DEVICE_STATE_SEND_DATA_TO_SERVER:
	{
		/* If WiFi/internet up: send; else save to CSV. When up, send from CSV per FIFO */
		if(!send_data_to_server(&device_conf))
		{
			DBG_ERR("%s\n", "Failed to send data to server");
		}
		change_device_state(DEVICE_STATE_SEND_DATA_TO_SERVER, DEVICE_STATE_SAVE_DATA_TO_SD_CARD);
		break;
	}
	case DEVICE_STATE_SAVE_DATA_TO_SD_CARD:
	{
		/* Log the captured data to SDCard */
		if(!save_data_to_sd_card())
		{
			DBG_ERR("%s\n", "Failed to save data in SD Card");
		}
		change_device_state(DEVICE_STATE_SAVE_DATA_TO_SD_CARD, DEVICE_STATE_WAIT_FOR_NEXT_INTERVAL);
		break;
	}
	case DEVICE_STATE_WAIT_FOR_NEXT_INTERVAL:
	{
		wait_for_next_interval();
		change_device_state(DEVICE_STATE_WAIT_FOR_NEXT_INTERVAL, DEVICE_STATE_READ_MB_SLAVES);
		break;
	}
	default:
	{
		DBG_PRINT("%s\n", "Invalid State");
		device_state = DEVICE_STATE_INIT;
		break;
	}
	}
}
