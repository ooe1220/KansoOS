; カーネルを起動する前に必要な初期化を行う。

; メモリマップ
; 0x7C00  : VBR/CDBOOT
; 0x8000  : このSTAGE2本体
; 0x18000 : kernel.bin（呼び出し元がここへ読み込み済み）
; 0x200000: kernel.binへ跳ぶ

%define KERNEL_TMP_ADDR    0x18000      ; カーネル一時置き場
%define KERNEL_LOAD_ADDR   0x200000   ; カーネル配置領域
%define KERNEL_REGION_SIZE    0x100000 ; kernel.bin + bssの為に予約した領域
%define KERNEL_FILE_SIZE   0x10000          ; kernel.binの大きさ 64KB

bits 16
org 0x8000 ;  0x0800:0x0000 に読み込まれている前提（VBR/CDBOOTがここへ読み込む)

    jmp start
    vbe_info: dd 0 ; modeinfoの先頭アドレス 後続のカーネル(C言語)より参照する
    expected_sum:   dd 0x00000000 ; kernel.binのチェックサム値。ビルドスクリプトから入れる
    boot_info_ptr:    dd 0

align 4  ; jmp からstartとの間にdd一個だと動くが、dd2つ置くならこれを入れないとその後正常に動作しなくなる。
start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00 ; 仮スタック

    mov si, msg_post_start
    call print_string

    ; ここに少しずつBIOSを真似たPOST処理を追加して行きたい

    ;call keybord_init ; これを実行すると突然QEMUでSETが1でなくなるようになった
    call cpuid_check
    call a20_enable
    call pic_init

    call real_to_prot; 32bitモードへ切り替え

bits 32

   cld

   ; カーネル領域を0で埋める（BSSもここで一気に0埋め）
    mov edi, KERNEL_LOAD_ADDR
    mov ecx, KERNEL_REGION_SIZE / 4 ; DWORD
    xor eax, eax
    rep stosd               ; [EDI] <- EAX

    ; ブートセクタから0x18000に置いたkernel.binを0x200000へ複製 
    ; 16bitモードでは0x200000へ届かない為ここで複製する
    ; カーネルを1MB以内に置くと今後肥大化した際にVRAMやBOISを侵食し兼ねない
    mov esi, KERNEL_TMP_ADDR
    mov edi, KERNEL_LOAD_ADDR 
    mov ecx, KERNEL_FILE_SIZE / 4           ; 64KB / 4 (DWORD)
    rep movsd

    call checksum ; kernel.binがビット反転していないか確認

    call prot_to_real ; VBEを設定する為に16ビットモードへ戻る
bits 16

    call vbe_init ; VBE 800*600*16bpp設定
    
    call real_to_prot;
bits 32

    ; カーネルへ渡すVIDEO構造体(カーネルからVBEを意識しない)
fill_boot_video:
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

    ; ここからkenelへ飛ぶ
    jmp KERNEL_LOAD_ADDR

;--------------------------------------------------------LIB-------------------------------------------------------
; 必ず各ファイルの初めにbits 16/32をつけること
%include "src/boot/stage2/cpuid.asm" 
%include "src/boot/stage2/pm.asm" 
%include "src/boot/stage2/a20.asm"
%include "src/boot/stage2/pic_init.asm"
%include "src/boot/stage2/keybord_init.asm"  
%include "src/boot/stage2/vbe_init.asm" 
%include "src/boot/stage2/lib.asm" 
%include "src/boot/stage2/checksum.asm" 

;------------------------------------------------------DATA------------------------------------------------------
msg_post_start db "Custom POST started", 0x0D, 0x0A, 0

; ===== boot_info_t offsets =====
; typedef struct {
;     uint32_t magic;       // 認識用 ( 0x424F4F54 = "BOOT" )
;     uint8_t boot_media;
;     uint8_t reserved[3];
;     boot_video_info_t* video;
; } __attribute__((packed)) boot_info_t;
BOOT_INFO_MAGIC       equ 0x00   ; uint32  "BOOT" = 0x424F4F54
BOOT_INFO_MEDIA       equ 0x04   ; uint8   boot_media
BOOT_INFO_RESERVED    equ 0x05   ; uint8[3]
BOOT_INFO_VIDEO       equ 0x08   ; boot_video_info_t* (4byte境界)

boot_info: times 0x100 db 0 

; ---- 32KB ここからはカーネルから呼ばれる処理を置く ----
times 0x8000 - ($ - $$) db 0

; ---- 64KBに合わす----
times 0x10000 - ($ - $$) db 0