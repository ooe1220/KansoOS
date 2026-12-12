bits 16

vbe_init:

    ; VBE対応しているか
    mov ax, 0x4F00
    mov di, controllerinfo
    int 0x10
    cmp ax, 0x004F
    jne no_vbe
    
    ; VBEの情報をBIOSに聞く
    mov ax, 0x4F01
    mov cx, 0x114 ; 800x600 16bpp
    mov di, vbe_mi
    int 0x10
    cmp ax, 0x004F
    jne no_vbe
    
    ; 800x600
    mov ax, 0x4F02    ; VBE Set Mode
    mov bx, 0x4114    ; 800x600 16bpp
    int 0x10
    cmp ax, 0x004F
    jne no_vbe

    ; vbe_infoへVBE情報構造体のアドレスを置く (ここは廃止予定)
    mov eax, vbe_mi
    mov [vbe_info], eax

    ret

no_vbe:
.hang:
    cli
    hlt
    jmp .hang 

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
