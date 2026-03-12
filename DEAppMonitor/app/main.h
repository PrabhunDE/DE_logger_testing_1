/*
 * main.h
 *
 *  Created on: 09-Oct-2021
 *      Author: innostech
 */

#ifndef APP_MAIN_H_
#define APP_MAIN_H_

#define BUILD_VERSION						"v0.1.3"
#define STATUS_CHECK_INTERVAL				(300)
#define APP_NAME							"ISTDatalogger"
#define ALIVE_FLAG_NAME						"/tmp/istd_alive"

typedef enum app_status_e
{
	RUNNING = 0,
	HANGED,
	TERMINATED
}app_status_t;

#endif /* APP_MAIN_H_ */
