#ifndef ATA_H
#define ATA_H

#include "lib/stdint.h"



int ata_read_chs(uint32_t lba, uint8_t sector_cnt, void* buffer);

/*
 * Read from disk using ATA PIO with LBA28.
 *
 * @param lba         Starting LBA (0–0x0FFFFFFF)
 * @param sector_cnt  Number of sectors to read (1–255)
 * @param buffer      Destination buffer address
 *
 * @return 0 on success
 *               -1 on error
 */
int ata_read_lba28(uint32_t lba, uint8_t sector_cnt, void* buffer);

int ata_read_sector(uint32_t lba, void* buffer);

int ata_write_lba28(uint32_t lba, uint8_t sector_cnt, void* buffer);

int ata_write_sector(uint32_t lba, void* buffer);

#endif /* ATA_H */

