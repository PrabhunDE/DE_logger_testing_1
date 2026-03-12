/*
 * datalog.h
 *
 *  Created on: 19-Sep-2021
 *      Author: innostech
 */

#ifndef DATALOG_INC_DATALOG_H_
#define DATALOG_INC_DATALOG_H_

#define DATALOG_RFS_ROOT_FOLDER							"/Datalog"
#define DATALOG_SD_ROOT_FOLDER							"/mnt/mmcblk0p1/Datalog"

#define FILE_HAVING_RUNNING_DATE    					"/Datalog/daynow"
#define FILE_HAVING_SD_FILE_COUNT                       "/Datalog/daycount"

#define MAX_NUMBER_OF_FILES_IN_SD_CARD                  (40)

bool save_data_to_sd_card();

#endif /* DATALOG_INC_DATALOG_H_ */
