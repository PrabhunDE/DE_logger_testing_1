/*
 * upgrade.h
 *
 *  Created on: 22-Jan-2022
 *      Author: innostech
 */

#ifndef FIRMWARE_INC_UPGRADE_H_
#define FIRMWARE_INC_UPGRADE_H_

typedef enum firmware_update_src_e
{
	USB = 0,
	SDMMC,
	OTA
}firmware_update_src_t;

#endif /* FIRMWARE_INC_UPGRADE_H_ */
