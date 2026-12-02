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
    
    call is8086
    je not_8086
    jne is_8086
    
is_8086:
    mov si, msg_8086
    call print_string
    jmp halt

not_8086:
    mov si,msg_not_8086
    call print_string
    
halt:
    cli
    hlt
    jmp halt

; =========================================
; Returns ZF=1 for 286 or newer, ZF=0 for the 8086 family.
; =========================================
is8086:
    push sp          ; An 8086-family CPU pushes SP-2.
    pop  bx
    cmp  bx, sp      ; Matching values indicate a newer CPU.
    ret
    
; =========================================
; Print a string.
; =========================================    
print_string:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    int 0x10
    jmp print_string
.done:
    ret

msg_8086     db "8086 detected.", 0x0D, 0x0A, 0
msg_not_8086 db "Not 8086.", 0x0D, 0x0A, 0

times 510-($-$$) db 0
dw 0xAA55
    
