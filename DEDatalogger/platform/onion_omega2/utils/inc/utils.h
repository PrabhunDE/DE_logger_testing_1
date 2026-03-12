/*
 * utils.h
 *
 *  Created on: 16-Aug-2021
 *      Author: innostech
 */

#ifndef PLATFORM_ONION_OMEGA2_UTILS_INC_UTILS_H_
#define PLATFORM_ONION_OMEGA2_UTILS_INC_UTILS_H_

#include <stdint.h>

#define IST_TO_UTC_OFFSET_IN_SEC		(330 * 60)


void replace_character(char *string_ptr,char replace_char,char replace_with);
void remove_character(char *string_ptr,char remove_char);
void replace_substring(char string[],char sub[],char new_str[]);
void change_time_from_utc_to_ist();
double modbus_get_double(const uint16_t *src);
void get_device_status(char *buffer);
long get_uptime();
void copy_file(const char *src, const char *dest);
void move_file(const char *src, const char *dest);
void delete_file(const char *filename);
void reboot(void);

#endif /* PLATFORM_ONION_OMEGA2_UTILS_INC_UTILS_H_ */
