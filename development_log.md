# 11/17 　

I am starting a log of what I learn during development and what I want to do next.
I will keep it informal, like a diary.

- I used to load the kernel at 0x8000. After learning that BSS is absent from the raw binary, I moved the kernel to 0x200000 yesterday so its memory would stay clear of VRAM and the BIOS.
  Real mode cannot reach that address. INT 13h loads the kernel below 1 MB, and the boot code uses rep movsd in 32-bit mode to relocate it above 1 MB.

- On physical hardware, enabling the L1 and L2 caches makes VRAM updates nearly instantaneous, but ATAPI file reads fail about one-third of the time. With the caches disabled, reads always succeed.
  I will investigate the cause. Temporary workarounds include disabling the caches during reads, or enabling write combining for VRAM while leaving L1 and L2 disabled.
  I had left the caches disabled intentionally, so I missed the issue until now.
  With L1 and L2 disabled, one-byte transfers yielded about 0.2 FPS and four-byte transfers about 1 FPS. After enabling caching today, updates became nearly instantaneous.
  Check for write-combining support before enabling it for further performance gains.

- The raw binary includes .data and .rodata because they contain initialized data. It omits BSS. Check the ELF section layout before conversion and reserve the required memory for BSS.
  A few days ago I found that BSS overlapped the kernel region.
  Zero-initialize BSS. Failing to clear the uninitialized globals may explain why the behavior on physical hardware varied between boots.
  A single 64 KB rep movsd copy fails on physical hardware. Two 32 KB copies worked.

- I plan to use PIC for user program relocation. Updating the GOT addresses appears sufficient without patching machine code. I am avoiding PIE because it is more complex.
  I still need to understand what GCC emits and how code accesses data through the GOT. Use the linker script's symbols to zero BSS before jmp main.

- Add a macro that compares ESP with the bottom of the stack. Place it in functions that can be reached from deep call chains or from functions with large stack arrays.
  I considered a stack canary, but it did not fit the goal. An unmapped guard page would be cleaner, but I recently dropped paging from this OS.

- Change scrolling to copy four bytes at a time. A back buffer kept in sync and written to VRAM in one pass may work better.

- Extend POST incrementally, using AMIBIOS and coreboot as references. A BIOS normally handles chipset and CPU differences, but I want to implement that work myself.

- When booting the custom BIOS in QEMU, I use `-machine isapc` solely to make the VBE VRAM address predictable. This limits CPUID features and the instruction set available.
  The BIOS could scan PCI to find the VRAM address, but I would prefer to avoid writing the scan in 16-bit assembly.

- Once everything is stable, I want to play WAV files through a sound card.

- The timer interrupts are too frequent for cursor blinking. I want to use RTC interrupts instead and move HLT from the keyboard driver to the shell.
  I still need to decide how this should work with multiple processes.

- QEMU is generally forgiving, which makes failures on physical hardware frustrating. I plan to set up 86Box for testing.
  Testing different CPUs and chipsets could improve compatibility. I still need to decide which BIOS to use.

I will record earlier decisions and setbacks as I remember them. I wish I had started sooner, since the commit log captures only the end results.

Always verify on physical hardware before committing.
Keep the memory map in mind.


# 11/18
4.5
● With jmp star followed by two dd directives, omitting align 4 before start causes an error somewhere seemingly unrelated. It took about three hours to track down.

