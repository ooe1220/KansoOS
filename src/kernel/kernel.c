#include "x86/idt.h"
#include "x86/video.h"
#include "x86/console.h"
#include "x86/timer.h"
#include "x86/panic.h"
#include "x86/syscall.h"
#include "drivers/keyboard.h"
#include "drivers/cmos.h"
#include "drivers/beep.h"
#include "lib/stdint.h"
#include "lib/bmp.h"
#include "lib/memmap.h"
#include "mem.h"
#include "x86/cpu.h"
#include "debug/serial.h"
#include "debug/debug_print.h"
#include "fs/fs_mount.h" 
#include "kernel/shell.h"
#include "kernel/boot_info.h"

__attribute__((noreturn)) void kernel_main() { // noreturn付加し、stack片付けとretが生成されないようにする

    // 起動情報構造体の取得 失敗した場合はビープ音鳴らして停止
    boot_info_init();

    kheap_init();

    // 起動時間取得
    char boot_time[20];
    format_date_time(boot_time);
    
    // CPU名取得
    char cpuname[48];
    get_cpu_name(cpuname);
            
    console_init();      //画面クリア
            
    // 起動画面ペンギン
    /*
    show_boot_logo();
    for (volatile uint32_t i = 0; i < 5000 * 100000; i++) {
        asm volatile ("nop");
    }
    */
    
    console_clear();
    
    kputs("       KansoOS           \n");
    kputs("       "); kputs(cpuname); kputs("\n");
    kputs("       "); kputs(boot_time); kputs(" (UTC)\n");

    // 起動情報表示
    const boot_info_t* boot_info = boot_info_get();
    kprintf("Boot info structure: ");
    kprintf("boot=0x%x ", (uint32_t)boot_info);
    kputs("boot_media= ");kputc(boot_info->boot_media);kputs("\n");
    kprintf("video=0x%x ", (uint32_t)boot_info->video);
    kprintf("vram=%x ", boot_info->video->vram_addr);
    kprintf("x_res=%u ", boot_info->video->x_res);
    kprintf("y_res=%u ", boot_info->video->y_res);
    kprintf("pitch=%u ", boot_info->video->pitch);
    kprintf("bpp=%u\n", boot_info->video->bpp);
    
    show_penguin();// shell画面左上にペンギン画像を表示
    
    //cpu_cache_disable();// キャッシュを切る(デバッグ用!これを入れるとVRAMが激重)

    fs_mount_root(); //起動ディスクに応じてATA+FAT16かATAPI+ISO9660かを決める（安定したら固定をやめる）

    idt_init(); // IDT初期化 (x86/idt.h)
    kputs("IDT initialized\n");
    
    keyboard_init(); //  IDT(0x21=33)へIRQ1（キーボード）処理を登録 (drivers/keyboard.h)
    kputs("Keyboard interrupt handler registered\n");
    
    exception_init(); // IDT(0〜31=0x00〜0x1F)へCPU例外処理を登録 (x86/panic.h)
    kputs("CPU exception handlers registered\n");
    
    init_syscall(); // IDT 0x80へシステムコールを登録　Linuxの様にint0x80経由でシステムコールを呼び出す (x86/syscall.h)
    kputs("System call handler (int 0x80) registered\n");

    uheap_init();

    char *buf = kmalloc(64);
    if (!buf)for(;;)asm volatile("hlt");
    kprintf("kmalloc1 succeeded! addr=0x%x\n", (unsigned int)buf);
    char *buf2 = kmalloc(64);
    if (!buf2)for(;;)asm volatile("hlt");
    kprintf("kmalloc2 succeeded! addr=0x%x\n", (unsigned int)buf2);
    char *buf3 = kmalloc(64);
    if (!buf3)for(;;)asm volatile("hlt");
    kprintf("kmalloc3 succeeded! addr=0x%x\n", (unsigned int)buf3);
    kfree(buf3,64);
    char *buf4 = kmalloc(64);
    if (!buf4)for(;;)asm volatile("hlt");
    kprintf("kmalloc4 succeeded! addr=0x%x\n", (unsigned int)buf4);

    // timer_init(); // 実機では確率で例外13が起きる。タイマは廃止する方向。

    asm volatile("sti");  // 割り込みを有効にする(PIC初期化しないと割り込みが常時発生)

    while(1){
        shell_run(); // 今後独立プロセスへする予定
        asm volatile("hlt"); 
    }
    __builtin_unreachable();  // ここより下は生成されない
}