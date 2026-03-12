/*
 * http.h
 *
 *  Created on: 16-Aug-2021
 *      Author: innostech
 */

#ifndef SERVER_INC_HTTP_H_
#define SERVER_INC_HTTP_H_

#include <time.h>
#include "../../app/inc/core.h"

#define SERVER_CONN_RETRY_COUNT					(3)
#define SERVER_MAXLINE							(2048)
#define SERVER_HTTP_PAGE						"/api/v1.6/devices/onion"

#define HTTP_DATA(server_ip, server_port, length, data, buf)	snprintf(buf, SERVER_MAXLINE, "POST %s HTTP/1.0\n"\
												"Host:things.ubidots.com\n"\
												"Content-type: application/json\n"\
												"X-Auth-Token: BBFF-HRie0qTt46K3ElvWhGHK0tkeZ2oKiOFzIS5Fg8spU8sH4SW3zZ36mpp\n"\
												"Content-length: %d\n\r\n"\
												"%s",\
												SERVER_HTTP_PAGE,\
												length,\
												data)

bool send_data_to_server(device_conf_t *conf);

#endif /* SERVER_INC_HTTP_H_ */
