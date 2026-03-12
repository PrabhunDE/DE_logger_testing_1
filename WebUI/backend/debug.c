/*
 * mb_read_write.c
 *
 *  Created on: 19-Apr-2022
 *      Author: innostech
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

int getpidof(char *process_name)
{
    FILE *fp = NULL;
    char cmd[64] = { 0 };
    int pid = 0;
    sprintf(cmd, "pidof %s", process_name);
    fp = popen(cmd, "r");
    if(NULL != fp)
    {
        fscanf(fp, "%d", &pid);
        if(pid > 0)
        {
            return pid;
        }
    }
    return -1;
}

int main()
{
    FILE *fp = NULL;
    char *line = NULL;
    size_t len = 0;
    int pid = 0;
    char pid_str[16] = { 0 };

    printf("%s%c%c\n","Content-Type:text/plain;charset=iso-8859-1",13,10);
    fp = popen("logread", "r");

    if(NULL != fp)
    {
        pid = getpidof("DEDatalogger");
        if(-1 != pid)
        {
            printf("[ Application is running with PID : %d ]\n", pid);
            sprintf(pid_str, "%d", pid);
            while(!feof(fp))
            {
                while(getline(&line,&len,fp) != EOF)
                {
                    if((NULL != strstr(line, "ISTDatalogger")) && (NULL != strstr(line, pid_str)))
                    {
                        printf("%s", line);
                    }
                }
            }
        }
        else
        {
            printf("Application is not running!");
        }
        pclose(fp);
    }
    else
    {
        printf("popen() failed\n");
    }
}