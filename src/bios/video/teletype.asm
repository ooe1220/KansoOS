read_cursor_1d:
    ; Return AX = cursor position (0–1999).

    mov dx, 0x3D4
    mov al, 0x0E
    out dx, al
    mov dx, 0x3D5
    in al, dx
    mov ah, al

    mov dx, 0x3D4
    mov al, 0x0F
    out dx, al
    mov dx, 0x3D5
    in al, dx

    ret

set_cursor_1d:
    ; AX = cursor position
    mov cx, ax

    mov dx, 0x3D4
    mov al, 0x0E
    out dx, al
    mov dx, 0x3D5
    mov al, ch
    out dx, al

    mov dx, 0x3D4
    mov al, 0x0F
    out dx, al
    mov dx, 0x3D5
    mov al, cl
    out dx, al

    ret
    
tty:
    mov cl, al              ; Save the character to display.

    cmp cl, 0x0D
    je .cr
    cmp cl, 0x0A
    je .lf

    ; Ordinary character
    call read_cursor_1d
    shl ax, 1
    mov di, ax

    mov ax, 0xB800
    mov es, ax

    mov al, cl
    mov byte [es:di], al
    mov byte [es:di+1], 0x07

    shr di, 1
    inc di
    mov ax, di
    call set_cursor_1d
    ret

.cr:
    ; Return to the start of the line (column 0).
    call read_cursor_1d      ; AX = pos
    mov bx, 80
    xor dx, dx
    div bx                   ; AX = row, DX = column
    mul bx                   ; AX = position at the start of the line
    call set_cursor_1d
    ret

.lf:
    ; Move down one row without changing the column.
    call read_cursor_1d      ; AX = pos
    add ax, 80               ; Advance by one row.
    call set_cursor_1d
    ret
    
; div bx → (DX:AX) ÷ BX = AX...DX
; mul bx → AX × BX : DX:AX
; mul bx → AX × BX = DX : AX
    
    
