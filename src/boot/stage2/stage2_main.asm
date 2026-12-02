; Perform the initialization required before starting the kernel.

; Memory map
; 0x7C00  : VBR/CDBOOT
; 0x8000  : This stage 2 loader
; 0x18000 : kernel.bin (already loaded here by the caller)
; 0x200000: Jump target for kernel.bin

%define KERNEL_TMP_ADDR    0x18000      ; Temporary kernel storage
%define KERNEL_LOAD_ADDR   0x200000   ; Kernel load address
%define KERNEL_REGION_SIZE    0x100000 ; Space reserved for kernel.bin and BSS
%define KERNEL_FILE_SIZE   0x10000          ; Size of kernel.bin (64 KB)

bits 16
org 0x8000 ; Assume the VBR or CD bootloader loads this at 0x0800:0x0000.

    jmp start
    vbe_info: dd 0 ; Address of the mode information block, read later by the C kernel.
    expected_sum:   dd 0x00000000 ; Checksum of kernel.bin, written by the build script.

align 4  ; One dd between the jump and start works without alignment, but two require this directive.
start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00 ; Temporary stack

    mov si, msg_post_start
    call print_string

    ; Add BIOS-style POST routines here incrementally.

    ;call keybord_init ; Enabling this unexpectedly changes the keyboard away from scan code set 1 in QEMU.
    call cpuid_check
    call a20_enable
    call pic_init

    call real_to_prot; Switch to 32-bit mode.

bits 32

   cld

   ; Zero the entire kernel region, including BSS.
    mov edi, KERNEL_LOAD_ADDR
    mov ecx, KERNEL_REGION_SIZE / 4 ; DWORD
    xor eax, eax
    rep stosd               ; [EDI] <- EAX

    ; Copy the kernel.bin image that the boot sector placed at 0x18000 to 0x200000.
    ; Perform the copy here because 16-bit real mode cannot reach 0x200000.
    ; Placing the kernel below 1 MB could let it overlap VRAM or BIOS memory as it grows.
    mov esi, KERNEL_TMP_ADDR
    mov edi, KERNEL_LOAD_ADDR 
    mov ecx, KERNEL_FILE_SIZE / 4           ; 64KB / 4 (DWORD)
    rep movsd

    call checksum ; Check kernel.bin for bit corruption.

    call prot_to_real ; Return to 16-bit mode to configure VBE.
bits 16

    call vbe_init ; Set VBE to 800*600*16bpp.
    
    call real_to_prot;
bits 32

    ; Jump to the kernel.
    jmp KERNEL_LOAD_ADDR

;--------------------------------------------------------LIB-------------------------------------------------------
; Start each file with the appropriate bits 16 or bits 32 directive.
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
error_msg db "FVBE Error", 0x0D, 0x0A, 0

; Start of the 255-byte VBE structure returned by the BIOS.
controllerinfo: times 0x100 db 0 ; Provide a buffer for the BIOS even though this data is unused.
modeinfo: times 0x100 db 0

; ---- Pad to 64 KB ----
times 0x10000 - ($ - $$) db 0