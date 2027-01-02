#include "ext2.h"
#include "ata.h"
#include "debug.h"

uint8_t readSuperblock() {
    Ext2Superblock superblock;

    uint8_t status = ATAReadData(0, 2, 2, (uint16_t*)&superblock);
    if (status) {
        return status;
    }

    return 0;
}
