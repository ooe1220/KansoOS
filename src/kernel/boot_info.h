#ifndef BOOT_INFO_H
#define BOOT_INFO_H

#include <stdint.h>

typedef struct {
    uint32_t vram_addr;
    uint16_t x_res;
    uint16_t y_res;
    uint16_t pitch;
    uint8_t  bpp;
    uint8_t  reserved;
} __attribute__((packed)) boot_video_info_t;

typedef struct {
    uint32_t magic;                  // 認識用 ( 0x424F4F54 = "BOOT" )
    uint8_t  boot_media;          // 起動媒体 (H 或いは C) 
    uint8_t  reserved[3];           // 予約 + 4byte境界調整
    boot_video_info_t* video;  // 画面表示用情報 (カーネルにVGA VBE等を意識させない)
} __attribute__((packed)) boot_info_t;

void boot_info_init(void);

const boot_info_t* boot_info_get(void);

#define BOOT_INFO_MAGIC_VALUE  0x424F4F54

#endif