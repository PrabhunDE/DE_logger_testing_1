/*
 * UART.h
 *
 *  Created on: 01-Sep-2021
 *      Author: innostech
 */

#ifndef PLATFORM_ONION_OMEGA2_INTERFACES_INC_UART_H_
#define PLATFORM_ONION_OMEGA2_INTERFACES_INC_UART_H_

#include <termios.h>
#include <stdint.h>
#include <stdbool.h>

#define UART0_DEV_NAME	"/dev/ttyS0"
#define UART1_DEV_NAME	"/dev/ttyS1"
#define UART2_DEV_NAME	"/dev/ttyS2"
#define USB0_DEV_NAME	"/dev/ttyUSB0"
#define USB1_DEV_NAME	"/dev/ttyUSB1"
#define USB2_DEV_NAME	"/dev/ttyUSB2"
#define USB3_DEV_NAME	"/dev/ttyUSB3"

#define UART0_BAUD_RATE	B9600
#define UART1_BAUD_RATE	B9600
#define UART2_BAUD_RATE	B115200
#define USB0_BAUD_RATE	B9600
#define USB1_BAUD_RATE	B9600
#define USB2_BAUD_RATE	B9600
#define USB3_BAUD_RATE	B9600

#define UART_MODE_BLOCKING		1
#define UART_MODE_NONBLOCKING	0

#define UART0_MODE	UART_MODE_NONBLOCKING
#define UART1_MODE	UART_MODE_NONBLOCKING
#define UART2_MODE	UART_MODE_NONBLOCKING
#define USB0_MODE	UART_MODE_NONBLOCKING
#define USB1_MODE	UART_MODE_NONBLOCKING
#define USB2_MODE	UART_MODE_NONBLOCKING
#define USB3_MODE	UART_MODE_NONBLOCKING

extern int fd_uart0;
extern int fd_uart1;
extern int fd_uart2;
extern int fd_usb0;
extern int fd_usb1;
extern int fd_usb2;
extern int fd_usb3;

int uart_set_interface_attribs(int fd, int speed, int parity);
int uart_set_blocking(int fd, int should_block);
bool uart_open_port(char *portname, int *uart_fd, int baud_rate, uint8_t is_blocking);
bool uart_close_port(int *uart_fd);
bool uart_read(int fd, uint8_t * buffer, int *length);
bool uart_write(int fd, uint8_t * buffer, int length);

#endif /* PLATFORM_ONION_OMEGA2_INTERFACES_INC_UART_H_ */
