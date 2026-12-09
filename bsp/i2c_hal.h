#ifndef __I2C_HAL_H
#define __I2C_HAL_H

#include "stm32g4xx_hal.h"

void I2CStart(void);
void I2CStop(void);
unsigned char I2CWaitAck(void);
void I2CSendAck(void);
void I2CSendNotAck(void);
void I2CSendByte(unsigned char cSendByte);
unsigned char I2CReceiveByte(void);
void I2CInit(void);
void EEPOM_Write(uint8_t add,uint8_t date);
uint8_t EEPOM_Read(uint8_t add);
void MCP4017_Write(uint8_t val);
uint8_t MCP_Read(void);


#endif
