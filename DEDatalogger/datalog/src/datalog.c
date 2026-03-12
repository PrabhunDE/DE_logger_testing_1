/*
 * datalog.c
 *
 *  Created on: 19-Sep-2021
 *      Author: innostech
 */

#include <stdint.h>
#include <unistd.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>
#include <string.h>
#include <time.h>
#include "../../config/inc/config_parser.h"
#include "../../platform/onion_omega2/utils/inc/utils.h"
#include "../inc/datalog.h"
#include "../../app/inc/core.h"

static bool sd_card_initialized = false;

static bool check_for_file_existance(char *filename)
{
	if(0 == access(filename, F_OK))
	{
		return true;
	}

	return false;
}

static bool check_for_folder_existance(char *folder_name)
{
	DIR* dir = NULL;

	dir = opendir(folder_name);

	if(dir)
	{
	    /* Directory exist. */
		closedir(dir);
	}
	else if (ENOENT == errno)
	{
	    /* Directory does not exist. */
		return false;
	}
	else
	{
	    /* opendir() failed for some other reason. */
		DBG_ERR("%s -> %s\n", "Failed to open directory", folder_name);
		return false;
	}

	return true;
}

bool create_folder_structure()
{
	uint8_t i = 0;
	bool status = true;
	char temp_buff[256] = { 0 };

	sprintf(temp_buff, "%s/%s/", DATALOG_SD_ROOT_FOLDER, device_conf.device_settings.device_id);
	if(!check_for_folder_existance(temp_buff))
	{
		if(-1 == mkdir(temp_buff, 0777))
		{
			DBG_ERR("%s -> %s\n", "Failed to create directory", temp_buff);
			return false;
		}
	}

	memset(temp_buff, 0, sizeof(temp_buff));
	sprintf(temp_buff, "%s/%s/", DATALOG_RFS_ROOT_FOLDER, device_conf.device_settings.device_id);
	if(!check_for_folder_existance(temp_buff))
	{
		if(-1 == mkdir(temp_buff, 0777))
		{
			DBG_ERR("%s -> %s\n", "Failed to create directory", temp_buff);
			return false;
		}
	}

	while(i < MAX_MB_SLAVE_PER_DEVICE)
	{
		if(NULL != device_conf.mb_slave_info[i])
		{
			/*Create folder in SD Card*/
			sprintf(temp_buff, "%s/%s/%s", DATALOG_SD_ROOT_FOLDER, device_conf.device_settings.device_id,
					device_conf.mb_slave_info[i]->comm_info.device_id);

			if(!check_for_folder_existance(temp_buff))
			{
				if(-1 == mkdir(temp_buff, 0777))
				{
					DBG_ERR("%s -> %s\n", "Failed to create directory", temp_buff);
					status = false;
				}
			}

			/*Create folder in rootfs*/
			memset(temp_buff, 0, sizeof(temp_buff));
			sprintf(temp_buff, "%s/%s/%s", DATALOG_RFS_ROOT_FOLDER, device_conf.device_settings.device_id,
					device_conf.mb_slave_info[i]->comm_info.device_id);

			if(!check_for_folder_existance(temp_buff))
			{
				if(-1 == mkdir(temp_buff, 0777))
				{
					DBG_ERR("%s -> %s\n", "Failed to create directory", temp_buff);
					status = false;
				}
			}
		}

		i++;
	}

	//Creating folder for analog channels in rootfs
	if(!check_for_folder_existance("/Datalog/Analog"))
	{
		if(-1 == mkdir("/Datalog/Analog", 0777))
		{
			DBG_ERR("%s -> %s\n", "Failed to create directory", "/Datalog/Analog");
			status = false;
		}
	}

	//Creating folder for analog channels in SD Card
	if(!check_for_folder_existance("/mnt/mmcblk0p1/Datalog/Analog"))
	{
		if(-1 == mkdir("/mnt/mmcblk0p1/Datalog/Analog", 0777))
		{
			DBG_ERR("%s -> %s\n", "Failed to create directory", "/mnt/mmcblk0p1/Datalog/Analog");
			status = false;
		}
	}

	//Creating folder for digital channels in rootfs
	if(!check_for_folder_existance("/Datalog/Digital"))
	{
		if(-1 == mkdir("/Datalog/Digital", 0777))
		{
			DBG_ERR("%s -> %s\n", "Failed to create directory", "/Datalog/Digital");
			status = false;
		}
	}

	//Creating folder for digital channels in SD Card
	if(!check_for_folder_existance("/mnt/mmcblk0p1/Datalog/Digital"))
	{
		if(-1 == mkdir("/mnt/mmcblk0p1/Datalog/Digital", 0777))
		{
			DBG_ERR("%s -> %s\n", "Failed to create directory", "/mnt/mmcblk0p1/Datalog/Digital");
			status = false;
		}
	}

#ifdef RS232
	//Creating folder for RS232 in rootfs
	if(!check_for_folder_existance("/Datalog/RS232"))
	{
		if(-1 == mkdir("/Datalog/RS232", 0777))
		{
			DBG_ERR("%s -> %s\n", "Failed to create directory", "/Datalog/RS232");
			status = false;
		}
	}

	//Creating folder for RS232 in SD Card
	if(!check_for_folder_existance("/mnt/mmcblk0p1/Datalog/RS232"))
	{
		if(-1 == mkdir("/mnt/mmcblk0p1/Datalog/RS232", 0777))
		{
			DBG_ERR("%s -> %s\n", "Failed to create directory", "/mnt/mmcblk0p1/Datalog/RS232");
			status = false;
		}
	}
#endif

	//Creating folder for pending_data on SD (when internet/MQTT down, data saved as CSV; sent oldest-first when back up)
	memset(temp_buff, 0, sizeof(temp_buff));
	sprintf(temp_buff, "%s/pending_data", DATALOG_SD_ROOT_FOLDER);
	if(!check_for_folder_existance(temp_buff))
	{
		if(-1 == mkdir(temp_buff, 0777))
		{
			DBG_ERR("%s -> %s\n", "Failed to create directory", temp_buff);
			status = false;
		}
	}

	return status;
}

bool init_sd_card_logging()
{
	if(!check_for_folder_existance(SD_CARD_FOLDER))
	{
		DBG_ERR("%s\n", "SD Card not found!");
		perror("Error:");
		return false;
	}

	if(!check_for_folder_existance(DATALOG_RFS_ROOT_FOLDER))
	{
		if(-1 == mkdir(DATALOG_RFS_ROOT_FOLDER, 0777))
		{
			DBG_ERR("%s -> %s\n", "Failed to create directory", DATALOG_RFS_ROOT_FOLDER);
			return false;
		}
	}

	if(!check_for_folder_existance(DATALOG_SD_ROOT_FOLDER))
	{
		if(-1 == mkdir(DATALOG_SD_ROOT_FOLDER, 0777))
		{
			DBG_ERR("%s -> %s\n", "Failed to create directory", DATALOG_SD_ROOT_FOLDER);
			return false;
		}
	}

	//Creating folder structure as per device config
	if(!create_folder_structure())
	{
		DBG_ERR("%s\n", "Failed to create folder structure as per device config");
	}

	sd_card_initialized = true;

	return true;
}

void update_running_date_file()
{
	struct tm *time_info_running = { 0 };
	time_t time_var;
	FILE *fp = NULL;

	time(&time_var);
	time_info_running = localtime(&time_var);

	fp = fopen(FILE_HAVING_RUNNING_DATE, "w");
	if(NULL != fp)
	{
		fwrite(time_info_running, sizeof(struct tm), 1, fp);
		fclose(fp);
	}
}

static bool check_for_day_change()
{
	struct tm *time_info_now = { 0 };
	struct tm time_info_running = { 0 };

	time_t time_var;
	FILE *fp = NULL;

	time(&time_var);
	time_info_now = localtime(&time_var);

	if(!check_for_file_existance(FILE_HAVING_RUNNING_DATE))
	{
		update_running_date_file();
		return true;
	}

	fp = fopen(FILE_HAVING_RUNNING_DATE, "r");
	if(NULL != fp)
	{
		fread(&time_info_running, sizeof(time_info_running), 1, fp);
		fclose(fp);
	}

	if((time_info_running.tm_year < time_info_now->tm_year) ||
	   (time_info_running.tm_mon < time_info_now->tm_mon) ||
	   (time_info_running.tm_mday < time_info_now->tm_mday))
	{
		update_running_date_file();
		return true;
	}
	return false;
}

void create_new_files_and_headers(char *filename)
{
	uint8_t i = 0;
	uint8_t j = 0;
	FILE *fp = NULL;
	char file_to_write[256] = { 0 };

	//Creating files for storing data from mobbus slaves
	while(i < MAX_MB_SLAVE_PER_DEVICE)
	{
		if(NULL != device_conf.mb_slave_info[i])
		{
			sprintf(file_to_write, "%s/%s/%s/%s.csv", DATALOG_RFS_ROOT_FOLDER,
					device_conf.device_settings.device_id,
					device_conf.mb_slave_info[i]->comm_info.device_id,
					filename);
			fp = fopen(file_to_write, "w");
			if(NULL != fp)
			{
				fprintf(fp, "%s", "date");
				fprintf(fp, "%s", ",time");
				j = 0;
				while(j < MAX_PARAM_PER_MB_SLAVE)
				{
					if(NULL != device_conf.mb_slave_info[i]->reg_info[j])
					{
						//Using starting address as CSV header
						fprintf(fp, ",%d", device_conf.mb_slave_info[i]->reg_info[j]->starting_address);
					}
					j++;
				}
				fprintf(fp, "%s", "\n");
				fclose(fp);
			}
			else
			{
				DBG_ERR("%s\n", "Failed to open new file for SD card logging");
			}
		}
		i++;
	}

    //Checking if any one of the analog channels are enabled
    if((0 == strcmp(device_conf.analog_conf.status_ch0, "enable")) ||
	   (0 == strcmp(device_conf.analog_conf.status_ch1, "enable")) ||
	   (0 == strcmp(device_conf.analog_conf.status_ch2, "enable")))
    {
		memset(file_to_write, 0, sizeof(file_to_write));
		sprintf(file_to_write, "%s/Analog/%s.csv", DATALOG_RFS_ROOT_FOLDER, filename);
		fp = fopen(file_to_write, "w");
		if(NULL != fp)
		{
			fprintf(fp, "%s", "date");
			fprintf(fp, "%s", ",time");
			if(0 == strcmp(device_conf.analog_conf.status_ch0, "enable"))
			{
				fprintf(fp, "%s", ",Channel0");
			}
			if(0 == strcmp(device_conf.analog_conf.status_ch1, "enable"))
			{
				fprintf(fp, "%s", ",Channel1");
			}
			if(0 == strcmp(device_conf.analog_conf.status_ch2, "enable"))
			{
				fprintf(fp, "%s", ",Channel2");
			}
			fprintf(fp, "%s", "\n");
			fclose(fp);
		}
	}

    //Checking if any one of the digital channels are enabled
    if((0 == strcmp(device_conf.peripheral_conf.dig_ch0_status, "enable")) ||
	   (0 == strcmp(device_conf.peripheral_conf.dig_ch1_status, "enable")))
    {
		memset(file_to_write, 0, sizeof(file_to_write));
		sprintf(file_to_write, "%s/Digital/%s.csv", DATALOG_RFS_ROOT_FOLDER, filename);
		fp = fopen(file_to_write, "w");
		if(NULL != fp)
		{
			fprintf(fp, "%s", "date");
			fprintf(fp, "%s", ",time");
			if(0 == strcmp(device_conf.peripheral_conf.dig_ch0_status, "enable"))
			{
				fprintf(fp, "%s", ",Channel0");
			}
			if(0 == strcmp(device_conf.peripheral_conf.dig_ch1_status, "enable"))
			{
				fprintf(fp, "%s", ",Channel1");
			}
			fprintf(fp, "%s", "\n");
			fclose(fp);
		}
	}

#ifdef RS232
	//Creating files for storing RS232 Data
	memset(file_to_write, 0, sizeof(file_to_write));
	sprintf(file_to_write, "%s/RS232/%s.csv", DATALOG_RFS_ROOT_FOLDER, filename);
	fp = fopen(file_to_write, "w");
	if(NULL != fp)
	{
		fprintf(fp, "%s", "date");
		fprintf(fp, "%s", ",time");
		fprintf(fp, "%s", ",RS232 Data\n");
		fclose(fp);
	}
#endif
}

static uint16_t get_datalog_day_count()
{
	FILE *fp = NULL;
	uint16_t file_cnt = 0;
	fp = fopen(FILE_HAVING_SD_FILE_COUNT, "r");
	if(NULL != fp)
	{
		fread(&file_cnt, sizeof(uint16_t), 1, fp);
		fclose(fp);
		return file_cnt;
	}
	return 0;
}

static bool set_datalog_day_count(uint16_t file_cnt)
{
	FILE *fp = NULL;
	fp = fopen(FILE_HAVING_SD_FILE_COUNT, "w");
	if(NULL != fp)
	{
		fwrite(&file_cnt, sizeof(uint16_t), 1, fp);
		fclose(fp);
		return true;
	}
	return false;
}

static void run_sd_card_file_handler()
{
	uint16_t file_cnt = 0;
	char cmd[256] = { 0 };
	file_cnt = get_datalog_day_count();
	DBG_PRINT("Number of files in SD Card : %d\n", file_cnt);
	if(MAX_NUMBER_OF_FILES_IN_SD_CARD < file_cnt)
	{
		DBG_PRINT("%s\n", "Deleting all files in SD card (keeping pending_data for unsent data)");
		system("rm -rf /mnt/mmcblk0p1/Datalog/Analog /mnt/mmcblk0p1/Datalog/Digital");
#ifdef RS232
		system("rm -rf /mnt/mmcblk0p1/Datalog/RS232");
#endif
		snprintf(cmd, sizeof(cmd), "rm -rf %s/%s", DATALOG_SD_ROOT_FOLDER, device_conf.device_settings.device_id);
		system(cmd);
		create_folder_structure();
		if(!set_datalog_day_count(0))
		{
			DBG_ERR("%s\n", "Failed to set SD card file count");
		}
	}
	else
	{
		if(!set_datalog_day_count(++file_cnt))
		{
			DBG_ERR("%s\n", "Failed to set SD card file count");
		}
	}
}

/**
 * @brief This function will copy all datalog files from rootfs folders
 * to SD Card folders.
 * 
 * @param void
 * @retval void
 */
void run_day_change_handler(void)
{
	char cmd[512] = { 0 };
	char dev_id[64] = { 0 };
	uint8_t i = 0;

	//Moving Modbus slave data files to SD Card
	while(i < MAX_MB_SLAVE_PER_DEVICE)
	{
		if(NULL != device_conf.mb_slave_info[i])
		{
			strcpy(dev_id, device_conf.mb_slave_info[i]->comm_info.device_id);
			//Changing space chars to "\\"
			replace_substring(dev_id, " ", "\\ ");

			sprintf(cmd, "mv %s/%s/%s/*.csv %s/%s/%s/", DATALOG_RFS_ROOT_FOLDER,
													 device_conf.device_settings.device_id,
													 dev_id,
													 DATALOG_SD_ROOT_FOLDER,
													 device_conf.device_settings.device_id,
													 dev_id);
			DBG_PRINT("%s\n", cmd);
			system(cmd);
		}
		i++;
	}

	//Moving analog data files to SD Card 
	memset(cmd, 0, sizeof(cmd));
	sprintf(cmd, "mv %s/Analog/*.csv %s/Analog/", DATALOG_RFS_ROOT_FOLDER, DATALOG_SD_ROOT_FOLDER);
	DBG_PRINT("%s\n", cmd);
	system(cmd);

	//Moving digital data files to SD Card 
	memset(cmd, 0, sizeof(cmd));
	sprintf(cmd, "mv %s/Digital/*.csv %s/Digital/", DATALOG_RFS_ROOT_FOLDER, DATALOG_SD_ROOT_FOLDER);
	DBG_PRINT("%s\n", cmd);
	system(cmd);

#ifdef RS232
	//Moving RS232 data files to SD Card 
	memset(cmd, 0, sizeof(cmd));
	sprintf(cmd, "mv %s/RS232/*.csv %s/RS232/", DATALOG_RFS_ROOT_FOLDER, DATALOG_SD_ROOT_FOLDER);
	DBG_PRINT("%s\n", cmd);
	system(cmd);
#endif
}

static bool update_sensor_data_in_csv(char *filename)
{
	uint8_t i = 0;
	uint8_t j = 0;
	FILE *fp = NULL;
	struct tm *info = NULL;
	time_t time_var;
	char file_to_write[256] = { 0 };

	if(check_for_day_change())
	{
		run_sd_card_file_handler();
		DBG_PRINT("%s\n", "Day changed, Creating new files and headers");
		run_day_change_handler();
		create_new_files_and_headers(filename);
	}

	//Writing Modbus slave data to the CSV files
	while(i < MAX_MB_SLAVE_PER_DEVICE)
	{
		if(NULL != device_conf.mb_slave_info[i])
		{
			sprintf(file_to_write, "%s/%s/%s/%s.csv", DATALOG_RFS_ROOT_FOLDER,
													 device_conf.device_settings.device_id,
													 device_conf.mb_slave_info[i]->comm_info.device_id,
													 filename);
			fp = fopen(file_to_write, "a+");

			if(NULL != fp)
			{
				time(&time_var);
				info = localtime(&time_var);
				fprintf(fp, "%d-%d-%d", (info->tm_year + 1900), (info->tm_mon + 1), (info->tm_mday));
				fprintf(fp, ",%d:%d:%d", (info->tm_hour), (info->tm_min), (info->tm_sec));

				j = 0;

				while(j < MAX_PARAM_PER_MB_SLAVE)
				{					
					pthread_mutex_lock(&datalogger_data_mutex);
					if((NULL != device_conf.mb_slave_info[i]->reg_info[j]) &&
					   (NULL != datalogger_data.mb_slave_data[i]->value[j]))
					{
						if(INT16 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
						{
							fprintf(fp, ",%d", *(int16_t*)datalogger_data.mb_slave_data[i]->value[j]);
						}
						else if(UINT16 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
						{
							fprintf(fp, ",%u", *(uint16_t*)datalogger_data.mb_slave_data[i]->value[j]);
						}
						else if(INT32 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
						{
							fprintf(fp, ",%d", *(int32_t*)datalogger_data.mb_slave_data[i]->value[j]);
						}
						else if(INT64 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
						{
							fprintf(fp, ",%llu", *(int64_t*)datalogger_data.mb_slave_data[i]->value[j]);
						}
						else if(FLOAT32 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
						{
							fprintf(fp, ",%0.2f", *(float*)datalogger_data.mb_slave_data[i]->value[j]);
						}
						else if(FLOAT64 == device_conf.mb_slave_info[i]->reg_info[j]->datatype)
						{
							fprintf(fp, ",%0.2f", *(double*)datalogger_data.mb_slave_data[i]->value[j]);
						}
						else
						{

						}
					}
					pthread_mutex_unlock(&datalogger_data_mutex);
					j++;
				}

				fprintf(fp, "%s", "\n");
				fclose(fp);
			}
			j = 0;
		}
		i++;
	}


	//Log data from Analog channels
	if((0 == strcmp(device_conf.analog_conf.status_ch0, "enable")) ||
	   (0 == strcmp(device_conf.analog_conf.status_ch1, "enable")) ||
	   (0 == strcmp(device_conf.analog_conf.status_ch2, "enable")))
    {
		memset(file_to_write, 0, sizeof(file_to_write));
		sprintf(file_to_write, "%s/Analog/%s.csv", DATALOG_RFS_ROOT_FOLDER, filename);
		fp = fopen(file_to_write, "a+");
		if(NULL != fp)
		{
			time(&time_var);
			info = localtime(&time_var);
			fprintf(fp, "%d-%d-%d", (info->tm_year + 1900), (info->tm_mon + 1), (info->tm_mday));
			fprintf(fp, ",%d:%d:%d", (info->tm_hour), (info->tm_min), (info->tm_sec));
			if(0 == strcmp(device_conf.analog_conf.status_ch0, "enable"))
			{
				fprintf(fp, ",%0.2f", datalogger_data.analog_ch_data.f_ch0_value);
			}
			if(0 == strcmp(device_conf.analog_conf.status_ch1, "enable"))
			{
				fprintf(fp, ",%0.2f", datalogger_data.analog_ch_data.f_ch1_value);
			}
			if(0 == strcmp(device_conf.analog_conf.status_ch2, "enable"))
			{
				DBG_PRINT("analog_ch_data.ch2_current : %0.2f", datalogger_data.analog_ch_data.ch2_current);
				fprintf(fp, ",%0.2f\n", datalogger_data.analog_ch_data.ch2_current);
			}
			fprintf(fp, "%s", "\n");
			fclose(fp);
		}
	}

	//Log data from Digital channels
	if((0 == strcmp(device_conf.peripheral_conf.dig_ch0_status, "enable")) ||
	   (0 == strcmp(device_conf.peripheral_conf.dig_ch1_status, "enable")))
    {
		memset(file_to_write, 0, sizeof(file_to_write));
		sprintf(file_to_write, "%s/Digital/%s.csv", DATALOG_RFS_ROOT_FOLDER, filename);
		fp = fopen(file_to_write, "a+");
		if(NULL != fp)
		{
			time(&time_var);
			info = localtime(&time_var);
			fprintf(fp, "%d-%d-%d", (info->tm_year + 1900), (info->tm_mon + 1), (info->tm_mday));
			fprintf(fp, ",%d:%d:%d", (info->tm_hour), (info->tm_min), (info->tm_sec));
			if(0 == strcmp(device_conf.peripheral_conf.dig_ch0_status, "enable"))
			{
				fprintf(fp, ",%d", !datalogger_data.digital_input_data.ch0_value);
			}
			if(0 == strcmp(device_conf.peripheral_conf.dig_ch1_status, "enable"))
			{
				fprintf(fp, ",%d\n", !datalogger_data.digital_input_data.ch1_value);
			}
			fprintf(fp, "%s", "\n");
			fclose(fp);
		}
	}

#ifdef RS232
	memset(file_to_write, 0, sizeof(file_to_write));
	sprintf(file_to_write, "%s/RS232/%s.csv", DATALOG_RFS_ROOT_FOLDER, filename);
	fp = fopen(file_to_write, "a+");
	if(NULL != fp)
	{
		time(&time_var);
		info = localtime(&time_var);
		fprintf(fp, "%d-%d-%d", (info->tm_year + 1900), (info->tm_mon + 1), (info->tm_mday));
		fprintf(fp, ",%d:%d:%d", (info->tm_hour), (info->tm_min), (info->tm_sec));
		fprintf(fp, ",%s", datalogger_data.rs232_data.rs232_data_buff);
		fprintf(fp, "%s", "\n");
		fclose(fp);
	}
#endif
	return true;
}

static bool log_data_to_csv_files()
{
	bool status = true;
	char filename[128] = { 0 };
	struct tm *time_info;
	time_t time_var;

	time(&time_var);
	time_info = localtime(&time_var);

	sprintf(filename, "%02d-%02d-%d" ,time_info->tm_mday, (time_info->tm_mon + 1), (time_info->tm_year + 1900));

	if(!update_sensor_data_in_csv(filename))
	{
		DBG_ERR("%s\n", "Failed to update sensor data in CSV files!");
		status = false;
	}

	return status;
}

bool save_data_to_sd_card()
{
	if(!sd_card_initialized)
	{
		if(!init_sd_card_logging())
		{
			return false;
		}

		sd_card_initialized = true;
	}

	if(!log_data_to_csv_files())
	{
		DBG_ERR("%s\n", "Failed to log data into csv files");
		return false;
	}

	DBG_PRINT("%s\n", "Data logged to SD Card");

	return true;
}

