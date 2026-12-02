#include "lib/string.h"

/* String length */
size_t strlen(const char *s) {
    size_t len = 0;
    while (s[len] != '\0') {
        len++;
    }
    return len;
}

/*
 * Copy a string.
 * Parameters:
 *     dst : Start of the destination string buffer.
 *     src : Start of the NUL-terminated source string.
 *
 * Returns:
 *     dst (start of the destination buffer).
 */
char *strcpy(char *dst, const char *src) {
    char *ret = dst;
    while (*src != '\0') {
        *dst = *src;
        dst++;
        src++;
    }
    *dst = '\0';
    return ret;
}

/*
 * Append src to the end of the string in dst.
 * Parameters:
 *     dst : Start of the destination string buffer.
 *                 Provide enough space to append src.
 *     src : Start of the NUL-terminated string to append.
 *
 * Returns:
 *     dst (start of the destination buffer).
 */
char *strcat(char *dst, const char *src) {
    char *p = dst + strlen(dst); // p points to the '\0' terminator of dst.
    while (*src != '\0') {
        *p = *src;
        p++;
        src++;
    }
    *p = '\0';
    return dst;
}

int strcmp(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) {  // Advance while the characters match.
        s1++;
        s2++;
    }
    // Return the difference between the first mismatched characters.
    return (uint8_t)(*s1) - (uint8_t)(*s2);
}

// Compare strings.
int memcmp(const char* s1, const char* s2, int length) {
    int i;
    for (i = 0; i < length; i++) {
        if (s1[i] != s2[i]) {
            return s1[i] - s2[i];
        }
    }
    return 0;
}

void* memset(void* dst, uint8_t val, uint32_t len) {
    uint8_t* p = (uint8_t*)dst;
    uint32_t i;

    // 1. Write one byte at a time until the address is four-byte aligned.
    while (len > 0 && ((uint32_t)p & 3) != 0) {
        *p++ = val;
        len--;
    }

    // 2. Write four bytes at a time.
    uint32_t val32 = (val << 24) | (val << 16) | (val << 8) | val;
    uint32_t* p32 = (uint32_t*)p;
    while (len >= 4) {
        *p32++ = val32;
        len -= 4;
    }

    // 3. Write the remaining bytes individually.
    p = (uint8_t*)p32;
    while (len > 0) {
        *p++ = val;
        len--;
    }

    return dst;
}

/*
void* memset(void* dst, uint8_t val, uint32_t len) {
    uint8_t* p = (uint8_t*)dst; // Use uint8_t so pointer arithmetic advances by one byte.
    for (uint32_t i = 0; i < len; i++) {
        p[i] = val;
    }
    return dst;
}
*/

void* memcpy(void* dst, const void* src, uint32_t len) {
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;

    // Once aligned, copy 32 bits at a time.
    while (len > 0 && (((uint32_t)d & 3) || ((uint32_t)s & 3))) {
        *d++ = *s++;
        len--;
    }

    uint32_t* d32 = (uint32_t*)d;
    const uint32_t* s32 = (const uint32_t*)src;
    while (len >= 4) {
        *d32++ = *s32++;
        len -= 4;
    }

    d = (uint8_t*)d32;
    s = (const uint8_t*)s32;
    while (len > 0) {
        *d++ = *s++;
        len--;
    }

    return dst;
}
/*
void* memcpy(void* dst, const void* src, uint32_t len) {
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;
    for (uint32_t i = 0; i < len; i++) {
        d[i] = s[i];
    }
    return dst;
}
*/

