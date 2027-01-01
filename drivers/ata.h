#ifndef DRIVER_ATA_H_
# define DRIVER_ATA_H_

#include <stdint.h>

uint8_t ATAFloatingBus();
uint8_t ATAIdentify(uint8_t drive, uint16_t buffer[256]);
void ATAPrintSerial(uint16_t identifyBuffer[256]);
uint8_t ATACheckLBASupport(uint16_t identifyBuffer[256]);
uint32_t ATAGetSectorCount(uint16_t identityBuffer[256]);
uint8_t ATAReadData(uint8_t slave, uint32_t lba, uint8_t sectorcount, uint16_t buffer[]);
uint8_t ATAWriteData(uint8_t slave, uint32_t lba, uint8_t sectorcount, uint16_t buffer[]);
void ATABufferToLegible(uint16_t source[], char dest[], uint32_t sourceSize, uint8_t REVERT_BYTES);
void LegibleToATABuffer(char source[], uint16_t dest[], uint32_t sourceSize, uint8_t REVERT_BYTES);

#endif
