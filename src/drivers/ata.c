#include "ata.h"
#include "x86/io.h"
#include "../x86/console.h" // debug

#define HPC 16   // Heads per cylinder
#define SPT 63   // Sectors per track

/* Wait for BSY to clear. */
static int ata_wait_ready(void) {
    while (1) {
        uint8_t s = inb(0x1F7);
        if (s == 0xFF) return -1;          // Exit if no device is present.
        if (!(s & 0x80) && (s & 0x40)) return 0; // !BSY && DRDY
    }
}

static int ata_wait_drq(void) {
    for (int t = 0; t < 1000000; t++) {
        uint8_t s = inb(0x1F7);
        if (s & 0x80)       continue;    // Other status bits are invalid while BSY is set.
        if (s & 0x20)       return -2;    // DF
        if (s & 0x08)       return 0;     // Give DRQ precedence when asserted.
        if (s & 0x01)       return -1;    // Treat ERR as an error only if DRQ is clear.
    }
    return -3;
}

int ata_read_chs(uint32_t lba, uint8_t sector_cnt, void* buffer) {
    if (sector_cnt == 0) return -1;
    //kprintf("chs cnt=%d\n", sector_cnt);

    uint8_t  sec  = (lba % SPT) + 1;
    uint32_t tmp  = lba / SPT;
    uint8_t  head = tmp % HPC;
    uint16_t cyl  = tmp / HPC;

    uint16_t* buf = (uint16_t*)buffer;

    if (ata_wait_ready() != 0) return -1;
    outb(0x1F6, 0xA0 | (head & 0x0F));
    inb(0x3F6); inb(0x3F6); inb(0x3F6); inb(0x3F6);

    if (ata_wait_ready() != 0) return -1;
    outb(0x1F2, sector_cnt);           // Variable sector count
    outb(0x1F3, sec);
    outb(0x1F4, cyl & 0xFF);
    outb(0x1F5, cyl >> 8);
    outb(0x1F7, 0x20);
    inb(0x3F6); inb(0x3F6); inb(0x3F6); inb(0x3F6);

    for (int s = 0; s < sector_cnt; s++) {
        int r = ata_wait_drq();
        if (r != 0) {
            kprintf("[ATA CHS] ERR status=0x%x err=0x%x\n", inb(0x1F7), inb(0x1F1));
            return -1;
        }
        for (int i = 0; i < 256; i++) buf[i] = inw(0x1F0);
        buf += 256;
    }
    return 0;
}


/* Read 1–255 sectors using LBA28. */
int ata_read_lba28(uint32_t lba, uint8_t sector_cnt, void* buffer) {
    uint16_t* buf = (uint16_t*)buffer;

    //kprintf("[ATA] lba=%u cnt=%d sel=0x%x st=0x%x err=0x%x\n",
    //                            lba, sector_cnt, 0xE0 | ((lba >> 24) & 0x0F),inb(0x1F7), inb(0x1F1));
    //kprintf("lba");
    if(ata_wait_ready()!=0)return -1;

    outb(0x1F6, 0xE0 | ((lba >> 24) & 0x0F)); // Select the drive.
    inb(0x3F6); inb(0x3F6); inb(0x3F6); inb(0x3F6);

     if(ata_wait_ready()!=0)return -1;

    outb(0x1F2, sector_cnt);                   // Sector count
    outb(0x1F3, lba & 0xFF);                   // Low eight LBA bits
    outb(0x1F4, (lba >> 8) & 0xFF);            // Middle eight LBA bits
    outb(0x1F5, (lba >> 16) & 0xFF);           // High eight LBA bits
    outb(0x1F7, 0x20);                         // READ SECTORS command

    inb(0x3F6); inb(0x3F6); inb(0x3F6); inb(0x3F6);

    for (int s = 0; s < sector_cnt; s++) {

        int r = ata_wait_drq();
        if (r < 0){
            if (r == -1)kprintf("[ATA Driver] device ERR, status=0x%x  err=0x%x \n",inb(0x1F7),inb(0x1F1));
            else if (r == -2) kputs("[ATA Driver] drive fault (DF)\n");
            else              kputs("[ATA Driver] DRQ timeout \n");
            return -1;
        }

        for (int i = 0; i < 256; i++) { // Read one 16-bit word at a time. One 512-byte sector contains 256 words.
            buf[i] = inw(0x1F0);
        }
        buf += 256;
         if(ata_wait_ready()!=0)return -1;
    }

    return 0;
}

/* Write 1–255 sectors using LBA28. */
int ata_write_lba28(uint32_t lba, uint8_t sector_cnt, void* buffer) {
    const uint16_t* buf = (const uint16_t*)buffer;

    ata_wait_ready();

    // Select the drive.
    outb(0x1F6, 0xE0 | ((lba >> 24) & 0x0F));
    outb(0x1F2, sector_cnt);           // Sector count
    outb(0x1F3, lba & 0xFF);           // Low eight LBA bits
    outb(0x1F4, (lba >> 8) & 0xFF);    // Middle eight LBA bits
    outb(0x1F5, (lba >> 16) & 0xFF);   // High eight LBA bits
    outb(0x1F7, 0x30);                 // WRITE SECTORS command

    for (int s = 0; s < sector_cnt; s++) {
        if (ata_wait_drq() < 0)
            return -1;

        for (int i = 0; i < 256; i++) { // One 512-byte sector contains 256 words.
            outw(0x1F0, buf[i]);
        }
        buf += 256;
    }

    // Wait for the write to complete.
    ata_wait_ready();

    return 0;
}
/* Read one sector. */
int ata_read_sector(uint32_t lba, void* buffer) {
    return ata_read_lba28(lba, 1, buffer);
    //return ata_read_chs(lba, buffer);
}

/* Write one sector. */
int ata_write_sector(uint32_t lba, void* buffer) {
    return ata_write_lba28(lba, 1, buffer);
}

