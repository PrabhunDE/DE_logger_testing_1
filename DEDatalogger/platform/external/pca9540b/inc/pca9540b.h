/*
 * pca9540b.h
 *
 *  Created on: 01-Sep-2021
 *      Author: innostech
 */

#ifndef PLATFORM_EXTERNAL_PCA9540B_INC_PCA9540B_H_
#define PLATFORM_EXTERNAL_PCA9540B_INC_PCA9540B_H_

#include <stdbool.h>

#define PCA9540B_SLAVE_ADDRESS					(0x70)
#define PCA9540B_CH0_INDEX						(0x04)

#define PCA9540B_CHANNEL_0						(0)
#define PCA9540B_CHANNEL_1						(1)
#define PCA9540B_CHANNEL_2						(2)
#define PCA9540B_CHANNEL_3						(3)

bool select_i2c_mux_channel(int channel);

#endif /* PLATFORM_EXTERNAL_PCA9540B_INC_PCA9540B_H_ */
