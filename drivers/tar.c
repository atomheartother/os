#include "tar.h"
#include "kstring.h"

uint32_t intFromTarOctal(char* buf, uint8_t size) {
  // Check the buffer is zero-terminated
  uint32_t n = 0;

  for (uint8_t i=0; i < size ; i += 1) {
    if (buf[i] < '0' || buf[i] > '7') return n;
    n = n * 010 + (buf[i] - '0');
  }
  // number wasn't 0-terminated, we return 0
  return 0;
}

char* getTarContentStart(tarHeader* header) {
    return (char*)header + sizeof(tarHeader);
}

tarHeader* getNextTarHeader(tarHeader* header) {
    uint32_t size = intFromTarOctal(header->size, 12);
    uint8_t blocks = (size + 511)/512;
    return header + blocks + 1;
}

tarHeader* getFileByName(tarHeader* header, char* filename) {
    // Browse files
    while (header && *(header->name)) {
        if (!strcmp(header->name, filename)) {
            return header;
        }
        header = getNextTarHeader(header);
    }
    return 0;
}
