/*
 * JSON.c
 *
 *  Created on: 03-Sep-2021
 *      Author: innostech
 */

#include <stdlib.h>
#include <time.h>
#include "../inc/JSON.h"
#include "../../platform/onion_omega2/utils/inc/cJSON.h"

/**
 * @brief Round timestamp to nearest sampling interval boundary
 * For 5-min interval: rounds to :00, :05, :10, :15, etc.
 * For 1-min interval: rounds to :00, :01, :02, :03, etc.
 * @param timestamp Unix timestamp
 * @param interval Sampling interval in seconds
 * @return Rounded timestamp aligned to interval boundary
 */
static time_t round_timestamp_to_interval(time_t timestamp, uint32_t interval)
{
    /* Round down to nearest interval boundary
     * Example: timestamp=16:51:52, interval=300 (5 min)
     * Result: (16:51:52 / 300) * 300 = 16:50:00
     */
    if(interval == 0)
    {
        /* Fallback to 60 seconds if interval is invalid */
        interval = 60;
    }
    return (timestamp / interval) * interval;
}

#ifdef JSON_TYPE_INDIVIDUAL
char json_buffer[NUMBER_OF_JSON][MAX_JSON_LEN] = { 0 };
#else
char json_buffer[MAX_JSON_LEN];
#endif

char *cjson_buffer = NULL;

#ifdef JSON_TYPE_INDIVIDUAL
void clear_json_array()
{
    uint8_t i = 0;
    while(i < NUMBER_OF_JSON)
    {
        memset(json_buffer[i++], 0, MAX_JSON_LEN);
    }
}

void stringify_json(cJSON *root, uint8_t json_index)
{
    cjson_buffer = cJSON_Print(root);
    strncpy(json_buffer[json_index], cjson_buffer, MAX_JSON_LEN);
    json_buffer[json_index][MAX_JSON_LEN - 1] = '\0';
    DBG_PRINT("[JSON Size : %d bytes]\n", strlen(json_buffer[json_index]));
    DBG_PRINT("%s\n\n", json_buffer[json_index]);
}

bool build_json()
{
	char temp_buff[128] = { 0 };
	char timezone_str[32] = { 0 };
    uint8_t i = 0;
    uint8_t j = 0;
    cJSON *root = cJSON_CreateObject();
    cJSON *mb_slave_data = NULL;
    cJSON *mb_device = NULL;
    clear_json_array();

    pthread_mutex_lock(&datalogger_data_mutex);
    if(NULL != root)
    {
        cJSON_AddNumberToObject(root, "time", round_timestamp_to_interval(time(NULL), device_conf.device_settings.sampling_interval));
        
        /* Add timezone information to JSON */
        if (strlen(device_conf.ntp_conf.timezone) > 0)
        {
            int tz_hour = 0, tz_min = 0;
            if (sscanf(device_conf.ntp_conf.timezone, "(UTC%d:%d)", &tz_hour, &tz_min) >= 1)
            {
                if (tz_hour >= 0)
                {
                    snprintf(timezone_str, sizeof(timezone_str), "UTC+%d:%02d", tz_hour, tz_min);
                }
                else
                {
                    snprintf(timezone_str, sizeof(timezone_str), "UTC%d:%02d", tz_hour, tz_min);
                }
            }
            else
            {
                strncpy(timezone_str, "UTC+0:00", sizeof(timezone_str));
            }
            cJSON_AddStringToObject(root, "timezone", timezone_str);
            cJSON_AddStringToObject(root, "timezone_full", device_conf.ntp_conf.timezone);
        }
        else
        {
            cJSON_AddStringToObject(root, "timezone", "UTC+0:00");
        }
        
        cJSON_AddStringToObject(root, "device", device_conf.device_settings.device_id);
        memset(temp_buff, 0, sizeof(temp_buff));
        sprintf(temp_buff, "%0.2f", (float)(datalogger_data.analog_ch_data.f_ch0_value));
        if(0 == strcmp(device_conf.analog_conf.status_ch0, "enable"))
        {
            cJSON_AddStringToObject(root, "analog_ch0", temp_buff);
        }

        memset(temp_buff, 0, sizeof(temp_buff));
        sprintf(temp_buff, "%0.2f", (float)(datalogger_data.analog_ch_data.f_ch1_value));
        if(0 == strcmp(device_conf.analog_conf.status_ch1, "enable"))
        {
            cJSON_AddStringToObject(root, "analog_ch1", temp_buff);
        }

        memset(temp_buff, 0, sizeof(temp_buff));
        sprintf(temp_buff, "%0.2f", (float)(datalogger_data.analog_ch_data.ch2_current));
        if(0 == strcmp(device_conf.analog_conf.status_ch2, "enable"))
        {
            cJSON_AddStringToObject(root, "4-20mA", temp_buff);
        }

        if(0 == strcmp(device_conf.peripheral_conf.dig_ch0_status, "enable"))
        {
            cJSON_AddNumberToObject(root, "digital_ch0", !datalogger_data.digital_input_data.ch0_value);
        }
        if(0 == strcmp(device_conf.peripheral_conf.dig_ch1_status, "enable"))
        {
            cJSON_AddNumberToObject(root, "digital_ch1", !datalogger_data.digital_input_data.ch1_value);
        }

        stringify_json(root, 0);
        cJSON_Delete(root);
    }

    while(i < MAX_MB_SLAVE_PER_DEVICE)
    {
        root = cJSON_CreateObject();
        if(NULL != root)
        {
            cJSON_AddNumberToObject(root, "time", round_timestamp_to_interval(time(NULL), device_conf.device_settings.sampling_interval));
            cJSON_AddStringToObject(root, "device", device_conf.device_settings.device_id);
            if((NULL == device_conf.mb_slave_info[i]) || (NULL == datalogger_data.mb_slave_data[i]))
            {
                i++;
                continue;
            }
            j = 0;
            cJSON_AddItemToObject(root, "modbus_slave_data", mb_slave_data = cJSON_CreateObject());
            cJSON_AddItemToObject(mb_slave_data, device_conf.mb_slave_info[i]->comm_info.device_id, mb_device = cJSON_CreateObject());
            cJSON_AddNumberToObject(mb_device, "slave_id", device_conf.mb_slave_info[i]->comm_info.slave_id);
            while(j < MAX_PARAM_PER_MB_SLAVE)
            {
                if((NULL == device_conf.mb_slave_info[i]->reg_info[j]) ||
                        NULL == datalogger_data.mb_slave_data[i]->value[j])
                {
                    j++;
                    continue;
                }

                if(INT16 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
                {
                    cJSON_AddNumberToObject(mb_device, device_conf.mb_slave_info[i]->reg_info[j]->param_name,
                            *(int16_t *)datalogger_data.mb_slave_data[i]->value[j]);
                }
                else if(INT32 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
                {
                    cJSON_AddNumberToObject(mb_device, device_conf.mb_slave_info[i]->reg_info[j]->param_name,
                            *(int32_t *)datalogger_data.mb_slave_data[i]->value[j]);
                }
                else if(INT64 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
                {
                    cJSON_AddNumberToObject(mb_device, device_conf.mb_slave_info[i]->reg_info[j]->param_name,
                            *(int64_t *)datalogger_data.mb_slave_data[i]->value[j]);
                }
                else if(FLOAT32 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
                {
                    memset(temp_buff, 0, sizeof(temp_buff));
                    sprintf(temp_buff, "%0.2f", *(float *)datalogger_data.mb_slave_data[i]->value[j]);
                    cJSON_AddStringToObject(mb_device, device_conf.mb_slave_info[i]->reg_info[j]->param_name,
                            temp_buff);
                }
                else if(FLOAT64 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
                {
                    memset(temp_buff, 0, sizeof(temp_buff));
                    sprintf(temp_buff, "%0.2f", *(double *)datalogger_data.mb_slave_data[i]->value[j]);
                    cJSON_AddStringToObject(mb_device, device_conf.mb_slave_info[i]->reg_info[j]->param_name,
                            temp_buff);
                }
                else if(UINT16 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
                {
                    cJSON_AddNumberToObject(mb_device, device_conf.mb_slave_info[i]->reg_info[j]->param_name,
                            *(uint16_t *)datalogger_data.mb_slave_data[i]->value[j]);
                }
                else
                {
                    //Default
                    cJSON_AddNumberToObject(mb_device, device_conf.mb_slave_info[i]->reg_info[j]->param_name,
                            *(uint16_t *)datalogger_data.mb_slave_data[i]->value[j]);
                }

                j++;    
            }
            stringify_json(root, ++i);
            cJSON_Delete(root);
        }
    }
    pthread_mutex_unlock(&datalogger_data_mutex);
    return true;
}
#else
bool build_json(void)
{
	int i = 0;
	int j = 0;
	char temp_buff[128] = { 0 };
	char timezone_str[32] = { 0 };

    cJSON *root = cJSON_CreateObject();
    cJSON *mb_slave_data = NULL;
    cJSON *mb_device[MAX_MB_SLAVE_PER_DEVICE] = { NULL };

    cJSON_AddNumberToObject(root, "time", round_timestamp_to_interval(time(NULL), device_conf.device_settings.sampling_interval));
    
    /* Add timezone information to JSON */
    if (strlen(device_conf.ntp_conf.timezone) > 0)
    {
        /* Extract timezone offset from format like "(UTC+5:30) India" */
        int tz_hour = 0, tz_min = 0;
        if (sscanf(device_conf.ntp_conf.timezone, "(UTC%d:%d)", &tz_hour, &tz_min) >= 1)
        {
            if (tz_hour >= 0)
            {
                snprintf(timezone_str, sizeof(timezone_str), "UTC+%d:%02d", tz_hour, tz_min);
            }
            else
            {
                snprintf(timezone_str, sizeof(timezone_str), "UTC%d:%02d", tz_hour, tz_min);
            }
        }
        else
        {
            strncpy(timezone_str, "UTC+0:00", sizeof(timezone_str));
        }
        cJSON_AddStringToObject(root, "timezone", timezone_str);
        cJSON_AddStringToObject(root, "timezone_full", device_conf.ntp_conf.timezone);
    }
    else
    {
        cJSON_AddStringToObject(root, "timezone", "UTC+0:00");
    }
    
    cJSON_AddStringToObject(root, "device", device_conf.device_settings.device_id);
    pthread_mutex_lock(&datalogger_data_mutex);
#if ENABLE_TEMPERATURE
    sprintf(temp_buff, "%0.2f", (float)((datalogger_data.analog_ch_data.ch3_value - 500.0) / 10.0));
    cJSON_AddStringToObject(root, "temperature", temp_buff);
#endif

    memset(temp_buff, 0, sizeof(temp_buff));
    sprintf(temp_buff, "%0.2f", (float)(datalogger_data.analog_ch_data.f_ch0_value));
    if(0 == strcmp(device_conf.analog_conf.status_ch0, "enable"))
    {
    	cJSON_AddStringToObject(root, "analog_ch0", temp_buff);
    }

    memset(temp_buff, 0, sizeof(temp_buff));
    sprintf(temp_buff, "%0.2f", (float)(datalogger_data.analog_ch_data.f_ch1_value));
    if(0 == strcmp(device_conf.analog_conf.status_ch1, "enable"))
    {
    	cJSON_AddStringToObject(root, "analog_ch1", temp_buff);
    }

    memset(temp_buff, 0, sizeof(temp_buff));
    sprintf(temp_buff, "%0.2f", (float)(datalogger_data.analog_ch_data.ch2_current));
    if(0 == strcmp(device_conf.analog_conf.status_ch2, "enable"))
    {
    	cJSON_AddStringToObject(root, "4-20mA", temp_buff);
    }

    if(0 == strcmp(device_conf.peripheral_conf.dig_ch0_status, "enable"))
    {
        cJSON_AddNumberToObject(root, "digital_ch0", !datalogger_data.digital_input_data.ch0_value);
    }
    if(0 == strcmp(device_conf.peripheral_conf.dig_ch1_status, "enable"))
    {
        cJSON_AddNumberToObject(root, "digital_ch1", !datalogger_data.digital_input_data.ch1_value);
    }

#ifdef ENABLE_RS232
    cJSON_AddStringToObject(root, "rs232", (const char *)datalogger_data.rs232_data.rs232_data_buff);
#endif

    cJSON_AddItemToObject(root, "modbus_slave_data", mb_slave_data = cJSON_CreateObject());

    while(i < MAX_MB_SLAVE_PER_DEVICE)
    {
        if((NULL == device_conf.mb_slave_info[i]) || (NULL == datalogger_data.mb_slave_data[i]))
        {
        	i++;
        	continue;
        }

    	cJSON_AddItemToObject(mb_slave_data, device_conf.mb_slave_info[i]->comm_info.device_id,
    			mb_device[i] = cJSON_CreateObject());

        cJSON_AddNumberToObject(mb_device[i], "slave_id", device_conf.mb_slave_info[i]->comm_info.slave_id);

        j = 0;

        while(j < MAX_PARAM_PER_MB_SLAVE)
        {
            if((NULL == device_conf.mb_slave_info[i]->reg_info[j]) ||
            		NULL == datalogger_data.mb_slave_data[i]->value[j])
            {
            	j++;
            	continue;
            }
            char reg_address[64] = { 0 };
            sprintf(reg_address, "%d", device_conf.mb_slave_info[i]->reg_info[j]->starting_address);

            if(INT16 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
            {
                cJSON_AddNumberToObject(mb_device[i], reg_address,
                 		*(int16_t *)datalogger_data.mb_slave_data[i]->value[j]);
            }
            else if(UINT16 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
            {
                cJSON_AddNumberToObject(mb_device[i], reg_address,
                 		*(uint16_t *)datalogger_data.mb_slave_data[i]->value[j]);
            }
            else if(INT32 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
            {
                cJSON_AddNumberToObject(mb_device[i], reg_address,
                 		*(int32_t *)datalogger_data.mb_slave_data[i]->value[j]);
            }
            else if(INT64 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
            {
                cJSON_AddNumberToObject(mb_device[i], reg_address,
                 		*(int64_t *)datalogger_data.mb_slave_data[i]->value[j]);
            }
            else if(FLOAT32 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
            {
                memset(temp_buff, 0, sizeof(temp_buff));
                sprintf(temp_buff, "%0.2f", *(float *)datalogger_data.mb_slave_data[i]->value[j]);
                cJSON_AddStringToObject(mb_device[i], reg_address,
                		temp_buff);
            }
            else if(FLOAT64 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
            {
                memset(temp_buff, 0, sizeof(temp_buff));
                sprintf(temp_buff, "%0.2f", *(double *)datalogger_data.mb_slave_data[i]->value[j]);
                cJSON_AddStringToObject(mb_device[i], reg_address,
                		temp_buff);
            }
            else
            {
            	//Default
                cJSON_AddNumberToObject(mb_device[i], reg_address,
                   		*(uint16_t *)datalogger_data.mb_slave_data[i]->value[j]);
            }

            j++;
        }

        i++;
    }
    pthread_mutex_unlock(&datalogger_data_mutex);

    cjson_buffer = cJSON_Print(root);
    if (cjson_buffer == NULL)
    {
        cJSON_Delete(root);
        return false;
    }

    memset(json_buffer, 0, sizeof(json_buffer));
    if (strlen(cjson_buffer) >= sizeof(json_buffer))
    {
        /* Buffer too small: copy what fits and ensure null-terminated */
        strncpy(json_buffer, cjson_buffer, sizeof(json_buffer) - 1);
        json_buffer[sizeof(json_buffer) - 1] = '\0';
    }
    else
    {
        strncpy(json_buffer, cjson_buffer, strlen(cjson_buffer) + 1);
    }
    free(cjson_buffer);

    LOG("%s\n\n", json_buffer);
    DBG_PRINT("JSON size : %d bytes\n", strlen(json_buffer));

    cJSON_Delete(root);

	return true;
}
#endif