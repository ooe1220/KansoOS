#ifndef ATAPI_H
#define ATAPI_H

#include "stdint.h"

/*
 * ATAPI device information
 */
struct atapi_dev {
    int present;                  // Device presence (1 means present)
    char model[41];               // Model name (NUL-terminated, at most 40 characters)
    // Add fields such as capacity and LBA support as needed.
};


struct atapi_dev atapi_detect(void);

int atapi_read_sector(uint32_t lba, uint8_t *buf);
int atapi_set_max_speed(void);

#endif /* ATAPI_H */
