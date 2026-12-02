#ifndef STRING_H
#define STRING_H

#include "lib/stdint.h"   // size_t 

/* Get the string length. */
size_t strlen(const char *s);

/* Copy a string. */
char *strcpy(char *dst, const char *src);

/* Concatenate strings. */
char *strcat(char *dst, const char *src);

int strcmp(const char *s1, const char *s2);

int memcmp(const char* s1, const char* s2, int length);

void* memset(void* dst, uint8_t val, uint32_t len);

void* memcpy(void* dst, const void* src, uint32_t len);

#endif

