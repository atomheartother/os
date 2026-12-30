#include "multiboot.h"
#include "kmem.h"
#include "screen.h"
#include "debug.h"

extern uint32_t _kernelEnd;
extern uint32_t _kernelStart;

#define KERNEL_START (uint32_t)&_kernelStart
#define KERNEL_END (uint32_t)&_kernelEnd

/*
 * I wrote this to reserve space for the heap in my kernel
 *
 * I moved on to other things with the initrd & block device stuff but I'll likely revisit this later
 * */

multibootModule** initModules(multiboot_info_t *mbi) {
  multibootModule** modules = kmalloc(sizeof(multibootModule*) * (mbi->mods_count + 1));
  return modules;
}

int initMultibootMMap(multiboot_info_t* mbi) {
    multiboot_memory_map_t* largestAvailableRegion = 0;
    for (
        multiboot_memory_map_t* buf = (multiboot_memory_map_t*) mbi->mmap_addr;
        (uint32_t)buf < mbi->mmap_addr + mbi->mmap_length;
         buf = (multiboot_memory_map_t*)((uint32_t)buf + buf->size + sizeof(buf->size))
        ) {
      if (
          !(KERNEL_START <= buf->addr_low && KERNEL_END >= buf->addr_low + buf->len_low) &&
          buf->type == MULTIBOOT_MEMORY_AVAILABLE &&
          (!largestAvailableRegion || (buf->len_low > largestAvailableRegion->len_low && buf->len_high >= largestAvailableRegion->len_high))) {
        largestAvailableRegion = buf;
      }
    }

    if (!largestAvailableRegion) {
      printMessage("[Kernel Init] Error: No available memory.");
      return 3;
    }
    uint32_t memStart = largestAvailableRegion->addr_low;
    uint32_t memEnd = largestAvailableRegion->addr_low + largestAvailableRegion->len_low;
    if (memStart < KERNEL_END && memEnd > KERNEL_END) {
      //     |--- MEMORY ---|
      // -- KRNL --|
      memStart = KERNEL_END;
    } else if (KERNEL_START < memEnd && KERNEL_START > memStart) {
      // |--- MEMORY ---|
      //         |-- KRNL --|
      memEnd = KERNEL_START;
    } else if (KERNEL_START > memStart && KERNEL_END < memEnd) {
      // |----- MEMORY -----|
      //    |-- KRNL --|
      uint32_t startGap = KERNEL_START - memStart;
      uint32_t endGap = memEnd - KERNEL_END;
      memStart = (startGap > endGap) * memStart + (endGap > startGap) * KERNEL_END;
      memEnd = (startGap > endGap) * KERNEL_START + (endGap > startGap) * memEnd;
    }

    return 0;
}
