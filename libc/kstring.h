#ifndef KSTRING_H_
# define KSTRING_H_

#include <stdint.h>

uint32_t strlen(char s[]);
uint8_t strcmp(char s1[], char s2[]);
uint8_t strncmp(char s1[], char s2[], uint32_t len);
uint8_t strEndsWith(char s[], char suffix[]);
void reverse(char s[]);
void int_to_ascii(int n, char str[]);
void uint_to_ascii(uint32_t n, char str[]);

#endif
