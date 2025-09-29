#ifndef AD7190_SPI_H_
#define AD7190_SPI_H_

#include "stm32f1xx_hal.h"

/* Функции */

uint8_t checkModeReg(uint32_t modeRegVal);
float AD71_GetVoltage(uint32_t raw_data);
void AD71_WriteRegister(uint8_t reg_addr, uint32_t data);
uint32_t AD71_ReadRegister(uint8_t reg_addr);
void AD71_SetMode(uint32_t mode);
void AD71_SetConf(uint32_t ch);
void AD71_Calibrate(uint32_t cal_type);
void AD71_Init(void);


#endif /* AD7190_SPI_H_ */
