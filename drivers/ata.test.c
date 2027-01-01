#include "screen.h"
#include "debug.h"
#include "kstring.h"
#include "ata.h"

uint8_t ATATest() {
    if (ATAFloatingBus()) {
        printMessage("[ATA]: Floating bus, aborting.");
        return 7;
    }

    {
        uint16_t identifyData[256];
        uint8_t status = ATAIdentify(0, identifyData);
        printMessage("ATA IDENTIFY status: ");
        printHex(status);
        newline();

        printMessage("Detected ATA drive, serial number: ");
        ATAPrintSerial(identifyData);
        newline();

        printMessage("Addressable sectors: ");
        printHex(ATAGetSectorCount(identifyData));
        newline();

        ATACheckLBASupport(identifyData);
        {
            char* str = "A mask covered your eyes and you move like crazy to your favorite song.";
            uint16_t DATA[256] = {0};
            LegibleToATABuffer(str, DATA, strlen(str) + 1, 1);
            uint8_t status = ATAWriteData(0, 52, 1, DATA);
            printMessage("Write status: ");
            printHex(status);
            newline();
        }
        {
            uint16_t DATA[256] = {0};
            char TEXT[513];
            uint8_t status = ATAReadData(0, 52, 1, DATA);
            printMessage("Read status: ");
            printHex(status);
            newline();
            if (status == 0) {
                ATABufferToLegible(DATA, TEXT, 256, 1);
                printMessage(TEXT);
                newline();
            } else {
                printMessage("Read failed; buffer not printed.");
                newline();
                return 1;
            }
        }
    }
    return 0;
}
