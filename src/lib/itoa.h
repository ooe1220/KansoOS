#ifndef LIB_ITOA_H
#define LIB_ITOA_H

/**
 * Convert a signed integer to a string.
 * @param value   Input integer
 * @param buffer  Output string buffer allocated by the caller
 */
void itoa(int value, char *buffer);

/**
 * Convert an unsigned integer to a string in the specified base.
 * @param value   Input unsigned integer
 * @param buffer  Output string buffer allocated by the caller
 * @param base    Base (2–16)
 */
void utoa(unsigned int value, char *buffer, int base);

#endif
