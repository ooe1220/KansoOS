bits 16

keybord_init: ; Select scan code set 1.
    push    ax
    push    cx
    push    dx

    ; ---- 1. Flush the output buffer ----
.garbage:
    mov     dx, 0x64
    in      al, dx
    test    al, 0x01
    jz      .cfg_read
    mov     dx, 0x60
    in      al, dx          ; Read and discard the byte.
    jmp     .garbage

    ; ---- 2. Read the controller configuration byte ----
.cfg_read:
    mov     dx, 0x64
.wait20:
    in      al, dx
    test    al, 0x02
    jnz     .wait20
    mov     al, 0x20
    out     dx, al          ; 0x64 <- 0x20 (read command)

.wait_data:
    mov     dx, 0x64
    in      al, dx
    test    al, 0x01
    jz      .wait_data
    mov     dx, 0x60
    in      al, dx          ; AL = current configuration byte
    mov     ah, al          ; Save the byte in AH.

    ; ---- 3. Clear bit 4 (enable the keyboard) and set bit 0 (enable IRQ1) ----
    and     ah, ~(1 << 4)   ; 1110 1111b
    or      ah,  (1 << 0)   ; 0000 0001b
    ; Leave bit 6 (translation) unchanged.

    ; ---- Write back: 0x64 <- 0x60, 0x60 <- configuration byte ----
    mov     dx, 0x64
.wait60_1:
    in      al, dx
    test    al, 0x02
    jnz     .wait60_1
    mov     al, 0x60
    out     dx, al          ; 0x64 <- 0x60 (write command)

    mov     dx, 0x60
.wait60_2:
    mov     dx, 0x64
    in      al, dx
    test    al, 0x02
    jnz     .wait60_2
    mov     dx, 0x60
    mov     al, ah
    out     dx, al          ; 0x60 <- cfg

    ; ---- 4. Tell the keyboard to use set 1: 0xF0 0x01 ----
    mov     dx, 0x64
.waitf0_1:
    in      al, dx
    test    al, 0x02
    jnz     .waitf0_1
    mov     dx, 0x60
    mov     al, 0xF0
    out     dx, al

    mov     dx, 0x64
.wait01_1:
    in      al, dx
    test    al, 0x02
    jnz     .wait01_1
    mov     dx, 0x60
    mov     al, 0x01
    out     dx, al          ; Set 1

    ; ---- Discard the ACK (0xFA) ----
    mov     dx, 0x64
.wait_ack:
    in      al, dx
    test    al, 0x01
    jz      .wait_ack
    mov     dx, 0x60
    in      al, dx          ; AL = 0xFA (discarded)

    ; ---- 5. Flush the output buffer again ----
.final_g:
    mov     dx, 0x64
    in      al, dx
    test    al, 0x01
    jz      .done
    mov     dx, 0x60
    in      al, dx
    jmp     .final_g

.done:
    pop     dx
    pop     cx
    pop     ax
    ret