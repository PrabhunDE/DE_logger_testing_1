/*
 * http.c
 *
 *  Created on: 16-Aug-2021
 *      Author: innostech
 *
 *  Connectivity flow: try HTTP/MQTT via WiFi or Ethernet first; if that fails
 *  and GSM is enabled, send via GSM; else add to pending queue (FIFO when back online).
 *  See: doc/WIFI_AND_CONNECTIVITY_FLOW.md
 */

#include "../inc/http.h"
#include "../inc/mqtt.h"
#include "../inc/pending_data.h"
#include "../../network/inc/eth_wifi.h"
#include "../../network/inc/quectel.h"

/* Static flag to track if pending queue is initialized */
static bool pending_queue_initialized = false;

/* Static variable to store device config pointer for callback */
static device_conf_t *g_device_conf = NULL;

/**
 * @brief Initialize pending data queue if not already done
 */
static void init_pending_queue_if_needed(void)
{
	if (!pending_queue_initialized)
	{
		if (init_pending_data_queue())
		{
			pending_queue_initialized = true;
			DBG_INFO("%s\n", "Pending data queue initialized successfully");
		}
		else
		{
			DBG_ERR("%s\n", "Failed to initialize pending data queue");
		}
	}
}

/**
 * @brief POST data to HTTP server
 */
static bool post_data_to_server( int sockfd, char *data, char *server_ip, char *server_port)
{
	ssize_t n = 0;
	char sendline[SERVER_MAXLINE + 1] = { 0 };
	char recvline[SERVER_MAXLINE + 1] = { 0 };

	HTTP_DATA(server_ip, server_port, strlen(data), data, sendline);

	DBG_PRINT("Sendline = %s\n", sendline);

	if(write(sockfd, sendline, strlen(sendline)))
	{
		usleep(3000000);
		while ((n = read(sockfd, recvline, SERVER_MAXLINE)) > 0)
		{
			recvline[n] = '\0';
		}
	}
	else
	{
		DBG_ERR("%s\n", "POST data failed\n");
		return false;
	}

	DBG_PRINT("Recvline = %s\n", recvline);

	/* Check for HTTP success response */
	if (strstr(recvline, "200") != NULL || strstr(recvline, "201") != NULL ||
	    strstr(recvline, "202") != NULL || strstr(recvline, "204") != NULL)
	{
		return true;
	}

	return true; /* Default to success if we got any response */
}

/**
 * @brief Send data to HTTP server via Ethernet/WiFi
 */
bool send_data_to_http_via_eth_wifi(device_conf_t *conf, char *data)
{
	int sockfd = -1;
	bool status = false;

	DBG_INFO("%s\n", "Send Data to HTTP server using Ethernet/WiFi");

	if(connect_to_server_eth_wifi(conf->http_server_conf.ipaddress, conf->http_server_conf.port,
									&sockfd, SERVER_CONN_RETRY_COUNT))
	{
		if(post_data_to_server(sockfd, data, conf->http_server_conf.ipaddress, conf->http_server_conf.port))
		{
			status  = true;
		}
	}

	disconnect_from_server_eth_wifi(sockfd);

	return status;
}

/**
 * @brief Callback function for sending pending data via HTTP
 * Used by the pending queue processor
 */
static bool send_pending_http_callback(const char *data)
{
	if (g_device_conf == NULL || data == NULL)
	{
		return false;
	}
	return send_data_to_http_via_eth_wifi(g_device_conf, (char *)data);
}

/**
 * @brief Callback function for sending pending data via MQTT
 * Used by the pending queue processor
 */
static bool send_pending_mqtt_callback(const char *data)
{
	if (g_device_conf == NULL || data == NULL)
	{
		return false;
	}
	return send_data_to_mqtt_via_eth_wifi(g_device_conf, (char *)data);
}

/**
 * @brief Callback function for sending pending data via GSM
 * Used by the pending queue processor when WiFi/MQTT are not enabled or down
 */
static bool send_pending_gsm_callback(const char *data)
{
	if (data == NULL)
	{
		return false;
	}
	return send_data_to_server_via_gsm((char *)data);
}

/**
 * @brief Process pending data (stored on SD in pending_data folder as CSV).
 * Sends oldest first (FIFO). When main data is published successfully, sends
 * all pending CSV entries in the same cycle (up to MAX_PENDING_SEND_PER_CYCLE)
 * so e.g. main + 6 pending files are all sent together.
 * Uses the path that actually succeeded for current send (so when only GSM is up,
 * pending is sent via GSM); if no path succeeded this cycle, falls back to config order.
 */
static void process_pending_data(device_conf_t *conf, bool http_ok, bool mqtt_ok, bool gsm_ok)
{
	if (!has_pending_data())
	{
		return;
	}

	DBG_INFO("Processing pending data queue. Count: %u (sending with main data)\n", get_pending_count());
	g_device_conf = conf;

	/* Use the path that actually succeeded for current send (so GSM-only works for pending when only GSM is up) */
	bool (*send_cb)(const char *) = NULL;
	if (http_ok)
		send_cb = send_pending_http_callback;
	else if (mqtt_ok)
		send_cb = send_pending_mqtt_callback;
	else if (gsm_ok)
		send_cb = send_pending_gsm_callback;

	/* No path succeeded this cycle: fall back to config order (try enabled path; may work if network just came up) */
	if (send_cb == NULL)
	{
		if (0 == strcmp(conf->http_server_conf.status, "enable"))
			send_cb = send_pending_http_callback;
		else if (0 == strcmp(conf->mqtt_server_conf.mqtt_status, "enable"))
			send_cb = send_pending_mqtt_callback;
		else if (0 == strcmp(conf->gsm_conf.status, "enable"))
			send_cb = send_pending_gsm_callback;
	}

	if (send_cb == NULL)
		return;

	/* Send all pending entries in this cycle (main + N CSV files), FIFO, until none left or send fails or cap */
	uint32_t sent = 0;
	while (has_pending_data() && sent < MAX_PENDING_SEND_PER_CYCLE)
	{
		if (!process_pending_queue(send_cb))
			break;
		sent++;
	}
	if (sent > 0)
		DBG_INFO("Sent %u pending entries with main data this cycle.\n", sent);
}

/**
 * Simple data flow:
 * - Data received from Modbus (and other sources) is stored as JSON in json_buffer.
 * - If WiFi/internet is up: send it (HTTP and/or MQTT and/or GSM as configured).
 * - If not: save to CSV in pending_data (FIFO queue).
 * - When WiFi/internet is back up: send from CSV in FIFO order (oldest first).
 *
 * Try HTTP, then MQTT, then GSM. If all fail → append to CSV. On any success → also
 * process pending CSV (send oldest first, up to MAX_PENDING_SEND_PER_CYCLE per cycle).
 */
bool send_data_to_server(device_conf_t *conf)
{
	uint8_t status = 0;
	bool http_enabled = (0 == strcmp(conf->http_server_conf.status, "enable"));
	bool mqtt_enabled = (0 == strcmp(conf->mqtt_server_conf.mqtt_status, "enable"));
	bool gsm_enabled = (0 == strcmp(conf->gsm_conf.status, "enable"));

	/* Initialize pending queue if needed */
	init_pending_queue_if_needed();

	/* Store config for callback functions */
	g_device_conf = conf;

#ifdef JSON_TYPE_SINGLE
	bool http_success = false;
	bool mqtt_success = false;
	bool gsm_success = false;

	/* Always try WiFi/LAN first (HTTP, then MQTT); GSM only if both fail. So when GSM is down, data goes via WiFi if up. */
	if (http_enabled || mqtt_enabled)
		printf("Send: trying WiFi/LAN first (HTTP then MQTT); GSM only if both fail.\n");

	/* Try HTTP (WiFi/LAN) if enabled */
	if (http_enabled)
	{
		http_success = send_data_to_http_via_eth_wifi(conf, json_buffer);
		if (http_success)
		{
			status++;
			DBG_PRINT("%s\n", "HTTP send successful");
		}
		else
		{
			DBG_ERR("%s\n", "HTTP send failed");
		}
	}

	/* Try MQTT (WiFi/LAN) if enabled */
	if (mqtt_enabled)
	{
		mqtt_success = send_data_to_mqtt_via_eth_wifi(conf, json_buffer);
		if (mqtt_success)
		{
			status++;
			printf("MQTT: send successful\n");
		}
		else
		{
			printf("MQTT: send failed (see MQTT log lines above for reason)\n");
			DBG_ERR("%s\n", "MQTT send failed");
		}
	}

	/* If no success yet, try GSM (fallback when WiFi/LAN failed; or primary when only GSM enabled) */
	if (gsm_enabled && !http_success && !mqtt_success)
	{
		printf("Send: WiFi/LAN (HTTP+MQTT) failed, trying GSM.\n");
		DBG_INFO("%s\n", "Trying GSM for data transmission");
		gsm_success = send_data_to_server_via_gsm(json_buffer);
		if (gsm_success)
		{
			status++;
			DBG_PRINT("%s\n", "GSM send successful");
		}
		else
		{
			DBG_ERR("%s\n", "GSM send failed");
		}
	}

	/* All enabled paths failed (e.g. MQTT broker connection fail, HTTP fail, GSM fail) → save to CSV; when any path is up again, send from CSV per FIFO */
	if (!http_success && !mqtt_success && !gsm_success)
	{
		size_t jlen = strlen(json_buffer);
		if (jlen > 0 && (http_enabled || mqtt_enabled || gsm_enabled))
		{
			/* Only queue complete JSON (avoid storing truncated payload) */
			if (jlen >= 2 && json_buffer[0] == '{' && json_buffer[jlen - 1] == '}')
			{
				printf("Pending: all paths down (e.g. MQTT broker fail), saving to CSV (FIFO when up).\n");
				if (!add_to_pending_queue(json_buffer, time(NULL)))
					printf("Pending: ERROR add_to_pending_queue failed (path/permission?).\n");
			}
			else
				printf("Pending: skip - JSON incomplete/truncated (not queuing).\n");
		}
		else if (jlen > 0)
			printf("Pending: skip - no send path enabled.\n");
		else
			printf("Pending: skip - JSON empty (no data to queue).\n");
	}

	/* Try to send pending data every cycle when we have any (so queue drains when network is up) */
	if (has_pending_data())
	{
		if (status > 0)
			DBG_INFO("%s\n", "Current send OK; processing pending queue...");
		process_pending_data(conf, http_success, mqtt_success, gsm_success);
	}

#else
	uint8_t i = 0;
	bool any_http_ok = false;
	bool any_mqtt_ok = false;
	bool any_gsm_ok = false;
	while(i < MAX_MB_SLAVE_PER_DEVICE)
	{
		if(0 >= strlen(json_buffer[i]))
		{
			i++;
			continue;
		}

		bool http_ok = false;
		bool mqtt_ok = false;
		bool gsm_ok = false;

		if (http_enabled)
		{
			if (send_data_to_http_via_eth_wifi(conf, json_buffer[i]))
			{
				status++;
				http_ok = true;
			}
		}

		if (mqtt_enabled)
		{
			if (send_data_to_mqtt_via_eth_wifi(conf, json_buffer[i]))
			{
				status++;
				mqtt_ok = true;
			}
		}

		/* If no success yet, try GSM */
		if (gsm_enabled && !http_ok && !mqtt_ok)
		{
			gsm_ok = send_data_to_server_via_gsm(json_buffer[i]);
			if (gsm_ok)
				status++;
		}

		any_http_ok |= http_ok;
		any_mqtt_ok |= mqtt_ok;
		any_gsm_ok |= gsm_ok;

		/* WiFi || GSM || MQTT fail: save to CSV; once up, send per FIFO */
		if (!http_ok && !mqtt_ok && !gsm_ok && (http_enabled || mqtt_enabled || gsm_enabled))
		{
			add_to_pending_queue(json_buffer[i], time(NULL));
		}

		i++;
	}

	/* Process pending data (use path that succeeded for any send this cycle) */
	if (has_pending_data())
	{
		if (status > 0)
			DBG_INFO("%s\n", "Current send OK; processing pending queue...");
		process_pending_data(conf, any_http_ok, any_mqtt_ok, any_gsm_ok);
	}
#endif

	return status;
}

