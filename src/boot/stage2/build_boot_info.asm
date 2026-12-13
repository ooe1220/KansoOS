bits 32

build_boot_info:
    mov esi, vbe_mi
    mov edi, boot_video

    mov eax, [esi + VBE_MI_VRAM_ADDR]
    mov [edi + BOOT_VIDEO_VRAM_ADDR], eax

    movzx eax, word [esi + VBE_MI_XRES]
    mov [edi + BOOT_VIDEO_XRES], ax

    movzx eax, word [esi + VBE_MI_YRES]
    mov [edi + BOOT_VIDEO_YRES], ax

    movzx eax, word [esi + VBE_MI_LFB_PITCH]
    mov [edi + BOOT_VIDEO_PITCH], ax

    mov al, [esi + VBE_MI_BPP]
    mov [edi + BOOT_VIDEO_BPP], al

    mov byte [edi + BOOT_VIDEO_RESERVED], 0

    ; 起動情報構造体
    mov edi, boot_info
    mov dword [edi + BOOT_INFO_MAGIC], 0x424F4F54

    ; 起動媒体
    mov al, [0x7C00 + 0x1FD]
    mov [edi + BOOT_INFO_MEDIA], al

    mov dword [boot_info + BOOT_INFO_VIDEO], boot_video

    mov dword [boot_info_ptr], boot_info
    ret

; ===== VBE Mode Information Block offsets =====
VBE_MI_VRAM_ADDR      equ 0x28   ; uint32 (LFB physical)
VBE_MI_XRES           equ 0x12   ; uint16
VBE_MI_YRES           equ 0x14   ; uint16
VBE_MI_LFB_PITCH      equ 0x32   ; uint16 (VBE2.0+)
VBE_MI_BPP            equ 0x19   ; uint8

; ===== boot_video_info_t offsets =====
BOOT_VIDEO_VRAM_ADDR  equ 0x00   ; uint32
BOOT_VIDEO_XRES       equ 0x04   ; uint16
BOOT_VIDEO_YRES       equ 0x06   ; uint16
BOOT_VIDEO_PITCH      equ 0x08   ; uint16
BOOT_VIDEO_BPP        equ 0x0A   ; uint8
BOOT_VIDEO_RESERVED   equ 0x0B   ; uint8

controllerinfo: times 0x100 db 0 ; こちらは使わないが受け皿
vbe_mi: times 0x100 db 0       ; BIOSから取得するVBE構造体 
boot_video: times 0x100 db 0    ; カーネルへ渡すVIDEO構造体

;typedef struct {
;    uint32_t vram_addr;
;    uint16_t x_res;
;    uint16_t y_res;
;    uint16_t pitch;
;    uint8_t  bpp;
;    uint8_t  reserved;
;} __attribute__((packed)) boot_video_info_t;

; ===== boot_info_t offsets =====
; typedef struct {
;     uint32_t magic;
;     uint8_t boot_media;
;     uint8_t reserved[3];
;     boot_video_info_t* video;
; } __attribute__((packed)) boot_info_t;

BOOT_INFO_MAGIC       equ 0x00   ; uint32  "BOOT" = 0x424F4F54
BOOT_INFO_MEDIA       equ 0x04   ; uint8   boot_media
BOOT_INFO_RESERVED    equ 0x05   ; uint8[3]
BOOT_INFO_VIDEO       equ 0x08   ; boot_video_info_t* (4byte境界)

boot_info: times 0x100 db 0 

