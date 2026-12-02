#include "atapi.h"         /* ATAPI driver interface */
#include "block.h"         /* Block device interface. This file bridges the two layers. */
#include "../lib/stddef.h"
#include "../lib/stdint.h"
#include "x86/console.h"

/*=============================================================
 * atapi_block_read
 *-------------------------------------------------------------
 * Expose ATAPI as a block device.
 *        The ATAPI driver is independent of the block device layer.
 *
 * Parameters:
 *     dev   : Unused.
 *     lba   : Logical block address (one block is 2048 bytes).
 *     count : Number of blocks.
 *     buf   : Destination buffer (2048 × count bytes).
 *
 * Returns 0 on success and -1 on failure.
 *=============================================================*/
static int atapi_block_read(void *dev, uint32_t lba, uint32_t count, void *buf)
{
    (void)dev;
    uint8_t *p = (uint8_t *)buf;
    for (uint32_t i = 0; i < count; i++) {
        if (atapi_read_sector(lba + i, p) < 0) {
            kprintf("atapi_block: blk %d fail\n", lba + i);
            return -1;
        }
        p += 2048;
    }
    return 0;
}

/*=============================================================
 * atapi_blkdev
 *-------------------------------------------------------------
 * Adapter that exposes ATAPI through the block device interface.
 *        fs_mount selects this descriptor or ata_blkdev.
 *
 *   .read        : atapi_block_read
 *     .dev         : NULL (fixed to a single drive).
 *     .block_size  : 2048 bytes. Keep this distinct from ATA's 512-byte blocks.
 *=============================================================*/
block_dev_t atapi_blkdev = {
    .read       = atapi_block_read,
    .dev        = NULL,
    .block_size = 2048,
};