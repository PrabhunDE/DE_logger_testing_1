/*
 * eth_wifi.c
 *
 *  Created on: 16-Aug-2021
 *      Author: innostech
 *
 *  TCP connect for HTTP/MQTT. Tries default route first, then each available
 *  network (WiFi/apcli0, VPN/tun0, Ethernet/eth0) so MQTT/HTTP use whichever
 *  is available. See: doc/WIFI_AND_CONNECTIVITY_FLOW.md
 */

#include <fcntl.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <stdbool.h>
#include <string.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include "../inc/eth_wifi.h"
#include "../../platform/onion_omega2/utils/inc/debugger.h"

#define MAX_SOURCE_IPS  8

/**
 * Try connect with given socket and server address.
 * Returns true if connect succeeded (0 or EINPROGRESS), false otherwise.
 */
static bool try_connect(int sock, struct sockaddr_in *servaddr, const char *server_ip, int retry_count)
{
	int i, ret;

	for (i = 0; i < retry_count; ++i)
	{
		ret = connect(sock, (struct sockaddr *)servaddr, sizeof(*servaddr));

		if (ret == 0 || ret == EINPROGRESS)
		{
			if (ret == EINPROGRESS)
				sleep(2);
			DBG_INFO("Connected to %s\n", server_ip);
			return true;
		}
		DBG_WARN("Connect Failed to %s, Retrying\n", server_ip);
		sleep(1);
	}
	return false;
}

/**
 * Connect to server. First try default route; if that fails, try each
 * available network interface (WiFi, VPN, Ethernet) so MQTT/HTTP use
 * whichever network is available.
 */
bool connect_to_server_eth_wifi(char *server_ip, char *server_port, int *server_sock_fd, int retry_count)
{
	int sock = -1;
	int ret;
	struct sockaddr_in servaddr;
	struct ifaddrs *ifa = NULL, *p;
	struct in_addr source_ips[MAX_SOURCE_IPS];
	int n_ips = 0;

	memset(&servaddr, 0, sizeof(servaddr));
	servaddr.sin_family = AF_INET;
	servaddr.sin_port = htons(atoi(server_port));
	if (inet_pton(AF_INET, server_ip, &servaddr.sin_addr) <= 0)
	{
		DBG_ERR("Invalid server IP: %s\n", server_ip);
		return false;
	}

	sock = socket(AF_INET, SOCK_STREAM, 0);
	if (sock == -1)
	{
		DBG_ERR("%s", "Cannot create TCP socket\n");
		return false;
	}
	fcntl(sock, F_SETFL, O_NONBLOCK);

	/* 1) Try with default route (kernel chooses interface) */
	if (try_connect(sock, &servaddr, server_ip, retry_count))
	{
		*server_sock_fd = sock;
		return true;
	}

	/* 2) Get available interface IPs (apcli0, tun0, eth0, etc.) to try as source */
	if (getifaddrs(&ifa) != 0)
	{
		DBG_WARN("%s", "getifaddrs failed, using default route only\n");
		close(sock);
		return false;
	}

	for (p = ifa; p != NULL && n_ips < MAX_SOURCE_IPS; p = p->ifa_next)
	{
		if (p->ifa_addr == NULL || p->ifa_addr->sa_family != AF_INET)
			continue;
		/* Skip loopback */
		if (strcmp(p->ifa_name, "lo") == 0)
			continue;
		source_ips[n_ips++] = ((struct sockaddr_in *)p->ifa_addr)->sin_addr;
	}
	freeifaddrs(ifa);

	/* 3) Try each available interface by binding to its source IP */
	{
		int k;
		for (k = 0; k < n_ips; k++)
		{
			struct sockaddr_in bind_addr;

			close(sock);
			sock = socket(AF_INET, SOCK_STREAM, 0);
			if (sock == -1)
				continue;
			fcntl(sock, F_SETFL, O_NONBLOCK);

			memset(&bind_addr, 0, sizeof(bind_addr));
			bind_addr.sin_family = AF_INET;
			bind_addr.sin_addr = source_ips[k];
			bind_addr.sin_port = 0;
			ret = bind(sock, (struct sockaddr *)&bind_addr, sizeof(bind_addr));
			if (ret != 0)
				continue;

			if (try_connect(sock, &servaddr, server_ip, 2))
			{
				DBG_INFO("Connected to %s via alternate interface\n", server_ip);
				*server_sock_fd = sock;
				return true;
			}
		}
	}

	close(sock);
	DBG_ERR("Connect Failed to %s (tried default and %d interface(s))\n", server_ip, n_ips);
	return false;
}


void disconnect_from_server_eth_wifi(int server_sock_fd)
{
	close(server_sock_fd);
	DBG_INFO("%s\n", "Disconnected from server");
}

