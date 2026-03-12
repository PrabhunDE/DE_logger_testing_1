/*
 * mqtt.h
 *
 *  Created on: 18-Sep-2021
 *      Author: innostech
 */

#ifndef SERVER_INC_MQTT_H_
#define SERVER_INC_MQTT_H_

#include <MQTTClient.h>
#include <MQTTClientPersistence.h>
#include "../../app/inc/core.h"

#define MQTTProperties_initializer {0, 0, 0, NULL}
#define MQTTClient_message_initializer { {'M', 'Q', 'T', 'M'}, 1, 0, NULL, 0, 0, 0, 0, MQTTProperties_initializer }

bool send_data_to_mqtt_via_eth_wifi(device_conf_t *conf, char *data);

#endif /* SERVER_INC_MQTT_H_ */
