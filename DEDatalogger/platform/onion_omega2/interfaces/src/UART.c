/*
 * UART.c
 *
 *  Created on: 01-Sep-2021
 *      Author: innostech
 */

#include <termios.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>
#include <stdbool.h>

#include "../inc/UART.h"
#include "../../utils/inc/debugger.h"

int fd_uart1 = 0;
int fd_uart2 = 0;
int fd_usb0 = 0;
int fd_usb1 = 0;
int fd_usb2 = 0;
int fd_usb3 = 0;

int uart_set_interface_attribs(int fd, int speed, int parity)
{
	struct termios tty;

	memset(&tty, 0, sizeof tty);

	if (tcgetattr(fd, &tty) != 0) {
		DBG_ERR("Status : %d from tcgetattr\n", errno);
		return -1;
	}

	cfsetospeed(&tty, speed);
	cfsetispeed(&tty, speed);

	tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;     // 8-bit chars
	tty.c_iflag &= ~IGNBRK;         				// disable break processing
	tty.c_lflag = 0;                				// no signaling chars, no echo,
													// no canonical processing
	tty.c_oflag = 0;                				// no remapping, no delays
	tty.c_cc[VMIN] = 0;            					// read doesn't block
	tty.c_cc[VTIME] = 5;            				// 0.5 seconds read timeout

	tty.c_iflag &= ~(IXON | IXOFF | IXANY); 		// shut off xon/xoff ctrl

	tty.c_cflag |= (CLOCAL | CREAD); 				// ignore modem controls,
									 	 	 	 	// enable reading
	tty.c_cflag &= ~(PARENB | PARODD);      		// shut off parity
	tty.c_cflag |= parity;
	tty.c_cflag &= ~CSTOPB;
	tty.c_cflag &= ~CRTSCTS;

	if (tcsetattr(fd, TCSANOW, &tty) != 0) {
		DBG_ERR("Status : %d from tcsetattr\n", errno);
		return -1;
	}

	return 0;
}


int uart_set_blocking(int fd, int should_block)
{
	struct termios tty;

	memset(&tty, 0, sizeof tty);

	if (tcgetattr(fd, &tty) != 0) {
		DBG_ERR("Status : %d from tcgetattr\n", errno);
		return -1;
	}

	tty.c_cc[VMIN] = should_block ? 1 : 0;
	tty.c_cc[VTIME] = 5;            // 0.5 seconds read timeout

	if (tcsetattr(fd, TCSANOW, &tty) != 0) {
		DBG_ERR("Err No. : %d, error setting term attributes\n", errno);
		return -1;
	}

	return 0;
}

bool uart_open_port(char *portname, int *uart_fd, int baud_rate, uint8_t is_blocking)
{
	*uart_fd = open(portname, O_RDWR | O_NOCTTY | O_SYNC);
	if (*uart_fd < 0) {
		DBG_ERR("Err No. : %d, Port open error\n", errno);
		perror("Open:");
		return false;
	}

	uart_set_interface_attribs(*uart_fd, baud_rate/*B9600*/, 0);
	uart_set_blocking(*uart_fd, is_blocking);

	return true;
}

bool uart_close_port(int *uart_fd)
{
	close(*uart_fd);

	return true;
}

bool uart_read(int fd, uint8_t * buffer, int *length)
{
	int data_len = 0;

	memset(buffer, 0, *length);
	data_len = read(fd, buffer, *length);

	//DBG_INFO("Read len : %d\n", data_len);

	if(data_len == *length)
		return true;
	else
		return false;
}

bool uart_write(int fd, uint8_t * buffer, int length)
{
	write(fd, buffer, length);

	usleep(100 * 1000);

	return true;
}
