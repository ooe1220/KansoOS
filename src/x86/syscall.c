// syscall.c
#include "console.h"
#include "idt.h"
#include "lib/stdint.h"
#include "drivers/ata.h"
#include "../fs/fs_file.h"
#include "../kernel/mem.h"
#include "drivers/keyboard.h"

int gfx_do_flip(const void *arg);

// -------------------------
// System call handler
// Invoked by INT 0x80.
// Dispatches by system call number.
// -------------------------
void syscall_handler(void);

// -------------------------
// Initialize system calls.
// Register syscall_handler for interrupt vector 0x80.
// User programs can then make system calls through INT 0x80.
// -------------------------
void init_syscall(void) {
    idt_set_gate(0x80, (uint32_t)syscall_handler);
}

// -------------------------
// System call: write
// Print a string to the screen.
// -------------------------
uint32_t handle_write(const char *str) {    
    if (str) {
        kputs(str);  // Kernel console output function
    }
    return 0;
}

// Planned for removal because raw disk access exceeds user privileges.
int handle_read_sector(uint32_t lba, uint8_t* buffer) {
    return ata_read_lba28(lba, 1, buffer); // Read one sector.
}

int handle_fs_open(const char* filename)
{
    return fs_open(filename);  // Call the kernel's fs_open.
}

/* -------------------------
 * System call: getchar
 * Read one character from the keyboard, halting until one arrives.
 * Returns an ASCII character (0–127).
 * ------------------------- */
int handle_getchar(void) {
    return keyboard_getchar();   // Promote the char result to int.
}

int handle_fs_read(int fd, void* buf, int size)
{
    return fs_read(fd, buf, size);  // Call the kernel's fs_read.
}

int handle_fs_close(int fd)
{
    return fs_close(fd);  // Call the kernel's fs_close.
}


int handle_umalloc(size_t size) {
    return (int)umalloc(size);
}

int handle_ufree(void* ptr) {
    ufree(ptr);
    return 0;
}


// -------------------------
// System call: GFX flip (for verifying that dispatch reaches this handler)
// -------------------------
int handle_gfx_flip(void *arg)
{
    (void)arg;               // The argument is unused for now.
    return gfx_do_flip(arg);
}

    /* ==== Debug check: Display 'C' in VRAM ==== */
    //volatile unsigned char* vram = (unsigned char*)0xB8000;
    //vram[4] = 'C';      // Character
    //vram[5] = 0x0F;     // White text on a black background
    /* ================================== */

