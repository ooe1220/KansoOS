#ifndef MEMMAP_H
#define MEMMAP_H

#define BOOTLOADER_ADDR     0x7C00u   /* ブートセクタ(512B)。CDブートは2048Bで0x8000を侵食 */
#define KERNEL_TMP_ADDR    0x8000u   /* kernel.bin一時置き場 */
#define BOOT_INFO_PTR_ADDR  0x8002U

#define KERNEL_LOAD_ADDR    0x200000u   /* kernel.bin読み込み位置 */

#define USER_PROG_ADDR      0x600000u /* ユーザプログラム */
#define USER_ARG_ADDR       0x690000u /* ユーザプログラム引数 */

#define KERNEL_STACK_TOP    0x900000u /* カーネルスタック頂上*/
#define USER_STACK_TOP      0xCFF000u /* ユーザスタック頂上 */

#define SHELL_CON_BUF_ADDR 0xA00000u /* SHELL用の裏画面(VRAM読み込みが遅い為、常に同期) */

#define USER_FB_ADDR        0xB00000u /* ユーザ用フレームバッファ */

#define KHEAP_ADDR  0x01000000u   /* 16MB: カーネルヒープ開始 */
#define KHEAP_SIZE  (2 * 1024 * 1024)  /* 2MB */

/* これから開発予定 */
#define UHEAP_START         0x00D00000u  /* ユーザヒープ(2MB) */
#define UHEAP_SIZE          (2 * 1024 * 1024)
#define UKBLOCK_SIZE        4096u
#define UBLOCK_COUNT        (UHEAP_SIZE / UKBLOCK_SIZE)  /* 512 */

#endif