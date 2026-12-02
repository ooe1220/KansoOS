#ifndef _DRIVERS_BLOCK_H
#define _DRIVERS_BLOCK_H

#include "../lib/stdint.h"

/* Block device operations. Only read is currently provided. */
typedef struct block_dev {
    /* dev: Driver-specific context (NULL or a channel number for ATA, a drive descriptor for ATAPI). */
    int  (*read)(void *dev, uint32_t lba, uint32_t count, void *buf);
    void *dev;
    uint32_t block_size;   /* Initially fixed at 512 bytes. */
} block_dev_t;

/* Common wrapper that reads count sectors starting at LBA. */
static inline int block_read(block_dev_t *b,
                             uint32_t lba,
                             uint32_t count,
                             void *buf)
{
    if (!b || !b->read) return -1;
    return b->read(b->dev, lba, count, buf);
}

#endif /* _DRIVERS_BLOCK_H */