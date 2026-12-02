#include "bootdev.h"
#include "block.h"      /* ata_blkdev */
#include "ata.h"
#include "atapi.h"
/* #include "atapi.h" */    /* Use atapi_cd_blkdev once CD support is available. */
#include "../lib/stddef.h"       // For NULL
#include "../lib/stdint.h"
#include "../lib/memmap.h"

#define ROOTDEV_SIG_OFF 0x1FD
#define ROOTDEV_HDD     'H'
#define ROOTDEV_CD      'C'

static bootdev_type_t cached_type = BOOTDEV_NONE;
static int            cached      = 0;

extern block_dev_t ata_blkdev;
extern block_dev_t atapi_blkdev;

/* Determine the boot device type from the VBR signature once. */
bootdev_type_t bootdev_type(void)
{
    const uint8_t sig = *(const uint8_t *)(BOOTLOADER_ADDR + ROOTDEV_SIG_OFF);
   
    switch (sig) {
    case ROOTDEV_CD:
        return BOOTDEV_CD;
    default:                /* Fall back to HDD for invalid values. */
        return BOOTDEV_HDD;
    }
}

const char *bootdev_name(void)
{
    switch (bootdev_type()) {
    case BOOTDEV_HDD: return "HDD";
    case BOOTDEV_CD:  return "CD/DVD";
    default:          return "none";
    }
}

/* Return the selected device independently of the filesystem. */
block_dev_t *bootdev_get(void)
{
    switch (bootdev_type()) {
    case BOOTDEV_HDD:
        return &ata_blkdev;      /* HDD accesses go through ATA. */
    case BOOTDEV_CD:
        return &atapi_blkdev;   /* Under development and not yet usable. */
    default:
        return NULL;
    }
}