#include "kstring.h"

uint32_t strlen(char s[]) {
    uint32_t i = 0;
    while (s[i] != '\0') ++i;
    return i;
}

void reverse(char s[]) {
    int c, i, j;
    for (i = 0, j = strlen(s)-1; i < j; i++, j--) {
        c = s[i];
        s[i] = s[j];
        s[j] = c;
    }
}

void int_to_ascii(int n, char str[]) {
    int i, sign;
    if ((sign = n) < 0) n = -n;
    i = 0;
    do {
        str[i++] = n % 10 + '0';
    } while ((n /= 10) > 0);

    if (sign < 0) str[i++] = '-';
    str[i] = '\0';

    reverse(str);
}

void uint_to_ascii(uint32_t n, char str[]) {
    uint32_t i = 0;
    do {
        str[i++] = n % 10 + '0';
    } while ((n /= 10) > 0);

    str[i] = '\0';

    reverse(str);
}

uint8_t strcmp(char s1[], char s2[]) {
    uint32_t i = 0;
    while (s1[i] && s1[i] == s2[i]) {
        i++;
    }
    return (s1[i] - s2[i]);
}

uint8_t strncmp(char s1[], char s2[], uint32_t len) {
    uint32_t i = 0;
    while (len - i) {
        if (s1[i] != s2[i]) {
            return 1;
        }
        i += 1;
    }
    return 0;
}

uint8_t strEndsWith(char s[], char suffix[]) {
    // align both strings
    s += strlen(s) - strlen(suffix);
    return strcmp(s, suffix);
}
