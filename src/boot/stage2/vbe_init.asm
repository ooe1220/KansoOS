bits 16

vbe_init:

    ; Check for VBE support.
    mov ax, 0x4F00
    mov di, controllerinfo
    int 0x10
    cmp ax, 0x004F
    jne no_vbe
    
    ; Request VBE information from the BIOS.
    mov ax, 0x4F01
    mov cx, 0x114 ; 800x600 16bpp
    mov di, modeinfo
    int 0x10
    cmp ax, 0x004F
    jne no_vbe
    
    ; 800x600
    mov ax, 0x4F02    ; VBE Set Mode
    mov bx, 0x4114    ; 800x600 16bpp
    int 0x10
    cmp ax, 0x004F
    jne no_vbe

    ; Store the address of the VBE information structure in vbe_info.
    mov eax, modeinfo
    mov [vbe_info], eax

    ret

no_vbe:
.hang:
    cli
    hlt
    jmp .hang 

