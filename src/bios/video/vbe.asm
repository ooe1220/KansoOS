; Write the (index, value) pair to the VBE registers.
%macro vbe_write 2
    mov     dx, 0x01CE
    mov     ax, %1
    out     dx, ax
    mov     dx, 0x01CF
    mov     ax, %2
    out     dx, ax
%endmacro

vbe_800_600_16_init:

    ; Reset the flip-flop for port 0x3C0.
    mov     dx, 0x3C0
    mov     al, 0x20
    out     dx, al

    vbe_write 0x0004, 0x0000   ; Temporarily disable video output.
    vbe_write 0x0001, 800      ; Width
    vbe_write 0x0002, 600      ; Height
    vbe_write 0x0003, 16       ; bpp
    vbe_write 0x0004, 0x00C1   ; Re-enable video output.

ret