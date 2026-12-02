[BITS 16]

; ===============================
; BIOS entry and initialization
; ===============================
org 0x0000 ; The BIOS occupies 64 KB at 0xF0000–0xFFFFF, the top of the first 1 MB.

bios_start:

    call cpupost

    cli
    ; Install handlers in the IVT.
    xor ax, ax
    mov es, ax 
    mov word [es:0x10 * 4],     int10h_handler
    mov word [es:0x10 * 4 + 2], cs
    mov word [es:0x12 * 4],     int12h_handler
    mov word [es:0x12 * 4 + 2], cs
    mov word [es:0x13 * 4],     int13h_handler
    mov word [es:0x13 * 4 + 2], cs
    mov word [es:0x19 * 4],     int19h_handler
    mov word [es:0x19 * 4 + 2], cs

    mov ax, 0xF000
    mov ds, ax
    mov es, ax
    mov ax, 0x0000
    mov ss, ax
    mov sp, 0x7C00
    
    cld
    
    ; Text mode 3
    mov ah, 0x00
    mov al, 0x03
    int 0x10
    
    ; A20
    in   al, 0x92
    or   al, 0x02
    and  al, 0xFE
    out  0x92, al
    
    
    ;;;;; Mode 13 test
    ;mov ah, 0x00
    ;mov al, 0x13
    ;int 0x10
    
    ;mov ax, 0xA000
    ;mov es, ax
    ;xor di, di
    ;mov al, 0x3F ; Color
    ;mov cx, 320 * 200     ; Entire screen
    ;rep stosb           ; Write CX bytes to 0xA000:0000.
    
    ;cli
    ;hlt
    ;;;;;
   
    mov si, msg_bios
    call print_string
        
    sti
    int 0x19
    
cli
hlt_loop:
    hlt
    jmp hlt_loop

%include "src/bios/cpupost.asm"
%include "src/bios/video/int10h.asm"
%include "src/bios/int/int12h.asm"
%include "src/bios/int/int13h.asm"
%include "src/bios/int/int19h.asm"
font_8x16: incbin "src/bios/font/font_8x16.bin" 

print_string:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    int 0x10
    jmp print_string
.done:
    ret
    
msg_bios   db "KansoFW - simple firmware for KansoOS", 0x0D, 0x0A, 0

; Place the reset vector at FFF0.
times 0xFFF0-($-$$) db 0xFF

; Verify its presence with hexdump -C ../build/mybios.bin | tail.
reset_vector:
    jmp 0xF000:bios_start

; Pad the ROM to 64 KB.
times 65536-($-$$) db 0xFF

