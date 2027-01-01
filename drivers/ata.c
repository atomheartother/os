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

#define ALT_STATUS_CTRL_REG 0
#define DEVICE_CTRL_REG 0
#define DRIVE_ADDR_CTRL_REG 1

// Status bitfields
#define STATUS_BIT_ERR 1
#define STATUS_BIT_IDX 1 << 1
#define STATUS_BIT_CORR 1 << 2
#define STATUS_BIT_DRQ 1 << 3
#define STATUS_BIT_SRV 1 << 4
#define STATUS_BIT_DF 1 << 5
#define STATUS_BIT_RDY 1 << 6
#define STATUS_BIT_BSY 1 << 7

// Macro to always give the right magic bit to select a drive
#define SELECT_DRIVE(slave, lba) 0xA0 | (lba << 6) | (slave << 4)

#define MAX_RETRIES 256

static uint8_t readAT_IO(uint8_t offset);
static uint8_t readAT_CTRL(uint8_t offset);
static void writeAT_IO(uint8_t offset, uint8_t data);
static uint8_t awaitNotBusy();
static uint8_t awaitDRQ();
static uint8_t readATData(uint16_t buffer[], uint8_t sectorcount);
static uint8_t writeATData(uint16_t buffer[], uint8_t sectorcount);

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
}

uint8_t readATData(uint16_t buffer[], uint8_t sectorcount) {
    if (sectorcount == 0) return 0;
    uint8_t status;
    while (sectorcount) {
        status = awaitDRQ();
        if (status) {
            return status;
        }
        rep_insw(ATA_IO_BASE + DATA_REG, 256, buffer);
        buffer += 256;
        sectorcount -= 1;
    }
    return awaitNotBusy();
}

uint8_t writeATData(uint16_t buffer[], uint8_t sectorcount) {
    if (sectorcount == 0) return 0;
    uint8_t status;
    while (sectorcount) {
        status = awaitDRQ();
        if (status) {
            return status;
        }
        rep_outsw(ATA_IO_BASE + DATA_REG, 256, buffer);
        buffer += 256;
        sectorcount -= 1;
    }
    return awaitNotBusy();
}

// Do 4 ALT reads to wait for the drive
// We sometimes use this just to wait and dump the status
uint8_t awaitStatus() {
    uint8_t i=0;
    while (i < 4) {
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
    if (drive != selectedDrive) {
        writeAT_IO(DRV_HD_REG, drive);
        selectedDrive = drive;
    }
    uint8_t status = awaitStatus();
    if (status & STATUS_BIT_ERR) {
        return status;
    }
    return 0;
}

uint8_t awaitNotBusy() {
    uint8_t status = awaitStatus();
    uint32_t retries = 0;
    // Wait for BSY bit to clear
    while (status & STATUS_BIT_BSY) {
        status = awaitStatus();
        if (retries > MAX_RETRIES) {
            return status;
        }
        retries += 1;
    }
    return 0;
}

uint8_t awaitDRQ() {
    uint8_t status = awaitStatus();
    uint32_t retries = 0;
    // Wait for either DRQ or ERR to be set
    while (!(status & STATUS_BIT_DRQ) && !(status & STATUS_BIT_ERR)) {
        status = awaitStatus();
        if (retries > MAX_RETRIES) {
            return 0x7F;
        }
        retries += 1;
    }
    if ((status & STATUS_BIT_ERR) || (status & STATUS_BIT_DF)) {
        return status;
    }
    return 0;
}

uint8_t ATAReadData(uint8_t slave, uint32_t lba, uint8_t sectorcount, uint16_t buffer[]) {
    // Select the drive
    uint8_t status = ATASelectDrive(SELECT_DRIVE(slave, 1) | ((lba >> 24) & 0x0F));
    if (status) {
        return status;
    }
    // Write a NUL, mostly useless but it's the spec
    writeAT_IO(FEAT_WREG, 0);
    // Write the number of sectors we want to read
    writeAT_IO(SECT_CNT_REG, sectorcount);
    // Write where to START from (the LBA, logical base address)
    writeAT_IO(LBA_LO_REG, lba & 0xFF);
    writeAT_IO(LBA_MID_REG, (lba >> 8) & 0xFF);
    writeAT_IO(LBA_HI_REG, (lba >> 16) & 0xFF);
    // Send the READ command
    writeAT_IO(CMD_REG, 0x20);
    status = awaitNotBusy();
    if (status) {
        return status;
    }
    status = awaitDRQ();
    if (status) {
        return status;
    }
    return readATData(buffer, sectorcount);
}

uint8_t ATAWriteData(uint8_t slave, uint32_t lba, uint8_t sectorcount, uint16_t buffer[]) {
    // Select the drive
    uint8_t status = ATASelectDrive(SELECT_DRIVE(slave, 1) | ((lba >> 24) & 0x0F));
    if (status) {
        return status;
    }
    // Write a NUL, mostly useless but it's the spec
    writeAT_IO(FEAT_WREG, 0);
    // Write the number of sectors we want to write
    writeAT_IO(SECT_CNT_REG, sectorcount);
    // Write where to START from (the LBA, logical base address)
    writeAT_IO(LBA_LO_REG, lba & 0xFF);
    writeAT_IO(LBA_MID_REG, (lba >> 8) & 0xFF);
    writeAT_IO(LBA_HI_REG, (lba >> 16) & 0xFF);
    // Send the WRITE SECTOR(S) command
    writeAT_IO(CMD_REG, 0x30);
    awaitNotBusy();
    status = writeATData(buffer, sectorcount);
    if (status) {
        return status;
    }
    status = awaitNotBusy();
    if (status) {
        return status;
    }
    // Flush
    writeAT_IO(CMD_REG, 0xE7);

    status = awaitStatus();
    if (status & STATUS_BIT_ERR) {
        return status;
    }

    return awaitNotBusy();
}

// Return codes:
// 0: Success
// 1: No drive detected
// 2: Timeout while waiting for BSY to clear
// 3: Drive exists but is not ATA-compliant
// 4: Timeout while waiting for DRQ/ERR to set
// 5: ERR bit is set
uint8_t ATAIdentify(uint8_t slave, uint16_t identifyData[256]) {
    uint8_t status = ATASelectDrive(SELECT_DRIVE(slave, 0));
    if (status) {
        return status;
    }
    // IDENTIFY
    writeAT_IO(CMD_REG, 0xEC);
    // Read status
    status = awaitStatus();

    if (status & STATUS_BIT_ERR) {
        return status;
    }

    status = awaitNotBusy();

    if (status) {
        return status;
    }

    uint8_t lbaMid = readAT_IO(LBA_MID_REG);
    uint8_t lbaHi = readAT_IO(LBA_HI_REG);
    if (lbaMid || lbaHi) {
        return STATUS_BIT_ERR;
    }
    status = awaitDRQ();
    if (status) {
        return status;
    }
    return readATData(identifyData, 1);
}

void LegibleToATABuffer(char source[], uint16_t dest[], uint32_t length, uint8_t REVERT_BYTES) {
    if (length % 2) {
        // If the length is odd, we fit the last word with the last byte value,
        // then ignore that byte for the following loop
        length -= 1;
        dest[length/2] = source[length - 1];
    };
    for (uint32_t i = 0; i < length; i += 2) {
        uint16_t word = (source[i] << (8 * !REVERT_BYTES)) + (source[i+1] << (8 * !!REVERT_BYTES));
        dest[i/2] = word;
    }
}

void ATABufferToLegible(uint16_t source[], char dest[], uint32_t sourceSize, uint8_t REVERT_BYTES) {
    for (uint32_t i = 0; i < sourceSize; ++i) {
        uint16_t word = source[i];
        dest[i * 2 + !!REVERT_BYTES] = (char)(word >> 8);
        dest[i * 2 + !REVERT_BYTES] = (char)(word & 0xFF);
    }
    dest[sourceSize * 2] = '\0';
}

void ATAPrintSerial(uint16_t identityBuffer[256]) {
    char convertedSerial[21];

    ATABufferToLegible(identityBuffer + 10, convertedSerial, 10, 0);
    printMessage(convertedSerial);
}

uint32_t ATAGetSectorCount(uint16_t identityBuffer[256]) {
    return ((uint32_t)identityBuffer[61] << 16) + identityBuffer[60];
}

uint8_t ATACheckLBASupport(uint16_t identityBuffer[256]) {
    return !!(identityBuffer[49] & (1 << 9));
}
