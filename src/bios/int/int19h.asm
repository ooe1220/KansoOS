[BITS 16]

; ============================================================
; INT 19h handler (bootstrap)
; - Read the MBR at LBA 0 into 0x0000:0x7C00.
; - Check the 0xAA55 signature.
; - On success, jump to 0x0000:0x7C00.
; ============================================================

; Place the DAP (Disk Address Packet) immediately after the code.
int19_dap:
    db 0x10          ; Size
    db 0x00          ; Reserved
    dw 1             ; Number of sectors to read
    dw 0x0000        ; Buffer offset
    dw 0x07C0        ; Buffer segment
    dd 0             ; LBA 0（MBR）
    dd 0             ; High 32 bits of the LBA (unused here)

int19h_handler:

    ; ----------------------------
    ; INT 13h extended read (AH=0x42)
    ; ----------------------------
    mov ax, 0xF000
    mov ds, ax
    mov si, int19_dap   ; DS:SI = DAP
    mov ah, 0x42
    int 0x13
    jc int19_err        ; CF=1 indicates an error.

    mov dx, 0x3F8
    mov al, '3'
    out dx, al
    ;jmp tmp ; Temporarily skip the AA55 check during CD boot development.

    ; ----------------------------
    ; Check the 0xAA55 signature.
    ; ----------------------------
    xor ax, ax
    mov ds, ax
    mov bx, 0x7C00
    cmp word [bx + 510], 0xAA55
    jne int19_err

tmp:

    mov dx, 0x3F8
    mov al, '4'
    out dx, al

    ; ----------------------------
    ; Jump to the MBR.
    ; ----------------------------
    jmp 0x0000:0x7C00

; ----------------------------
; Halt on error.
; ----------------------------
int19_err:
    mov si, int13_err_msg
    call print_string
    cli
    hlt
    jmp int19_err

int13_err_msg   db "No bootable device", 0x0D, 0x0A, 0
