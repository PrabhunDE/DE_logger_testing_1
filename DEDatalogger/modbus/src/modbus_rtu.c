/*
 * modbus_rtu.c
 *
 *  Created on: 20-Aug-2021
 *      Author: innostech
 */

#include <modbus.h>
#include <pthread.h>
#include "../../app/inc/core.h"
#include "../inc/modbus_rtu.h"

/*Multiple threads may try to access modbus line at same time. The bus should be protected by this mutex*/
pthread_mutex_t modbus_line_mutex = PTHREAD_MUTEX_INITIALIZER;

void switch_modbus_rtu_channel(modbus_bus_t modbus_bus)
{
	if(RTU_RS232 == modbus_bus)
	{
		SET_GPIO_VALUE(MODBUS_RTU_MUX_PIN, GPIO_VAL_0);
	}
	else if(RTU_RS485 == modbus_bus)
	{
		SET_GPIO_VALUE(MODBUS_RTU_MUX_PIN, GPIO_VAL_1);
	}
	else
	{

	}
	sleep(1); //MUX switch interval
}

int8_t get_reg_count_from_data_type(mb_data_type_t data_type)
{
	int8_t reg_count =0;
	switch(data_type)
	{
	case INT16:
	case UINT16:
	{
		reg_count = 1;
		break;
	}
	case INT32:
	{
		reg_count = 2;
		break;
	}
	case INT64:
	{
		reg_count = 4;
		break;
	}
	case FLOAT32:
	{
		reg_count = 2;
		break;
	}
	case FLOAT64:
	{
		reg_count = 4;
		break;
	}
	default :
	{
		DBG_ERR("%s\n", "Invalid data type");
		break;
	}
	}
	return reg_count;
}

bool read_data_from_slave(mb_slave_info_t *mb_slave_info, mb_slaves_data_t *data_out)
{
	modbus_t *mb;
	char parity;
	int rc;
	uint16_t rxBuff[32] = { 0 };
	int i = 0;

#if 0
	if(RTU_RS232 == mb_slave_info->comm_info.modbus_bus)
	{
		DBG_INFO("%s\n", "\nSwitching channel for RS232");
		switch_modbus_rtu_channel(RTU_RS232);
	}
	else if(RTU_RS485 == mb_slave_info->comm_info.modbus_bus)
	{
		DBG_INFO("%s\n", "\nSwitching channel for RS485");
		switch_modbus_rtu_channel(RTU_RS485);
	}
	else
	{
		DBG_INFO("%s\n", "\nUnknown modbus channel");
	}
#endif 

	pthread_mutex_lock(&modbus_line_mutex);
	DBG_INFO("Connecting to slave [slaveID : %X, deviceID : %s]\n", mb_slave_info->comm_info.slave_id,
			mb_slave_info->comm_info.device_id);

	if(0 == strcmp(mb_slave_info->comm_info.parity, "even"))
		parity = 'E';
	else if(0 == strcmp(mb_slave_info->comm_info.parity, "odd"))
		parity = 'O';
	else
		parity = 'N';

	mb = modbus_new_rtu(MODBUS_UART, atoi(mb_slave_info->comm_info.baudrate), parity,
						mb_slave_info->comm_info.data_bit, mb_slave_info->comm_info.stop_bit);

	modbus_set_debug(mb, 1);

	modbus_set_error_recovery(mb, MODBUS_ERROR_RECOVERY_LINK | MODBUS_ERROR_RECOVERY_PROTOCOL);

	modbus_set_slave(mb, mb_slave_info->comm_info.slave_id);

	modbus_set_response_timeout(mb, 0, 0);

	rc = modbus_connect(mb);

	if(-1 == rc)
	{
		LOG("Failed to connect to slave %X\n", mb_slave_info->comm_info.slave_id);
		pthread_mutex_unlock(&modbus_line_mutex);
		return false;
	}

	while(i < MAX_PARAM_PER_MB_SLAVE)
	{

		wdg_refresh();
		memset(rxBuff, 0, sizeof(rxBuff));

		if(NULL == mb_slave_info->reg_info[i])
		{
			i++;
			continue;
		}

		usleep(mb_slave_info->comm_info.polling_interval * 1000); //Wait for Polling interval

		mb_slave_info->reg_info[i]->reg_count = get_reg_count_from_data_type(mb_slave_info->reg_info[i]->datatype);

		if(0x01 == mb_slave_info->reg_info[i]->function_code)
		{
			DBG_ERR("%s\n", "Function code 0x01 is not supported!");
		}
		else if(0x02 == mb_slave_info->reg_info[i]->function_code)
		{
			DBG_ERR("%s\n", "Function code 0x02 is not supported!");
		}
		else if(0x03 == mb_slave_info->reg_info[i]->function_code)
		{
			rc = modbus_read_registers(mb,
								mb_slave_info->reg_info[i]->starting_address,
								mb_slave_info->reg_info[i]->reg_count,
								rxBuff);
		}
		else if(0x04 == mb_slave_info->reg_info[i]->function_code)
		{
			rc = modbus_read_input_registers(mb,
								mb_slave_info->reg_info[i]->starting_address,
								mb_slave_info->reg_info[i]->reg_count,
								rxBuff);
		}
		else
		{
			DBG_ERR("%s\n", "Invalid function code");
		}

		pthread_mutex_lock(&datalogger_data_mutex);
		switch(mb_slave_info->reg_info[i]->datatype)
		{
		case INT16:
		{
			if((-1 != rc) && (NULL != data_out->value[i]))
				*(int16_t*)(data_out->value[i]) = (int16_t)rxBuff[0];
			break;
		}
		case UINT16:
		{
			if((-1 != rc) && (NULL != data_out->value[i]))
				*(uint16_t*)(data_out->value[i]) = rxBuff[0];
			break;
		}
		case INT32:
		{
			if((-1 != rc) && (NULL != data_out->value[i]))
				*(int32_t*)(data_out->value[i]) = MODBUS_GET_INT32_FROM_INT16(rxBuff, 0);
			break;
		}
		case INT64:
		{
			if((-1 != rc) && (NULL != data_out->value[i]))
				*(int64_t*)(data_out->value[i]) = MODBUS_GET_INT64_FROM_INT16(rxBuff, 0);
			break;
		}
		case FLOAT32:
		{
			if((-1 != rc) && (NULL != data_out->value[i]))
				*(float*)(data_out->value[i]) = modbus_get_float(rxBuff);
			break;
		}
		case FLOAT64:
		{
			if((-1 != rc) && (NULL != data_out->value[i]))
				*(double*)(data_out->value[i]) = modbus_get_double(rxBuff);
			break;
		}
		default :
		{
			DBG_ERR("%s\n", "Invalid data type");
			break;
		}
		}
		pthread_mutex_unlock(&datalogger_data_mutex);
		i++;
	}

	if(NULL != mb)
	{
		modbus_close(mb);
		modbus_free(mb);
	}

	DBG_INFO("Disconnected from slave %X\n", mb_slave_info->comm_info.slave_id);
	pthread_mutex_unlock(&modbus_line_mutex);
	return true;
}


int process_single_mb_command(modbus_rw_req_resp_t *req_resp)
{
	  modbus_t *mb;
	  int rc;

	  DBG_INFO("%s\n", "Waiting for modbus line ...");
	  pthread_mutex_lock(&modbus_line_mutex);
	  DBG_INFO("Connecting to slave [slaveID : %X]\n", req_resp->slave_id);

	  mb = modbus_new_rtu(MODBUS_UART, req_resp->baudrate, req_resp->parity, req_resp->data_bit, req_resp->stop_bit);

	  modbus_set_debug(mb, 1);

	  modbus_set_error_recovery(mb, MODBUS_ERROR_RECOVERY_LINK | MODBUS_ERROR_RECOVERY_PROTOCOL);

	  modbus_set_slave(mb, req_resp->slave_id);

	  modbus_set_response_timeout(mb, 2, 0);

	  rc = modbus_connect(mb);

	  if(-1 == rc)
	  {
		  DBG_ERR("Failed to connect to slave %X\n", req_resp->slave_id);
		  pthread_mutex_unlock(&modbus_line_mutex);
		  return false;
	  }

	  switch(req_resp->function_code)
	  {
	  case MODBUS_FC_READ_COILS:
	  {
		  DBG_ERR("%s\n", "Function code 0x01 is not yet supported!");
		  rc = -1;
		  break;
	  }
	  case MODBUS_FC_READ_DISCRETE_INPUTS:
	  {
		  DBG_ERR("%s\n", "Function code 0x02 is not yet supported!");
		  rc = -1;
		  break;
	  }
	  case MODBUS_FC_READ_HOLDING_REGISTERS:
	  {
		  rc = modbus_read_registers(mb, req_resp->start_address, req_resp->length, req_resp->resp_buff);
		  break;
	  }
	  case MODBUS_FC_READ_INPUT_REGISTERS:
	  {
		  rc = modbus_read_input_registers(mb, req_resp->start_address, req_resp->length, req_resp->resp_buff);
		  break;
	  }
	  case MODBUS_FC_WRITE_SINGLE_COIL:
	  {
		  rc = modbus_write_bit(mb, req_resp->start_address, req_resp->value[0]);
		  break;
	  }
	  case MODBUS_FC_WRITE_SINGLE_REGISTER:
	  {
		  rc = modbus_write_register(mb, req_resp->start_address, req_resp->value[0]);
		  break;
	  }
	  case MODBUS_FC_WRITE_MULTIPLE_REGISTERS:
	  {
		  rc = modbus_write_registers(mb, req_resp->start_address, req_resp->length, req_resp->value);
		  break;
	  }
	  default:
	  {
		  DBG_ERR("%s\n", "Invalid function code");
		  break;
	  }
	  }

	  DBG_INFO("Disconnected from slave %X\n", req_resp->slave_id);
	  pthread_mutex_unlock(&modbus_line_mutex);
	  return rc;
}

