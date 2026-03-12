/*
 * quectel.h
 *
 *  Created on: 16-Aug-2021
 *      Author: innostech
 */

#ifndef NETWORK_INC_QUECTEL_H_
#define NETWORK_INC_QUECTEL_H_

#include <stdint.h>
#include <stdbool.h>

#define GSM_BUF_SIZE						(2048)
#define QUECTEL_SIGNAL_STRENGTH_START_LOC   (5)
#define QUECTEL_SIGNAL_STRENGTH_SIZE        (7)
#define INIT_CMD_RETRY_COUNT				(3)
#define QL_SM_STATE_MAX_RETRY				(3)

#define QL_SMS_CHECK_INTERVAL				(15)

typedef enum ql_states_e
{
	QL_STATE_INIT = 0,
	QL_STATE_ATTACH_GPRS,
	QL_STATE_CONNECT_WIRELESS,
	QL_STATE_ATTACH_PDP,
	QL_STATE_SYNC_NTP,
	QL_STATE_DETACH_PDP,
	QL_STATE_SYNC_GPS,
	QL_STATE_CHECK_FOR_SMS,
	QL_STATE_WAIT_FOR_DATA,
	QL_STATE_SEND_DATA,
	QL_SM_STATE_RESTART_MODULE
}ql_states_t;

typedef struct ql_info_s
{
	ql_states_t ql_state;
	uint8_t ql_state_retry;
	uint8_t tx_ready;
	int16_t pending_sms_count;
	char apn[64];
	char ntp[64];
}ql_info_t;

typedef struct ql_sms_data_s
{
	uint8_t sms_id;
	char sms_status[16];
	char sender_number[32];
	char timestamp[32];
	char msg_payload[512];
}ql_sms_data_t;

bool start_gsm_comm_task();
bool send_data_to_server_via_gsm(char *data_to_send);

#endif /* NETWORK_INC_QUECTEL_H_ */
