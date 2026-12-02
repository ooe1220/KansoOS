#include "x86/idt.h"
#include "x86/vbe.h"
#include "x86/console.h"
#include "x86/timer.h"
#include "x86/panic.h"
#include "x86/syscall.h"
#include "drivers/keyboard.h"
#include "drivers/cmos.h"
#include "lib/stdint.h"
#include "lib/bmp.h"
#include "mem.h"
#include "x86/cpu.h"
#include "debug/serial.h"
#include "debug/debug_print.h"
#include "fs/fs_mount.h" 
#include "kernel/shell.h"

__attribute__((noreturn)) void kernel_main() { // noreturn suppresses generation of a stack cleanup and ret.

    // Read the boot time.
    char boot_time[20];
    format_date_time(boot_time);
    
    // Read the CPU name.
    char cpuname[48];
    get_cpu_name(cpuname);
            
    console_init();      // Initialize VBE and clear the display.
            
    // Boot splash penguin
    show_boot_logo();
    for (uint32_t i = 0; i < 5000 * 100000; i++) {
        asm volatile ("nop");
    }
    
    console_clear();
    
    kputs("       KansoOS           \n");
    kputs("       "); kputs(cpuname); kputs("\n");
    kputs("       "); kputs(boot_time); kputs(" (UTC)\n");

    kputs("VBE initialized\n");
    
    show_penguin();// Display the penguin in the top-left corner of the shell.
    
    //cpu_cache_disable();// Disable caching for debugging. This makes VRAM access very slow.
    //kputs("CPU cache disabled\n");

    fs_mount_root(); // Select ATA with FAT16 or ATAPI with ISO 9660 based on the boot disk. Remove this fixed selection once stable.

    idt_init(); // Initialize the IDT (x86/idt.h).
    kputs("IDT initialized\n");
    
    keyboard_init(); // Register the IRQ1 keyboard handler at IDT entry 0x21 (33) (drivers/keyboard.h).
    kputs("Keyboard interrupt handler registered\n");
    
    exception_init(); // Register CPU exception handlers at IDT entries 0–31 (0x00–0x1F) (x86/panic.h).
    kputs("CPU exception handlers registered\n");
    
    init_syscall(); // Register the system call handler at IDT entry 0x80. Invoke it with int 0x80, as on Linux (x86/syscall.h).
    kputs("System call handler (int 0x80) registered\n");
    
    // timer_init(); // Exception 13 occurs intermittently on physical hardware. The timer is slated for removal.
    
    asm volatile("sti");  // Enable interrupts. Without PIC initialization, interrupts arrive continuously.
    
    while(1){
        shell_run(); // The shell is intended to become a separate process.
        asm volatile("hlt"); 
    }
    __builtin_unreachable();  // No code is generated after this point.
}

