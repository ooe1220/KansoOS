#include "ata.h"
#include "block.h"
#include "../lib/stddef.h"
#include "../lib/stdint.h"
#include "x86/console.h"

/*=============================================================
 * ata_block_read
 *-------------------------------------------------------------
 * Read callback for the block device layer.
 *        Registered as block_dev_t.read and called indirectly by fs_read.
 *
 * Parameters:
 *     dev   : Device context pointer.
 *                      Unused (always NULL) because only one ATA drive is supported.
 *     lba   : Starting logical block address.
 *     count : Number of sectors to read (e.g., 8 for one cluster).
 *     buf   : Destination buffer (512×count bytes).
 *
 * Return values:
 *     0  : Success
 *   -1  : Failure (propagated from ata_read_lba28).
 *
 * Call path:
 *     fs_read → block_read → this callback → ata_read_lba28 (performs the disk read).
 *=============================================================*/
static int ata_block_read(void *dev, uint32_t lba, uint32_t count, void *buf)
{
    (void)dev; 
    //kprintf("count=%d",count);
    return ata_read_lba28(lba, count, buf);  /* Expected return values: 0 on success, -1 on failure. */
    //return ata_read_chs(lba, count, buf);
}

/*=============================================================
 * ata_blkdev
 *-------------------------------------------------------------
 * Block device descriptor for the ATA drive.
 *        This is an instance of block_dev_t.
 *
 *        Callers such as fs_read can work independently of the drive type.
 *        Calling read through this structure dispatches to the driver:
 *          - ata_block_read for ATA
 *          - sd_block_read for an SD card
 *          - and the corresponding callback for other devices.
 *
 * Members:
 *     .read        : Read callback.
 *                                    Set to ata_block_read.
 *                                    block_read() invokes it as b->read(...).
 *
 *     .dev         : Context pointer identifying the drive to the callback.
 *                                    NULL because only one drive is currently supported.
 *                                    Multi-drive support could store a channel number or
 *                                      a pointer to a drive descriptor.
 *
 *     .block_size  : Bytes per block (fixed at 512 for ATA).
 *                                    Lets callers determine the transfer size.
 *
 * Usage:
 *     fs_file.c registers this descriptor with g_fs_blk = &ata_blkdev.
 *      ↓
 *   block_read(g_fs_blk, lba, count, buf)
 *      ↓
 *   ata_blkdev.read(...)  →  ata_block_read(...)
 *=============================================================*/
block_dev_t ata_blkdev = {
    .read       = ata_block_read,
    .dev        = NULL,
    .block_size = 512,
};