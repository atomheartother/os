#include "paging.h"
#include "screen.h"
#include "isr.h"
#include "shell.h"
#include "multiboot.h"
#include "debug.h"
#include "kstring.h"
#include "tar.h"

#include "ata.h"

extern uint32_t _kernelEnd;
extern uint32_t _kernelStart;

#define CHECK_FLAG(flags,bit)   ((flags) & (1 << (bit)))
#define KERNEL_START (uint32_t)&_kernelStart
#define KERNEL_END (uint32_t)&_kernelEnd

void printOk() {
    setVideoMode(GREEN_ON_BLACK);
    printMessage(" OK!");
    setVideoMode(WHITE_ON_BLACK);
    newline();
}

int kernel_main(uint32_t magic, multiboot_info_t* mbi) {
    isrInstall();
    irqInstall();
    installPaging();
    setVideoMode(WHITE_ON_BLACK);
    clearScreen();

    printMessage("Checking kernel magic...");
    if (magic != 0x2BADB002) {
      printMessage("[Kernel Init] Error: This OS must be started in a multiboot context.");
      return 1;
    }
    printOk();

    printMessage("Checking kernel mod count...");
    if (mbi->mods_count < 1) {
      printMessage("[Kernel Init] Error: There should be one provided module (initrd)");
      return 2;
    }
    printOk();

    printMessage("Checking mmap...");
    if (!CHECK_FLAG(mbi->flags, 6)) {
      printMessage("[Kernel Init] Error: BIOS did not provide us with a memory map.");
      return 3;
    }
    printOk();


    printMessage("Reading multiboot memory map...");
    int mbiMmapCheck = initMultibootMMap(mbi);
    if (mbiMmapCheck) {
        return mbiMmapCheck;
    }
    printOk();


    if (CHECK_FLAG(mbi->flags, 7)) {
      printMessage("drives_length: ");
      printHex(mbi->drives_length);
      newline();
      printMessage("drives_addr: ");
      printHex(mbi->drives_addr);
      newline();
      newline();
    }

    if (!CHECK_FLAG(mbi->flags, 3)) {
      printMessage("[Kernel Init] Error: Module list is not valid, can't access initrd modules.");
      return 4;
    }

    printMessage("Looking for os.initrd...");
    // Now we need to find os.initrd which we set in grub.cfg
    // In theory this should be the one and only module right now
      uint32_t i;
      multibootModule* m;
      tarHeader* initrdTar = 0;
      for (
            i = 0, m = (multibootModule*) mbi->mods_addr;
            i < mbi->mods_count;
            i++, m++
          ) {
        char* id = (char*)m->str;
        if (id && (!strcmp(id, "initrd") || !strcmp(id, "build/os.initrd"))) {
            initrdTar = (tarHeader*)m->start;
            break;
        }
      }
    if (!initrdTar) {
        printMessage("[Kernel error]: Couldn't find os.initrd, we need it to ls/cat initrd files.");
        return 5;
    }
    printOk();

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
            }
        }
    }

    shellInit(initrdTar);
    return 0;
}
