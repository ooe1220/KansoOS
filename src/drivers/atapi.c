#include "x86/io.h"
#include "atapi.h"
#include "string.h"
#include "debug/debug_print.h"

#define ATA_DATA    0x170
#define ATA_FEAT    0x171
#define ATA_BC_LOW  0x174
#define ATA_BC_HIGH 0x175
#define ATA_DEV     0x176
#define ATA_CMD     0x177

#define DEV_MASTER  0xA0
#define ST_ERR      0x01
#define ST_DRQ      0x08
#define ST_BSY      0x80

#define CMD_IDENTIFY    0xA1
#define CMD_PACKET      0xA0
#define CMD_READ_10     0x28

#define SECTOR_SIZE 2048

static inline void io_wait(void) {
    outb(0x80, 0);
}

// Wait for the device to request a data transfer (DRQ).
// Returns 0 when ready and -1 on error or timeout.
static int wait_drq(void) {
    for (int i = 0; i < 1000000; i++) {
        uint8_t s = inb(ATA_CMD);
        if (s & ST_ERR) return -1;
        if (!(s & ST_BSY) && (s & ST_DRQ)) return 0;
        io_wait();
    }
    return -1;
}

struct atapi_dev atapi_detect(void) {
    struct atapi_dev dev = {0};

    // Select the first drive.
    outb(ATA_DEV, DEV_MASTER);
    io_wait();
    io_wait();

    // Issue IDENTIFY PACKET DEVICE to request identification data.
    outb(ATA_CMD, CMD_IDENTIFY); 
    io_wait();
    io_wait();

    // Check the response (0x00 means no response and no device).
    uint8_t st = inb(ATA_CMD);
    if (st == 0x00) {
        return dev;
    }

    dev.present = 1;
    
    wait_drq();

    // Read all 256 words (512 bytes) of IDENTIFY data from the data port.
    uint16_t id[256];
    for (int i = 0; i < 256; i++) {
        id[i] = inw(ATA_DATA);
    }

    // Extract only the drive model name (words 27–46).
    int k = 0;
    for (int i = 27; i <= 46; i++) {
        uint16_t w = id[i];
        dev.model[k++] = (w >> 8) & 0xFF;  // High eight bits
        dev.model[k++] = w & 0xFF;            // Low eight bits
    }
    dev.model[k] = '\0';

    return dev;
}

int atapi_read_sector(uint32_t lba, uint8_t *buf)
{

retry_start:

    // Fill the buffer with 0xAA to indicate untouched bytes.
    memset(buf, 0xAA, SECTOR_SIZE);

    // Ensure that both BSY and DRQ are clear.
    while (inb(ATA_CMD) & (ST_BSY | ST_DRQ)) {
        io_wait();
    }

    // Select PIO (disable DMA).
    outb(ATA_FEAT, 0x00); 

    // Set the CD sector size to 2048 bytes (0x0800).
    outb(ATA_BC_LOW, 0x00);          // Low eight bits
    outb(ATA_BC_HIGH, 0x08);         // High eight bits

    // Select the first drive.
    outb(ATA_DEV, DEV_MASTER);          
    io_wait();

    // Prepare to send the CDB.
    outb(ATA_CMD, CMD_PACKET);
    io_wait();

    if (wait_drq() != 0) return -1;

    /* 5. Send the READ(10) CDB. */
    uint8_t cdb[12] = {0};
    cdb[0] = CMD_READ_10;                     // READ(10)
    cdb[2] = (lba >> 24) & 0xff;       // The LBA occupies four bytes.
    cdb[3] = (lba >> 16) & 0xff;
    cdb[4] = (lba >>  8) & 0xff;
    cdb[5] = (lba >>  0) & 0xff;
    cdb[6] = 0;
    cdb[7] = 0;
    cdb[8] = 1;  // Read one sector at a time.

    for (int i = 0; i < 6; i++) {
        uint16_t w = cdb[i*2] | ((uint16_t)cdb[i*2+1] << 8); /* Send in little-endian order. */
        outw(ATA_DATA,w);
    }

    wait_drq();

    //if (!(inb(ATA_CMD) & ST_DRQ))return -1;
    if (!(inb(ATA_CMD) & ST_DRQ))goto retry_start; // Retry because the first attempt may fail if the physical CD drive has spun down.

    // Read the actual transfer size in bytes.
    uint16_t limit = inb(ATA_BC_LOW) | (inb(ATA_BC_HIGH) << 8);
    if (limit == 0 || limit > SECTOR_SIZE) limit = SECTOR_SIZE;
    limit &= ~1;

    volatile uint16_t *p = (volatile uint16_t *)buf;
    for (int i = 0; i < limit / 2; i++) p[i] = inw(ATA_DATA);

    return 0;
}

int atapi_set_max_speed(void)
{
    // Wait for BSY and DRQ.
    while (inb(ATA_CMD) & (ST_BSY | ST_DRQ)) io_wait();

    outb(ATA_FEAT, 0x00);
    outb(ATA_BC_LOW, 0x00);
    outb(ATA_BC_HIGH, 0x00);
    outb(ATA_DEV, DEV_MASTER);
    io_wait();

    outb(ATA_CMD, CMD_PACKET);
    io_wait();

    if (wait_drq() != 0) return -1;

    // SET CD SPEED (BBh)
    uint8_t cdb[12] = {0};
    cdb[0] = 0xBB;       // SET CD SPEED
    cdb[2] = 0xFF;      // Read Speed (MSB) = maximum
    cdb[3] = 0xFF;      // Read Speed (LSB)
    cdb[4] = 0xFF;      // Write Speed (MSB) = maximum
    cdb[5] = 0xFF;      // Write Speed (LSB)

    for (int i = 0; i < 6; i++) {
        uint16_t w = cdb[i*2] | ((uint16_t)cdb[i*2+1] << 8);
        outw(ATA_DATA, w);
    }

    // Wait for completion.
    while (inb(ATA_CMD) & ST_BSY) io_wait();

    if (inb(ATA_CMD) & ST_ERR) return -1;

    return 0;
}
