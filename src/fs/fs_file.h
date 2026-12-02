#pragma once
#include "../lib/stdint.h"

#define MAX_KFILES 8 // Maximum number of simultaneously open files

struct kfile {
    uint32_t first_unit; // First allocation unit: cluster for FAT16, LBA for ISO 9660
    uint32_t size;          // File size in bytes
    uint32_t pos;           // Current read offset
    int used;               // Whether this FD is in use (0 = free, 1 = in use)
};

// Used through system calls and internally by the kernel.
int fs_open(const char* filename);
int fs_read(int fd, void* buf, int size);
int fs_close(int fd);

int fs_get_file_size(int fd, uint32_t *out_size);

void fs_init_from_boot_sig(void);
