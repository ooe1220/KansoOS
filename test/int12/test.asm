bits 16
org 0x7c00

start:

    cli
    xor ax, ax
    mov ss, ax
    mov ds, ax
    mov es, ax
    mov ax, 0x7c00
    mov sp, ax
    sti
    
    ; Set up VRAM addressing through ES:DI for text output.
    mov ax, 0xB800
    mov es, ax
    xor di, di
    
    int 12h
    call print_hex16
    
halt:
    cli
    hlt
    jmp halt
    
; =========================================
; print_hex16
; Print AX as four hexadecimal digits.
; =========================================
print_hex16:
    push ax
    push bx
    push cx
    push dx

    mov bx, ax
    mov cx, 4 ; A two-byte value requires four hexadecimal digits.

.loop:
    rol bx, 4

    mov dl, bl
    and dl, 0x0F

    cmp dl, 9
    jbe .num

    add dl, 'A' - 10
    jmp .out

.num:
    add dl, '0'

.out:
    mov al, dl
    call putc

    loop .loop

    pop dx
    pop cx
    pop bx
    pop ax
    ret

; =========================================
; putc
; AL = character
; DI is local to this routine and is therefore not saved.
; DI advances on each call.
; =========================================
putc:
    mov ah, 0x0C ; Red
    mov [es:di], ax
    add di, 2
    ret


times 510-($-$$) db 0
dw 0xAA55
    
