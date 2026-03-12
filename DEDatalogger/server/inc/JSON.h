/*
 * JSON.h
 *
 *  Created on: 03-Sep-2021
 *      Author: innostech
 */

#ifndef SERVER_INC_JSON_H_
#define SERVER_INC_JSON_H_

#include "../../app/inc/core.h"

/**
 * @brief Define this Macro to change the JSON type to single. Data from all devices
 * will be added in a single JSON string. Otherwise Individual JSON strings
 * will be created for each device
 * 
 */
#define JSON_TYPE_SINGLE

#ifdef JSON_TYPE_SINGLE
    #define MAX_JSON_LEN				(1048576)
    extern char json_buffer[MAX_JSON_LEN];
#else
    #define MAX_JSON_LEN				(1536)
    #define NUMBER_OF_JSON              (MAX_MB_SLAVE_PER_DEVICE + 1)
    extern char json_buffer[NUMBER_OF_JSON][MAX_JSON_LEN];
#endif

bool build_json();

#endif /* SERVER_INC_JSON_H_ */
