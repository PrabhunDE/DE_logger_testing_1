/*
 * debugger.h
 *
 *  Created on: 15-Aug-2021
 *      Author: innostech
 */

#ifndef PLATFORM_ONION_OMEGA2_UTILS_INC_DEBUGGER_H_
#define PLATFORM_ONION_OMEGA2_UTILS_INC_DEBUGGER_H_

#include <stdio.h>
#include <syslog.h>

#define LOG_FILE        "/var/log/ISTDatalogger.txt"

#define DEBUG_EN	1
#define DEBUG_EXTRA	0

#define DBG_PRINT(fmt, ...) \
        do { if (DEBUG_EN) fprintf(stderr, fmt,\
								 __VA_ARGS__); } while (0)

#if DEBUG_EXTRA
#define DBG_INFO(fmt, ...) \
        do { if (DEBUG_EN) fprintf(stderr, "INFO : %s : %d : %s() : " fmt,\
								__FILE__, __LINE__, __func__, __VA_ARGS__); } while (0)
#else
#define DBG_INFO(fmt, ...) \
        do { if (DEBUG_EN) fprintf(stderr, fmt,\
								 __VA_ARGS__); } while (0)
#endif

#if DEBUG_EXTRA
#define DBG_WARN(fmt, ...) \
        do { if (DEBUG_EN) fprintf(stderr, "WARNING : %s : %d : %s() : " fmt, __FILE__, \
                                __LINE__, __func__, __VA_ARGS__); } while (0)
#else
#define DBG_WARN(fmt, ...) \
        do { if (DEBUG_EN) fprintf(stderr, fmt,\
								 __VA_ARGS__); } while (0)
#endif

#if DEBUG_EXTRA
#define DBG_ERR(fmt, ...) \
        do { if (DEBUG_EN) fprintf(stderr, "ERROR : %s : %d : %s() : " fmt, __FILE__, \
                     	 	 	__LINE__, __func__, __VA_ARGS__); } while (0)
#else
#define DBG_ERR(fmt, ...) \
        do { if (DEBUG_EN) fprintf(stderr, fmt,\
								 __VA_ARGS__); } while (0)
#endif

#define SYS_LOG(fmt, ...) \
        do { if (DEBUG_EN) syslog(LOG_INFO, fmt, __VA_ARGS__); } while (0)

#define LOG(fmt, ...) \
        do { if (DEBUG_EN) syslog(LOG_INFO, fmt, __VA_ARGS__);\
                           fprintf(stderr, fmt,\
								 __VA_ARGS__); } while (0)

void init_logger();
void close_logger();

#endif /* PLATFORM_ONION_OMEGA2_UTILS_INC_DEBUGGER_H_ */
