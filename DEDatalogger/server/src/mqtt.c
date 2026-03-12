/*
 * mqtt.c
 *
 *  Created on: 18-Sep-2021
 *      Author: innostech
 */

#include <stdbool.h>
#include "../inc/mqtt.h"

static MQTTClient_deliveryToken deliveredtoken;

void delivered(void *context, MQTTClient_deliveryToken dt)
{
    printf("Message with token value %d delivery confirmed\n", dt);
    deliveredtoken = dt;
}

int msgarrvd(void *context, char *topicName, int topicLen, MQTTClient_message *message)
{
    printf("Message arrived\n");
    printf("     topic: %s\n", topicName);
    printf("   message: %.*s\n", message->payloadlen, (char*)message->payload);
    MQTTClient_freeMessage(&message);
    MQTTClient_free(topicName);
    return 1;
}

void connlost(void *context, char *cause)
{
    printf("\nConnection lost\n");
    printf("     cause: %s\n", cause);
}

bool send_data_to_mqtt_via_eth_wifi(device_conf_t *conf, char *data)
{
	size_t len;
	/* Input validation */
	if (conf == NULL || data == NULL)
	{
		printf("MQTT: ERROR invalid parameters (conf or data NULL)\n");
		return false;
	}
	len = strlen(data);
	if (len == 0 || len < 2)
	{
		printf("MQTT: ERROR payload empty or too short, skip publish\n");
		return false;
	}
	/* Reject truncated/incomplete JSON (must start with { and end with }) */
	if (data[0] != '{' || data[len - 1] != '}')
	{
		printf("MQTT: ERROR payload not complete JSON (must start with { and end with }), skip publish\n");
		return false;
	}

	printf("MQTT: attempting send topic=%s payload_len=%u\n",
	       conf->mqtt_server_conf.mqtt_topic[0] ? conf->mqtt_server_conf.mqtt_topic : "(empty)",
	       (unsigned)len);

	DBG_INFO("%s\n", "Send Data to MQTT server using Ethernet/WiFi");

    MQTTClient client;
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    char broker_url[256] = { 0 };
    int rc;
    int cnt = 0;

#ifdef DEDATALOGGER_MQTT_NO_SSL
    /* Build without SSL (e.g. Docker); use plain mqtt:// only. Port 1883 or any port. */
    sprintf(broker_url, "mqtt://%s:%s",  conf->mqtt_server_conf.mqtt_server_url, conf->mqtt_server_conf.mqtt_server_port);
    printf("MQTT: Broker %s (plain, no SSL in this build)\n", broker_url);
#else
    /* Use SSL when mqtts=1 OR port is 8883 (standard TLS port). Otherwise plain. Supports both 1883 and 8883. */
    bool use_ssl = (0 == strcmp("1", conf->mqtt_server_conf.mqtts)) ||
                   (0 == strcmp("8883", conf->mqtt_server_conf.mqtt_server_port));
    if (use_ssl)
    {
    	DBG_INFO("%s\n", "Adding MQTT Certificates (SSL/TLS)");

    	MQTTClient_SSLOptions ssl_opts = MQTTClient_SSLOptions_initializer;
        ssl_opts.CApath = "/etc/Datalogger/certs/";
        ssl_opts.keyStore = "/etc/Datalogger/certs/client.crt";
        ssl_opts.trustStore = "/etc/Datalogger/certs/AmazonRootCA1.pem";
        ssl_opts.privateKey = "/etc/Datalogger/certs/private.key";
        conn_opts.ssl = &ssl_opts;
        sprintf(broker_url, "mqtts://%s:%s",  conf->mqtt_server_conf.mqtt_server_url, conf->mqtt_server_conf.mqtt_server_port);
        printf("MQTT: Broker %s (TLS)\n", broker_url);
    }
    else
    {
        sprintf(broker_url, "mqtt://%s:%s",  conf->mqtt_server_conf.mqtt_server_url, conf->mqtt_server_conf.mqtt_server_port);
        printf("MQTT: Broker %s (plain)\n", broker_url);
    }
#endif

	DBG_INFO("%s\n", "Creating MQTT Client");

    if ((rc = MQTTClient_create(&client, broker_url, conf->mqtt_server_conf.mqtt_client_id,
        MQTTCLIENT_PERSISTENCE_NONE, NULL)) != MQTTCLIENT_SUCCESS)
    {
        printf("MQTT: create FAILED rc=%d %s\n", rc, MQTTClient_strerror(rc));
        return false;
    }

    if ((rc = MQTTClient_setCallbacks(client, NULL, connlost, msgarrvd, delivered)) != MQTTCLIENT_SUCCESS)
    {
        printf("Failed to set callbacks, return code %d\n", rc);
        MQTTClient_destroy(&client);
        return false;
    }

    conn_opts.keepAliveInterval = 20;
    conn_opts.cleansession = 1;
    conn_opts.username = conf->mqtt_server_conf.mqtt_uname;
    conn_opts.password = conf->mqtt_server_conf.mqtt_passwd;

	DBG_INFO("%s\n", "Conneting to MQTT broker");
    if ((rc = MQTTClient_connect(client, &conn_opts)) != MQTTCLIENT_SUCCESS)
    {
        printf("MQTT: connect FAILED rc=%d %s (check network/route and broker reachable)\n", rc, MQTTClient_strerror(rc));
        MQTTClient_destroy(&client);
        return false;
    }
    printf("MQTT: connected OK\n");

    pubmsg.payload = data;
    pubmsg.payloadlen = (int)strlen(data);
    pubmsg.qos = atoi(conf->mqtt_server_conf.mqtt_qos);
    pubmsg.retained = 0;
    deliveredtoken = 0;

	DBG_INFO("%s\n", "Publishing message to MQTT broker");
    int publish_rc = MQTTClient_publishMessage(client, conf->mqtt_server_conf.mqtt_topic,
    		&pubmsg, &token);
    		
    if (publish_rc != MQTTCLIENT_SUCCESS)
    {
    	printf("MQTT: publish FAILED rc=%d %s\n", publish_rc, MQTTClient_strerror(publish_rc));
    	MQTTClient_destroy(&client);
    	return false;
    }

	/* For QoS > 0, wait for delivery confirmation */
	if (pubmsg.qos > 0)
	{
		DBG_INFO("%s\n", "Waiting for delivery confirmation (QoS > 0)...");
		/* Wait up to 30 seconds for delivery confirmation */
		while(deliveredtoken != token)
		{
			if(cnt++ > 300)  /* 300 * 100ms = 30 seconds */
			{
				printf("Warning: Delivery confirmation timeout after 30 seconds\n");
				break;
			}
			usleep(100000L);
		}

		if(deliveredtoken == token)
		{
			printf("MQTT: message delivered and confirmed (QoS %d)\n", pubmsg.qos);
		}
		else
		{
			printf("MQTT: WARNING delivery confirmation timeout (message may still be delivered)\n");
		}
	}
	else
	{
		/* QoS 0 - fire and forget, no confirmation expected */
		printf("MQTT: message sent (QoS 0)\n");
		usleep(500000L);  /* 500ms */
	}

	/* Disconnect and cleanup */
	MQTTClient_disconnect(client, 10000);
	MQTTClient_destroy(&client);

	printf("MQTT: publish completed successfully\n");
	return true;
}
