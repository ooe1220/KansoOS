#include "kernel/boot_info.h"
#include "drivers/beep.h"
#include "lib/memmap.h"

static boot_info_t* g_boot_info;

void boot_info_init(void) {
    g_boot_info = (boot_info_t*)(*(uint32_t*)BOOT_INFO_PTR_ADDR);

    if (g_boot_info->magic != 0x424F4F54) {
        beep_fatal();
        asm volatile("cli");
        asm volatile("hlt");
        for (;;);
    }
}

const boot_info_t* boot_info_get(void) {
    return g_boot_info;
}