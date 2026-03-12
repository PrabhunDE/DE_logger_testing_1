/*
 * eth_wifi.h
 *
 *  Created on: 16-Aug-2021
 *      Author: innostech
 */

#ifndef NETWORK_INC_ETH_WIFI_H_
#define NETWORK_INC_ETH_WIFI_H_

#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdbool.h>

bool connect_to_server_eth_wifi( char *server_ip, char *server_port, int *server_sock_fd, int retry_count);
void disconnect_from_server_eth_wifi(int server_sock_fd);

#endif /* NETWORK_INC_ETH_WIFI_H_ */
