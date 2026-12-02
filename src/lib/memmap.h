#ifndef MEMMAP_H
#define MEMMAP_H

#define BOOTLOADER_ADDR     0x7C00u   /* Boot sector (512 B). The 2048-byte CD boot image overlaps 0x8000. */
#define KERNEL_TMP_ADDR    0x8000u   /* Temporary location for kernel.bin */
#define KERNEL_LOAD_ADDR    0x200000u   /* Load address of kernel.bin */

#define USER_PROG_ADDR      0x600000u /* User program */
#define USER_ARG_ADDR       0x690000u /* User program arguments */

#define KERNEL_STACK_TOP    0x900000u /* Top of the kernel stack */
#define USER_STACK_TOP      0xCFF000u /* Top of the user stack */

#define SHELL_CON_BUF_ADDR 0xA00000u /* Shell back buffer, kept in sync because VRAM reads are slow. */

#define USER_FB_ADDR        0xB00000u /* User framebuffer */

#endif