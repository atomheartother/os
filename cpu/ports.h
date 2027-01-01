#ifndef DRIVER_PORTS_H_
# define DRIVER_PORTS_H_

#include <stdint.h>

void io_wait(void);

/* 8-bit bus operations */
unsigned char inb(const uint16_t port);
void outb(const uint16_t port, const unsigned char data);

/* 16-bit */
uint16_t inw(const uint16_t port);
void outw(const uint16_t port, const uint16_t data);
void outsw(const uint16_t port, const uint16_t data[]);

/* rep insw/outsw */
void rep_insw(const uint16_t port, uint32_t size, uint16_t dest[]);
void rep_outsw(const uint16_t port, uint32_t size, const uint16_t source[]);

#endif
