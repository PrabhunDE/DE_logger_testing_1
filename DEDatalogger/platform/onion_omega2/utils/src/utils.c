/*
 * utils.c
 *
 *  Created on: 16-Aug-2021
 *      Author: innostech
 */
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>
#include <sys/sysinfo.h>
#include <errno.h>
#include "../inc/utils.h"

void copy_file(const char *src, const char *dest)
{
	char cmd[256] = { 0 };
	sprintf(cmd, "cp %s %s", src, dest);
	system(cmd);
}

void move_file(const char *src, const char *dest)
{
	char cmd[256] = { 0 };
	sprintf(cmd, "mv %s %s", src, dest);
	system(cmd);
}

void delete_file(const char *filename)
{
	char cmd[256] = { 0 };
	sprintf(cmd, "rm %s", filename);
	system(cmd);
}

void reboot(void)
{
	system("reboot");
}

long get_uptime()
{
    struct sysinfo s_info;
    sysinfo(&s_info);
    return s_info.uptime;
}

/**
 * @brief Get the device status
 * 
 * @param buffer 
 */
void get_device_status(char *buffer)
{
	sprintf(buffer, "Status  : Running\nUptime  : %ld Sec\n",
			get_uptime());

} 

double modbus_get_double(const uint16_t *src)
{
    double f;
    uint64_t i;

    i = (((uint64_t)src[3]) << 48) + (((uint64_t)src[2]) << 32) + (((uint64_t)src[1]) << 16) + src[0];

    memcpy(&f, &i, sizeof(double));

    return f;
}

void change_time_from_utc_to_ist()
{
	struct timeval current_time;
	struct timeval new_time;
	gettimeofday(&current_time, NULL);
	new_time.tv_sec = current_time.tv_sec + IST_TO_UTC_OFFSET_IN_SEC;
	new_time.tv_usec = 0;
	if(-1 == settimeofday(&new_time, NULL))
	{

	}
}

void replace_substring(char string[],char sub[],char new_str[])
{
	int stringLen,subLen,newLen;
	int i=0,j,k;
	int flag=0,start,end;
	stringLen=strlen(string);
	subLen=strlen(sub);
	newLen=strlen(new_str);

	for(i=0;i<stringLen;i++)
	{
		flag=0;
		start=i;
		for(j=0;string[i]==sub[j];j++,i++)
		if(j==subLen-1)
		flag=1;
		end=i;
		if(flag==0)
		i-=j;
		else
		{
			for(j=start;j<end;j++)
			{
				for(k=start;k<stringLen;k++)
				string[k]=string[k+1];
				stringLen--;
				i--;
			}

			for(j=start;j<start+newLen;j++)
			{
				for(k=stringLen;k>=j;k--)
				string[k+1]=string[k];
				string[j]=new_str[j-start];
				stringLen++;
				i++;
			}
		}
	}
}

void replace_character(char *string_ptr,char replace_char,char replace_with)
{
	int i;
  	for(i = 0; i <= strlen(string_ptr); i++)
  	{
  		if(*(string_ptr + i) == replace_char)
		{
  			*(string_ptr + i) = replace_with;
 		}
	}
}

void remove_character(char *string_ptr,char remove_char)
{

    int ptr_index1 = 0;
    int ptr_index2 = 0;

    if (string_ptr == NULL)
      return;

    while (string_ptr[ptr_index1] != '\0') {

        if (string_ptr[ptr_index1] != remove_char)
        	string_ptr[ptr_index2++] = string_ptr[ptr_index1];
          ptr_index1++;
    }
    string_ptr[ptr_index2] = '\0';

}
