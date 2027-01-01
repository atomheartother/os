#include "ports.h"

unsigned char inb(const uint16_t port) {
    unsigned char result;
    asm volatile(
            "in %%dx, %%al"
            : "=a" (result)
            : "d" (port)
    );
    return result;
}

uint16_t inw(const uint16_t port) {
    uint16_t result;
    asm volatile(
            "in %%dx, %%ax"
            : "=a" (result)
            : "d" (port)
    );
    return result;
}

void outb(const uint16_t port, const unsigned char data) {
    asm volatile (
            "out %%al, %%dx"
            :
            : "a" (data), "d" (port)
            : "memory"
    );
}

void outw(const uint16_t port, const uint16_t data) {
    asm volatile (
            "out %%ax, %%dx"
            :
            : "a" (data), "d" (port)
            : "memory"
    );
}

void outsw(const uint16_t port, const uint16_t data[]) {
    asm volatile (
            "cld\t\n"
            "outsw"
            : "+S" (data)
            : "d" (port)
            : "memory", "cc"
    );
}

void io_wait(void)
{
    /* Port 0x80 is used for 'checkpoints' during POST. */
    /* The Linux kernel seems to think it is free for use :-/ */
    asm volatile (
            "outb %%al, $0x80"
            :
            : "a"(0)
    );
}

void rep_insw(const uint16_t port, uint32_t size, uint16_t dest[]) {
    asm volatile (
            "cld\n\t"
            "rep insw"
            : "+c" (size), "+D" (dest)
            : "d" (port)
            : "memory", "cc"
    );
}

void rep_outsw(const uint16_t port, uint32_t size, const uint16_t source[]) {
    asm volatile (
            "cld\n\t"
            "rep outsw"
            : "+S" (source), "+c" (size)
            : "d" (port)
            : "memory", "cc"
    );
}
