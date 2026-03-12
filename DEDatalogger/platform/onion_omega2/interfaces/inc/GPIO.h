/*
 * GPIO.h
 *
 *  Created on: 03-Sep-2021
 *      Author: innostech
 */

#ifndef PLATFORM_ONION_OMEGA2_INTERFACES_INC_GPIO_H_
#define PLATFORM_ONION_OMEGA2_INTERFACES_INC_GPIO_H_

/**
 * GPIO Configurations
 *
 * GSM
 * GSM_RESET_PIN			->	GPIO2
 * GSM_ENABLE_PIN			->	GPIO2
 * GSM_RESET_LED			->	GPIO2
 *
 * USB
 * USB_ENABLE_PIN			->	GPIO37
 * USB_PORT_SELECT_PIN		->	GPIO17
 * USB_ENABLE_LED			->	GPIO39
 *
 * Analog
 * ANALOG_CH_LED			->	GPIO3
 *
 * Digital
 * DIGITAL_CH_LED			-> GPIO0
 *
 * Factory Reset
 *
 * Watchdog
 *
 * Relay
 */

/*GPIO Pins*/
#define GSM_RESET_PIN				"2"
#define DIG_CH0_INPUT				"15"
#define DIG_CH1_INPUT				"16"
#define USB_ENABLE_PIN				"37"
#define USB_PORT_SELECT_PIN			"17"
#define GSM_ENABLE_PIN				"11"
#define RELAY_ENABLE_PIN			"41"
#define FACTORY_RESET_PIN			"14"
#define MODBUS_RTU_MUX_PIN			"40" //Note : WIFI LED is also used as same pin

#define HEALTH_STATUS_LED			"1"
#define DIGITAL_CH_LED				"0"
#define ANALOG_CH_LED				"3"
#define USB_STATUS_LED				"39"
#define GSM_RESET_LED				"2"
#define WIFI_STATUS_LED				"40" //Note : Modbus RTU MUX Pin is also used as same pin

/* GPIO Utils*/
#define GPIO_DIRECTION_IN 			"in"
#define GPIO_DIRECTION_OUT			"out"
#define GPIO_VAL_0					"0"
#define GPIO_VAL_1					"1"

#define EXPORT_GPIO(port)	 \
do		\
{		\
	char system_command[512];	\
	char gpio_dir[128];		\
	DIR *dir = NULL;	\
		\
	sprintf(gpio_dir, "/sys/class/gpio/gpio%s", port);		\
	dir = opendir(gpio_dir);	\
	if (dir == NULL)	\
	{	\
		sprintf(system_command, "echo \"%s\" > /sys/class/gpio/export", port);		\
		system(system_command);		\
		usleep(100);		\
	}	\
	else	\
	{	\
		closedir(dir);	\
	}	\
} while(0)

#define SET_GPIO_DIR(port, direction)  \
do		\
{		\
	char system_command[512];	\
	sprintf(system_command, "echo \"%s\" > /sys/class/gpio/gpio%s/direction", direction, port);		\
	system(system_command);		\
} while(0)

#define SET_GPIO_VALUE(port, value)  \
do		\
{		\
	char system_command[512];	\
	sprintf(system_command, "echo \"%s\" > /sys/class/gpio/gpio%s/value", value, port);		\
	system(system_command);		\
} while(0)

int gpio_get_level(char *gpio);

#endif /* PLATFORM_ONION_OMEGA2_INTERFACES_INC_GPIO_H_ */
