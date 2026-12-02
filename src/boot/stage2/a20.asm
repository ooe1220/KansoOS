bits 16
; Enable A20.

a20_enable:

    call a20_enable_8042
    call a20_enable_fast
    call a20_check

    ret


a20_enable_8042:
.wait_input_empty:
    in   al, 0x64
    test al, 00000010b   ; Wait for the 8042 input buffer to empty.
    jnz  .wait_input_empty

    mov  al, 0xD0        ; Read Output Port command
    out  0x64, al

.wait_output_full:
    in   al, 0x64
    test al, 00000001b   ; Wait for data in the 8042 output buffer.
    jz   .wait_output_full

    in   al, 0x60        ; Read the output port value.
    or   al, 00000010b   ; Set A20 (bit 1).
    
    mov  ah, al          ; Save the value.

.wait_input_empty2:
    in   al, 0x64
    test al, 00000010b
    jnz  .wait_input_empty2

    mov  al, 0xD1        ; Write Output Port command
    out  0x64, al
    
    mov  al, ah          ; Restore the value.
    out  0x60, al

    ret
 
 
a20_enable_fast:
    in   al, 0x92
    or   al, 0x02
    and  al, 0xFE
    out  0x92, al
    ret


a20_check:
    push ax
    push si
    push es
    push ds
    push di

    ; 0x0000:0x0500 = 0xAA
    xor ax, ax
    mov es, ax
    mov di, 0x0500
    mov byte [es:di], 0xAA

    ; 0xFFFF:0x0510 = 0x55
    mov ax, 0xFFFF
    mov es, ax
    mov di, 0x0510
    mov byte [es:di], 0x55

    ; Read from 0x0000:0x0500.
    xor ax, ax
    mov ds, ax
    mov di, 0x0500
    mov al, [ds:di]

    ; Compare.
    cmp al, 0x55
    je .a20_off

    mov si, a20_msg_ok
    call print_string
    
    pop di
    pop ds
    pop es
    pop si
    pop ax
    ret

.a20_off:
    mov si, a20_msg_fail
    call print_string
    
.hang:
    cli
    hlt
    jmp .hang




a20_msg_ok      db "A20 enabled", 0x0D, 0x0A, 0
a20_msg_fail    db "A20 Error", 0x0D, 0x0A, 0
