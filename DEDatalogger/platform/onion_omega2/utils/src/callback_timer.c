/*
 * callback_timer.c
 *
 *  Created on: 10-Apr-2022
 *      Author: innostech
 */
#include <unistd.h>
#include <stdlib.h>
#include <errno.h>
#include <pthread.h>
#include <sys/time.h>
#include "../inc/debugger.h"
#include "../inc/callback_timer.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <stdbool.h>
#include <sys/time.h>
#include "../inc/callback_timer.h"
#include "../../platform/onion_omega2/utils/inc/debugger.h"

void *timer_fun(void * args)
{
	timer_cb_info_t *cb_info = args;
	sleep(cb_info->tv.tv_sec);
    usleep(cb_info->tv.tv_usec);
	cb_info->timer_cb(cb_info->args);
	free(cb_info);
	pthread_exit(NULL);
}

bool start_callback_timer(struct timeval tv, void (*timer_cb)(void *), void *args)
{
    int rc = 0;
	timer_cb_info_t *cb_info = NULL;
    pthread_t timer_id = 0;

	cb_info = (timer_cb_info_t*)malloc(sizeof(timer_cb_info_t));
	if(NULL != cb_info)
	{
		cb_info->timer_cb = timer_cb;
		cb_info->args = args;
		cb_info->tv.tv_sec = tv.tv_sec;
		cb_info->tv.tv_usec = tv.tv_usec;
		rc = pthread_create(&timer_id, NULL, timer_fun, (void *)cb_info);
		if(0 != rc)
		{
			LOG("%s\n", "Failed to start timer [errno : %d]");
            return false;
		}
		else
		{
			pthread_detach(timer_id);
		}
	}
    return true;
}
