#include "ata.h"
#include "ports.h"
#include "screen.h"

#define ATA_IO_BASE 0x1F0
#define ATA_CTRL_BASE 0x3F6

// Register offsets
#define DATA_REG 0
#define ERR_RREG 1
#define FEAT_WREG 1
#define SECT_CNT_REG 2
#define SECT_NBR_RREG 3
#define LBA_LO_REG 3
#define LBA_MID_REG 4
#define CYL_LO_REG 4
#define LBA_HI_REG 5
#define CYL_HI_REG 5
#define DRV_HD_REG 6
#define STATUS_REG 7
#define CMD_REG 7

#define STATUS_BIT_ERR 1
#define STATUS_BIT_IDX 1 << 1
#define STATUS_BIT_CORR 1 << 2
#define STATUS_BIT_DRQ 1 << 3
#define STATUS_BIT_SRV 1 << 4
#define STATUS_BIT_DF 1 << 5
#define STATUS_BIT_RDY 1 << 6
#define STATUS_BIT_BSY 1 << 7

#define MAX_RETRIES 256

static uint8_t readAT_IO(uint8_t offset);
static uint8_t readAT_CTRL(uint8_t offset);
static void writeAT_IO(uint8_t offset, uint8_t data);
static uint8_t awaitNotBusy();

uint8_t selectedDrive = 0x0;

// NOT for 0 (data), data will be separate
uint8_t readAT_IO(uint8_t offset) {
    return inb(ATA_IO_BASE + offset);
}

uint8_t readAT_CTRL(uint8_t offset) {
    return inb(ATA_CTRL_BASE + offset);
}

void writeAT_IO(uint8_t offset, uint8_t data) {
    // Write
    outb(ATA_IO_BASE + offset, data);
    // Flush the cache
    outb(ATA_IO_BASE + CMD_REG, 0xE7);
    // Await busy
    awaitNotBusy();
}

void readATData(uint16_t buffer[], uint32_t size) {
    rep_insw(ATA_IO_BASE + DATA_REG, size, buffer);
}

// Do 4 ALT reads to wait for the drive
// We sometimes use this just to wait and dump the status
uint8_t awaitStatus() {
    uint8_t i=0;
    while (i < 4) {
        readAT_CTRL(ALT_STATUS_CTRL_REG);
        i += 1;
    }
    return readAT_IO(STATUS_REG);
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
    selectedDrive = drive;
    return awaitStatus();
}

uint8_t awaitNotBusy() {
    uint8_t status = awaitStatus();
    uint32_t retries = 0;
    // Wait for BSY bit to clear
    while (status & STATUS_BIT_BSY) {
        status = awaitStatus();
        if (retries > MAX_RETRIES) {
            return 2;
        }
        retries += 1;
    }
    return 0;
}

// Return codes:
// 0: Success
// 1: No drive detected
// 2: Timeout while waiting for BSY to clear
// 3: Drive exists but is not ATA-compliant
// 4: Timeout while waiting for DRQ/ERR to set
// 5: ERR bit is set
uint8_t ATAIdentify(uint8_t drive, uint16_t identifyData[256]) {
    ATASelectDrive(drive);
    // IDENTIFY
    writeAT_IO(CMD_REG, 0xEC);
    // Read status
    uint8_t status = awaitStatus();

    if (status == 0) {
        return 1;
    }

    awaitNotBusy();

    uint8_t lbaMid = readAT_IO(LBA_MID_REG);
    uint8_t lbaHi = readAT_IO(LBA_HI_REG);
    if (lbaMid || lbaHi) {
        return 3;
    }
    uint32_t retries = 0;
    status = readAT_CTRL(ALT_STATUS_CTRL_REG);
    while (!(status & STATUS_BIT_DRQ) && !(status & STATUS_BIT_ERR)) {
        status = awaitStatus();
        if (retries > MAX_RETRIES) {
            return 4;
        }
        retries += 1;
    }
    if (status & STATUS_BIT_ERR) {
        // Read and return error
        return 0x7F + readAT_IO(ERR_RREG);
    }
    readATData(identifyData, 256);
    return 0;
}

void ATAPrintSerial(uint16_t identityBuffer[256]) {
    char convertedSerial[21];

    for (uint32_t i = 0; i < 10; ++i) {
        uint16_t word = identityBuffer[10 + i];
        convertedSerial[i * 2] = (char)(word >> 8);
        convertedSerial[i * 2 + 1] = (char)(word & 0xFF);
    }
    convertedSerial[20] = '\0';
    printMessage(convertedSerial);
}

uint32_t ATAGetSectorCount(uint16_t identityBuffer[256]) {
    return (identityBuffer[60] << 16) + identityBuffer[61];
}

uint8_t ATACheckLBASupport(uint16_t identityBuffer[256]) {
    return !!(identityBuffer[49] & (1 << 9));
}
