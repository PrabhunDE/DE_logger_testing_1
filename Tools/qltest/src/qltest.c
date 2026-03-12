/*
 ============================================================================
 Name        : qltest.c
 Author      : innostech
 Version     :
 Copyright   : Your copyright notice
 Description : Hello World in C, Ansi-style
 ============================================================================
 */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <fcntl.h>
#include <termios.h>
#include <string.h>
#include <unistd.h>

#define GSM_BUF_SIZE		4096

static int ql_fd;

int uart_set_interface_attribs(int fd, int speed, int parity)
{
	struct termios tty;

	memset(&tty, 0, sizeof tty);

	if (tcgetattr(fd, &tty) != 0)
	{
		printf("Status : %d from tcgetattr\n", errno);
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

	if (tcsetattr(fd, TCSANOW, &tty) != 0)
	{
		printf("Status : %d from tcsetattr\n", errno);
		return -1;
	}

	return 0;
}


int uart_set_blocking(int fd, int should_block)
{
	struct termios tty;

	memset(&tty, 0, sizeof tty);

	if (tcgetattr(fd, &tty) != 0)
	{
		printf("Status : %d from tcgetattr\n", errno);
		return -1;
	}

	tty.c_cc[VMIN] = should_block ? 1 : 0;
	tty.c_cc[VTIME] = 5;            // 0.5 seconds read timeout

	if (tcsetattr(fd, TCSANOW, &tty) != 0)
	{
		printf("Err No. : %d, error setting term attributes\n", errno);
		return -1;
	}

	return 0;
}

bool open_uart_port(char *portname)
{
	ql_fd = open(portname, O_RDWR | O_NOCTTY | O_SYNC);
	if (ql_fd < 0)
	{
		printf("Err No. : %d, Port open error\n", errno);
		perror("Open:");
		return false;
	}

	uart_set_interface_attribs(ql_fd, B115200, 0);
	uart_set_blocking(ql_fd, 0);
	return true;
}

/**
 * @brief:function to send a command to quectel module
 * @param:char *command:command string
 * uint16_t len:length of command
 * @retval:boolean
 */
bool send_command(char *command, uint16_t len)
{
	if(-1 == write(ql_fd, command, len))
	{
		return false;
	}

	return true;
}

/**
 * @brief:function to receive data from quectel module
 * @param:char *rx_data : pointer to receive buffer
 * char *resp_expctd : expected data from quectel
 * int timeout : timeout value in Milliseconds
 */
bool recv_responce(char *rx_data, char *resp_expctd, int timeout)
{
	uint8_t count = 0;
	uint8_t read_count = 0;

	timeout /= 100;

	memset(rx_data, 0, GSM_BUF_SIZE);

	while(read_count < (GSM_BUF_SIZE - 1))
	{

		read_count += read(ql_fd, (char*)rx_data + read_count, 128);

		if(NULL != strstr((char *)rx_data, resp_expctd))
		{
			return true;
		}

		usleep(100000);
		count++;

		if (count >= timeout)
		{
			break;
		}

	}

	return false;
}

/**
 * @brief:function to execute an AT command through UART
 * @param:command:AT command
 * response:pointer to store expected response
 * resp_data:pointer to store actual response
 * response_wait:timeout in Milliseconds
 * @retval:true/false
 */
bool execute_at_command(char *command, char *rsp_expctd,char *rsp_rcvd, uint16_t timeout)
{
	uint8_t retry = 0;
	bool status = false;

	while(retry < 3)
	{
		if(send_command(command, strlen(command)))
		{
			if(recv_responce(rsp_rcvd, rsp_expctd, timeout))
			{
				status = true;
				break;
			}
		}
		retry++;
	}

	if(strlen(rsp_rcvd) > 0)
	{
		printf("%s\n",rsp_rcvd);
	}

	return status;
}

int main(int argc, char **argv)
{
	char command[128] = { 0 };
	char response[GSM_BUF_SIZE] = { 0 };

	if(argc < 2)
	{
		printf("Usage : qltest <quectel UART device>, example : qltest /dev/ttyUSB0\n");
		return 0;
	}

	if(open_uart_port(argv[1]))
	{
		do
		{
			memset(command, 0, sizeof(command));
			memset(response, 0, sizeof(response));
			printf("cmd-to-ql-:~#");
			fflush(stdout);
			gets(command);
			if(strlen(command) > 0)
			{
				strcat(command, "\r\n");
				execute_at_command(command, "***", response, 100);
			}
		}while(true);
	}


	return 0;
}

