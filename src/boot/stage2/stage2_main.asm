; カーネルを起動する前に必要な初期化を行う。
; 各処理で失敗した場合は個別のASM内でエラー文言を表示してCLI HLT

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
    boot_info_ptr:    dd 0
    expected_sum:   dd 0x00000000 ; kernel.binのチェックサム値。ビルドスクリプトから入れる

align 4  ; jmp からstartとの間にdd一個だと動くが、dd2つ置くならこれを入れないとその後正常に動作しなくなる。
start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00 ; 仮スタック

   ; 画面クリア (mode3)
    mov ax, 0x0003
    int 0x10

    mov si, msg_post_start
    call print_string_16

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

    mov esi, msg_cleared
    call print_string_32

    ; ブートセクタから0x18000に置いたkernel.binを0x200000へ複製 
    ; 16bitモードでは0x200000へ届かない為ここで複製する
    ; カーネルを1MB以内に置くと今後肥大化した際にVRAMやBOISを侵食し兼ねない
    mov esi, KERNEL_TMP_ADDR
    mov edi, KERNEL_LOAD_ADDR 
    mov ecx, KERNEL_FILE_SIZE / 4           ; 64KB / 4 (DWORD)
    rep movsd

    mov esi, msg_copied
    call print_string_32

    call checksum ; kernel.binがビット反転していないか確認

    call prot_to_real ; VBEを設定する為に16ビットモードへ戻る
bits 16

    ; jmp $ ; デバッグ用

    call vbe_init ; VBE 800*600*16bpp設定
    ; ここから下はprint_string_16及びprint_string_32使用不可
    
    call real_to_prot;
bits 32

    ; カーネルへ渡す構造体を組み立て
    call build_boot_info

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
%include "src/boot/stage2/print_string.asm" 
%include "src/boot/stage2/checksum.asm" 
%include "src/boot/stage2/build_boot_info.asm"

;------------------------------------------------------DATA------------------------------------------------------
msg_post_start db "Custom POST started", 0x0D, 0x0A, 0

msg_cleared db "Kernel region zeroed (1MB reserved)", 0x0D, 0x0A, 0
msg_copied  db "Kernel image copied (64KB: 0x18000 -> 0x200000)", 0x0D, 0x0A, 0

; ---- 32KB ここからはカーネルから呼ばれる処理を置く ----
times 0x8000 - ($ - $$) db 0

; ---- 64KBに合わす----
times 0x10000 - ($ - $$) db 0