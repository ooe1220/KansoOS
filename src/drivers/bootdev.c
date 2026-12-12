#include "bootdev.h"
#include "block.h"      /* ata_blkdev */
#include "ata.h"
#include "atapi.h"
/* #include "atapi.h" */    /* CD 対応できたら atapi_cd_blkdev */
#include "../lib/stddef.h"       // NULL のため
#include "../lib/stdint.h"
#include "../lib/memmap.h"
#include "kernel/boot_info.h"

#define ROOTDEV_SIG_OFF 0x1FD
#define ROOTDEV_HDD     'H'
#define ROOTDEV_CD      'C'

static bootdev_type_t cached_type = BOOTDEV_NONE;
static int            cached      = 0;

extern block_dev_t ata_blkdev;
extern block_dev_t atapi_blkdev;

/* VBR の sig を見て種別を決める（一度だけ判定） */
bootdev_type_t bootdev_type(void)
{
    //const uint8_t sig = *(const uint8_t *)(BOOTLOADER_ADDR + ROOTDEV_SIG_OFF);

    boot_info_t* boot_info = (boot_info_t*)(*(uint32_t*)0x800A);
    const uint8_t sig = boot_info->boot_media;
   
    switch (sig) {
    case ROOTDEV_CD:
        return BOOTDEV_CD;
    default:                /* 不正値も安全側で HDD 扱い */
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

/* 「今どの dev を使うか」だけを返す。FS のことは知らない */
block_dev_t *bootdev_get(void)
{
    switch (bootdev_type()) {
    case BOOTDEV_HDD:
        return &ata_blkdev;      /* HDD = ATA 経由 */
    case BOOTDEV_CD:
        return &atapi_blkdev;   /* 開発中：まだ使えない */
    default:
        return NULL;
    }
}