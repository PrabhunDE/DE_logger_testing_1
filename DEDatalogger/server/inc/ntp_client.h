/*
 * ntp_client.h
 *
 *  Created on: 03-Feb-2022
 *      Author: innostech
 */

#ifndef SERVER_INC_NTP_CLIENT_H_
#define SERVER_INC_NTP_CLIENT_H_

#include <stdint.h>

#define NTP_TIMESTAMP_DELTA                 (2208988800ull)
#define NTP_PORT                            (123)

typedef struct ntp_packet_s
{
    uint8_t livnmode;
    uint8_t stratum;
    uint8_t poll;
    uint8_t precision;
    uint32_t round_trip_delay; 
    uint32_t max_err; 
    uint32_t ref_id; 
    uint64_t reference_timestamp;
    uint64_t origin_tiimestamp;
    uint64_t recv_timestamp;
    uint64_t transmit_timestamp;
}ntp_packet_t;

bool sync_time_from_ntp(char *ntp_server, char *tz);

#endif /* SERVER_INC_NTP_CLIENT_H_ */
