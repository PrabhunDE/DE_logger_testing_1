/*
 * rs232.h
 *
 *  Created on: 11-Apr-2022
 *      Author: innostech
 */

#ifndef RS232_INC_RS232_H_
#define RS232_INC_RS232_H_

#include <pthread.h>
#include <stdbool.h>

#define RS232_READ_BUFF_SIZE                    (524288) //512KB 

extern pthread_mutex_t rs232_data_mutex;
extern char *rs232_temp_buff;
extern bool data_copied;

bool start_rs232_thread(int *fd_rs232);

#endif /* RS232_INC_RS232_H_ */
