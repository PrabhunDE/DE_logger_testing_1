/*
 * callback_timer.h
 *
 *  Created on: 10-Apr-2022
 *      Author: innostech
 */

#ifndef PLATFORM_ONION_OMEGA2_UTILS_INC_CALLBACK_TIMER_H_
#define PLATFORM_ONION_OMEGA2_UTILS_INC_CALLBACK_TIMER_H_

#include <sys/time.h>
#include <stdbool.h>

typedef struct timer_cb_info_s
{
	void (*timer_cb)(void *);
	void *args;
	struct timeval tv;
}timer_cb_info_t;

bool start_callback_timer(struct timeval tv, void (*timer_cb)(void *), void *args);

#endif /* PLATFORM_ONION_OMEGA2_UTILS_INC_CALLBACK_TIMER_H_ */
