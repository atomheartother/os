#include "ports.h"

unsigned char inb(const uint16_t port) {
    unsigned char result;
    __asm__("in %%dx, %%al" : "=a" (result) : "d" (port));
    return result;
}

uint16_t inw(const uint16_t port) {
    uint16_t result;
    __asm__("in %%dx, %%ax" : "=a" (result) : "d" (port));
    return result;
}

void outb(const uint16_t port, const unsigned char data) {
    __asm__ volatile ("out %%al, %%dx" : : "a" (data), "d" (port) : "memory");
}

void outw(const uint16_t port, const uint16_t data) {
    __asm__ volatile ("out %%ax, %%dx" : : "a" (data), "d" (port) : "memory");
}

void io_wait(void)
{
    /* Port 0x80 is used for 'checkpoints' during POST. */
    /* The Linux kernel seems to think it is free for use :-/ */
    asm volatile ( "outb %%al, $0x80" : : "a"(0) );
}
