// Statically linked for now.
#pragma once
#include "../../src/lib/stdint.h"
#include "../../src/x86/syscall_num.h" // Use -I later.

static inline void write(const char *str) {
    // Currently writes to the screen. Add an FD when disk writes are implemented.
    asm volatile(
        "mov %[num], %%eax\n"
        "int $0x80\n"
        :
        : [num] "i"(SYS_WRITE), "b"(str)   // Keep the argument in EBX.
        : "eax", "memory"
    );
}

static inline int read_sector(uint32_t lba, void* buffer) {
    int ret;
    asm volatile(
        "mov %[num], %%eax\n" 
        "int $0x80\n"
        : "=a"(ret)            // Read the return value from EAX.
        : [num] "i"(SYS_READ_SECT), "b"(lba), "c"(buffer)
    );
    return ret;
}

/* =======================
   open
   EBX = filename
   Return value = file descriptor
   ======================= */
static inline int open(const char* filename) {
    int ret;
    asm volatile(
        "mov %[num], %%eax\n"
        "int $0x80\n"
        : "=a"(ret)
        : [num] "i"(SYS_FS_OPEN), "b"(filename)
    );
    return ret;
}

/* =======================
   read
   EBX = fd
   ECX = buf
   EDX = size
   Return value = number of bytes read
   ======================= */
static inline int read(int fd, void* buf, int size) {
    int ret;
    asm volatile(
        "mov %[num], %%eax\n"
        "int $0x80\n"
        : "=a"(ret)
        : [num] "i"(SYS_FS_READ), "b"(fd), "c"(buf), "d"(size)
    );
    return ret;
}


/* =======================
   close
   EBX = fd
   Return value = 0 on success or -1 on failure
   ======================= */
static inline int close(int fd) {
    int ret;
    asm volatile(
        "mov %[num], %%eax\n"
        "int $0x80\n"
        : "=a"(ret)
        : [num] "i"(SYS_FS_CLOSE), "b"(fd)
    );
    return ret;
}

/* =======================
   getchar
   Return value = character read (ASCII)
   ======================= */
static inline int getchar(void) {
    int ret;
    asm volatile(
        "mov %[num], %%eax\n"
        "int $0x80\n"
        : "=a"(ret)
        : [num] "i"(SYS_GETCHAR)
        : "memory" 
    );
    return ret;
}

static inline void* malloc(int size) {
    void* ret;
    asm volatile(
        "mov %[num], %%eax\n"
        "int $0x80\n"
        : "=a"(ret)
        : [num] "i"(SYS_UMALLOC), "b"(size)
    );
    return ret;
}

static inline void free(void* ptr) {
    asm volatile(
        "mov %[num], %%eax\n"
        "int $0x80\n"
        :
        : [num] "i"(SYS_UFREE), "b"(ptr)
        : "eax"          // Declare EAX as clobbered.
    );
}
