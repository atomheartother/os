#ifndef DRIVER_ATA_H_
# define DRIVER_ATA_H_

#include <stdint.h>


#define ALT_STATUS_CTRL_REG 0
#define DEVICE_CTRL_REG 0
#define DRIVE_ADDR_CTRL_REG 1

// Drive select values
#define SELECT_DRV_1 0xA0
#define SELECT_DRV_2 0xB0

uint8_t ATAFloatingBus();
uint8_t ATAIdentify(uint8_t drive, uint16_t buffer[256]);
void ATAPrintSerial(uint16_t identifyBuffer[256]);
uint8_t ATACheckLBASupport(uint16_t identifyBuffer[256]);
uint32_t ATAGetSectorCount(uint16_t identityBuffer[256]);
void ATAReadData(uint16_t LBALow, uint16_t LBAMid, uint16_t LBAHigh, uint16_t destination[256]);

#endif
