
int10h_handler:
    pusha
    push es

    cmp ah, 0x00
    je .mode_set
    
    cmp ah, 0x0E
    je .teletype
    
    cmp ax, 0x4F00
    je .vbe_00

    cmp ax, 0x4F01
    je .vbe_01

    cmp ax, 0x4F02
    je .vbe_02
    
    jmp .done

.mode_set:
    cmp al, 0x13
    je  .mode13 ; Treat all other values as Mode 3.
    
    call vga_mode3_init
    jmp .done
.mode13:
    call vga_mode13_init
    jmp .done

.teletype:

    ;mov dx, 0x3F8
    ;out dx, al

    call tty
    jmp .done    

.vbe_00: ; Omit the standard return structure because the OS does not use it.
    pop es
    popa
    mov ax, 0x004F
    iret

.vbe_01: ; Set only the structure fields the OS uses.
    ; +0x12 x_res
    mov word [es:di + 0x12], 800
    ; +0x14 y_res
    mov word [es:di + 0x14], 600
    ; +0x28 vram_addr
    mov dword [es:di + 0x28], 0xE0000000
    ; +0x32 lfb_pitch
    mov word [es:di + 0x32], 1600
        
    pop es
    popa
    mov ax, 0x004F
    iret  
    
.vbe_02: ; Always select the OS's 800*600*16 mode, regardless of BX.
    call vbe_800_600_16_init
    pop es
    popa
    mov ax, 0x004F
    iret 

.done:
    pop es
    popa
    iret

%include "src/bios/video/vga.asm"
%include "src/bios/video/vbe.asm"
%include "src/bios/video/teletype.asm"
