#pragma once
#include "os.h"

// -----------------
// itoa converts an integer to a string.
// -----------------
static void itoa(int value, char *buffer) {
    char temp[12];
    int i = 0, j;
    int negative = 0;

    if (value < 0) {
        negative = 1;
        value = -value;
    }

    do {
        temp[i++] = '0' + (value % 10);
        value /= 10;
    } while (value);

    if (negative)
        temp[i++] = '-';

    for (j = 0; j < i; j++)
        buffer[j] = temp[i - j - 1];

    buffer[i] = '\0';
}

// -----------------
// printf_d (one %d conversion)
// -----------------
static void printf_d(const char *fmt, int val) {
    char buffer[128];
    char numbuf[12];
    int i = 0, j = 0;

    while (fmt[i] != '\0' && j < sizeof(buffer) - 1) {
        if (fmt[i] == '%' && fmt[i+1] == 'd') {
            itoa(val, numbuf);

            int k = 0;
            while (numbuf[k] != '\0' && j < sizeof(buffer) - 1)
                buffer[j++] = numbuf[k++];

            i += 2;
        } else {
            buffer[j++] = fmt[i++];
        }
    }
    buffer[j] = '\0';

    write(buffer);
}


// -----------------
// itoa_hex converts a hexadecimal value to a string.
// -----------------
static void itoa_hex(unsigned int value, char *buffer) {
    const char hex[] = "0123456789ABCDEF";
    buffer[0] = '0';
    buffer[1] = 'x';
    
    for (int i = 7; i >= 0; i--) {
        buffer[2 + i] = hex[value & 0xF];
        value >>= 4;
    }
    buffer[10] = '\0';
}


// -----------------
// printf_x (one %x conversion)
// -----------------
static void printf_x(const char *fmt, unsigned int val) {
    char buffer[128];
    char hexbuf[12];
    int i = 0, j = 0;

    while (fmt[i] != '\0' && j < sizeof(buffer) - 1) {
        if (fmt[i] == '%' && fmt[i+1] == 'x') {
            itoa_hex(val, hexbuf);

            int k = 0;
            while (hexbuf[k] != '\0' && j < sizeof(buffer) - 1)
                buffer[j++] = hexbuf[k++];

            i += 2;
        } else {
            buffer[j++] = fmt[i++];
        }
    }
    buffer[j] = '\0';

    write(buffer);
}



