#include "ata.h"
#include "ports.h"

#define ATA_IO_BASE 0x1F0
#define ATA_CTRL_BASE 0x3F6

#define STATUS_BIT_ERR 1
#define STATUS_BIT_IDX 1 << 1
#define STATUS_BIT_CORR 1 << 2
#define STATUS_BIT_DRQ 1 << 3
#define STATUS_BIT_SRV 1 << 4
#define STATUS_BIT_DF 1 << 5
#define STATUS_BIT_RDY 1 << 6
#define STATUS_BIT_BSY 1 << 7

static uint8_t readAT_IO(uint8_t offset);
static uint8_t readAT_CTRL(uint8_t offset);
static void writeAT_IO(uint8_t offset, uint8_t data);
static void writeDeviceCtrlRegister(uint8_t data);

uint8_t selectedDrive = 0x0;

// NOT for 0 (data), data will be separate
uint8_t readAT_IO(uint8_t offset) {
    return inb(ATA_IO_BASE + offset);
}

uint8_t readAT_CTRL(uint8_t offset) {
    return inb(ATA_CTRL_BASE + offset);
}

void writeAT_IO(uint8_t offset, uint8_t data) {
    outb(ATA_IO_BASE + offset, data & 0xFF);
}

void writeDeviceCtrlRegister(uint8_t data) {
    outb(ATA_CTRL_BASE, data);
}

// Do 4 ALT reads to wait for the drive
// We sometimes use this just to wait and dump the status
uint8_t awaitStatus() {
    uint8_t i=0;
    while (i < 3) {
        readAT_CTRL(ALT_STATUS_CTRL_REG);
        i += 1;
    }
    return readAT_CTRL(ALT_STATUS_CTRL_REG);
}

uint8_t ATAFloatingBus() {
    uint8_t status = readAT_IO(STATUS_REG);
    return status == 0xFF;
}


uint8_t ATASelectDrive(uint8_t drive) {
    if (drive == selectedDrive) {
        return readAT_IO(STATUS_REG);
    }
    writeAT_IO(DRV_HD_REG, drive);
    return awaitStatus();
}

// Return codes:
// 0: Success
// 1: No drive detected
// 2: Timeout while waiting for BSY to clear
// 3: Drive exists but is not ATA-compliant
// 4: Timeout while waiting for DRQ/ERR to set
// 5: ERR bit is set
uint8_t ATAIdentify(uint8_t drive) {
    ATASelectDrive(drive);
    // IDENTIFY
    writeAT_IO(CMD_REG, 0xEC);
    // Read status
    uint8_t status = awaitStatus();

    if (status == 0) {
        return 1;
    }

    uint32_t retries = 0;
    // Wait for BSY bit to clear
    while (status & STATUS_BIT_BSY) {
        status = awaitStatus();
        if (retries > 12) {
            return 2;
        }
        retries += 1;
    }

    awaitStatus();
    uint8_t lbaMid = readAT_IO(CYL_LOW_REG);
    uint8_t lbaHi = readAT_IO(CYL_HI_REG);
    if (lbaMid || lbaHi) {
        return 3;
    }
    retries = 0;
    status = readAT_CTRL(ALT_STATUS_CTRL_REG);
    while (!(status & STATUS_BIT_DRQ) && !(status & STATUS_BIT_ERR)) {
        status = awaitStatus();
        if (retries > 12) {
            return 4;
        }
        retries += 1;
    }
    if (status & STATUS_BIT_ERR) {
        // Read and return error
        return 0x7F + readAT_IO(ERR_REG);
    }
    return 0;
}
