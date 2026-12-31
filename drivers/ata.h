#ifndef DRIVER_ATA_H_
# define DRIVER_ATA_H_

#include <stdint.h>

// Register offsets
#define DATA_REG 0
#define ERR_REG 1
#define FEAT_REG 1
#define SECT_CNT_REG 2
#define SECT_NBR_REG 3
#define CYL_LOW_REG 4
#define CYL_HI_REG 5
#define DRV_HD_REG 6
#define STATUS_REG 7
#define CMD_REG 7

#define ALT_STATUS_CTRL_REG 0
#define DEVICE_CTRL_REG 0
#define DRIVE_ADDR_CTRL_REG 1

// Drive select values
#define SELECT_DRV_1 0xA0
#define SELECT_DRV_2 0xB0

typedef struct  {
   uint16_t base;  // I/O Base.
   uint16_t ctrl;  // Control Base
   uint16_t bmata; // Bus Master ATA
   unsigned char  nIEN;  // nIEN (No Interrupt);
} ATAChannelRegisters;

typedef struct {
   char         reserved;    // 0 (Empty) or 1 (This Drive really exists).
   char         channel;     // 0 (Primary Channel) or 1 (Secondary Channel).
   char         drive;       // 0 (Master Drive) or 1 (Slave Drive).
   uint16_t     type;        // 0: ATA, 1:ATAPI.
   uint16_t     signature;   // Drive Signature
   uint16_t     capabilities; // Features.
   uint32_t     commandSets; // Command Sets Supported.
   uint32_t     size;        // Size in Sectors.
   char         model[41];   // Model in string.
} ATADevice;

// Low level functions, maybe don't make them public?
uint8_t readAT_IO(uint8_t offset);
uint8_t readAT_CTRL(uint8_t offset);
void writeAT_IO(uint8_t offset, uint8_t data);
void writeDeviceCtrlRegister(uint8_t data);


uint8_t ATAIdentify(uint8_t drive);

#endif
