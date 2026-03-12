/*
 * ntp_client.c
 *
 *  Created on: 03-Feb-2022
 *      Author: innostech
 */

#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <netdb.h>
#include "../inc/ntp_client.h"
#include "../../app/inc/core.h"
#include "../../platform/onion_omega2/utils/inc/debugger.h"

static bool get_utc_from_ntp_server(char *server_name, struct tm *utc_time)
{
    struct sockaddr_in serv_addr;
    struct hostent *server;
    int sockfd;
    ntp_packet_t ntp_packet = { 0 };
    ntp_packet.livnmode = 0x1b;
    sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if(-1 == sockfd)
    {
        DBG_ERR("%s\n", "Failed to open socket for NTP connection");
        return false;
    }

    int flags = fcntl(sockfd, F_GETFL);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);

    server = gethostbyname(server_name);
    if(NULL == server)
    {
        DBG_ERR("%s\n", "Failed to resolve NTP server hostname");
        return false;
    }

    bzero((char*)&serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    bcopy((char*)server->h_addr, (char*)&serv_addr.sin_addr.s_addr, server->h_length);
    serv_addr.sin_port = htons(NTP_PORT);

    if(connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr )) < 0)
    {
        DBG_ERR("%s\n", "Failed to connect to the NTP server");
        return false;
    }

    uint8_t retry = 3;
    while(retry--)
    {
        if(write( sockfd, (char*)&ntp_packet, sizeof(ntp_packet_t)) > 0)
        {
            sleep(2);
            if(read(sockfd, (char*)&ntp_packet, sizeof(ntp_packet_t)) > 0)
            {
                ntp_packet.transmit_timestamp = ntohl(ntp_packet.transmit_timestamp);
                time_t transmit_time = (time_t)(ntp_packet.transmit_timestamp - NTP_TIMESTAMP_DELTA );
                struct tm* ntp_time = gmtime(&transmit_time);
                memcpy(utc_time, ntp_time, sizeof(struct tm));
                return true;
            }
        }
    }

    return false;
}

bool sync_time_from_ntp(char *ntp_server, char *tz)
{
    struct tm rtc_time = { 0 };
    char cmd[128] = { 0 };
    LOG("Syncing time from NTP server : %s\n", ntp_server);
    if(!get_utc_from_ntp_server(ntp_server, &rtc_time))
    {
        return false;
    }

    LOG("Received time from NTP server : %d-%d-%d %d:%d:%d UTC\n", rtc_time.tm_year + 1900, rtc_time.tm_mon + 1,
                                        rtc_time.tm_mday, rtc_time.tm_hour, rtc_time.tm_min, rtc_time.tm_sec);

    /*Converting UTC to Localtime*/
    time_t utc_time = mktime(&rtc_time);
    time_t local_time = convert_utc_to_localtime(utc_time);
    struct tm *local_tm_info = localtime(&local_time);

    DBG_PRINT("\nTime converted to Local time -> %d-%d-%d %d:%d:%d\n", local_tm_info->tm_year + 1900,
            local_tm_info->tm_mon + 1, local_tm_info->tm_mday, local_tm_info->tm_hour, local_tm_info->tm_min, local_tm_info->tm_sec);

    sprintf(cmd, "date --set \"%d-%d-%d %d:%d:%d\"", local_tm_info->tm_year + 1900, local_tm_info->tm_mon + 1,
            local_tm_info->tm_mday, local_tm_info->tm_hour, local_tm_info->tm_min, local_tm_info->tm_sec);
    LOG("Setting system time -> %s\n", cmd);
    system(cmd);
    /*set the time in external RTC also*/
    mcp7940_time_t mcp7940_time = {
        .year = local_tm_info->tm_year + 1900,
        .month = local_tm_info->tm_mon + 1,
        .day = local_tm_info->tm_mday,
        .hour = local_tm_info->tm_hour,
        .min = local_tm_info->tm_min,
        .sec = local_tm_info->tm_sec
    };

    if(!set_time_in_external_rtc(mcp7940_time))
    {
        DBG_ERR("%s\n", "Failed to set time in external RTC");
    }

    return true;
}