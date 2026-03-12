/*
 * debugger.c
 *
 *  Created on: 16-Aug-2021
 *      Author: innostech
 */

#include "../inc/debugger.h"

void init_logger()
{
    setlogmask(LOG_UPTO (LOG_DEBUG));
    openlog("ISTDatalogger  ", LOG_CONS | LOG_PID | LOG_NDELAY, LOG_USER);
}

void close_logger()
{
    closelog();
}




