bits 16

;-----------------------------------------------------------
; pic_init: Initialize the PIC with ICWs and mask all IRQs.
;-----------------------------------------------------------
pic_init:
    ; ICW1: Edge-triggered, cascaded, with ICW4
    mov al, 0x11
    out 0x20, al            ; Master PIC
    out 0xA0, al            ; Slave PIC

    ; ICW2: Interrupt vector base
    mov al, 0x20
    out 0x21, al            ; Master -> IRQ0..7 = 0x20..0x27
    mov al, 0x28
    out 0xA1, al            ; Slave -> IRQ8..15 = 0x28..0x2F

    ; ICW3: Master/slave wiring
    mov al, 0x04            ; The slave is connected to IR2 on the master.
    out 0x21, al
    mov al, 0x02            ; The slave's cascade ID is 2.
    out 0xA1, al

    ; ICW4: 8086/88 mode
    mov al, 0x01
    out 0x21, al
    out 0xA1, al

    ; OCW1: Start with all IRQs masked.
    mov al, 0xFF
    out 0x21, al
    out 0xA1, al

    mov si, pic_msg
    call print_string

    ret

pic_msg db "PIC initialized", 0x0D, 0x0A, 0