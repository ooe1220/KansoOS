[BITS 16]

; DS:SI points to the DAP. Preserve both registers.
; DAP layout (relative to DS:SI):
; +0x00 : db 0x10        ; Size (16 bytes)
; +0x01 : db 0x00        ; Reserved
; +0x02 : dw sectors     ; Number of sectors to read
; +0x04 : dw offset     ; Buffer offset
; +0x06 : dw segment    ; Buffer segment
; +0x08 : dd lba_low    ; Low 32 bits of the LBA
; +0x0C : dd lba_high   ; High 32 bits of the LBA

%define ATA_PRIMARY_DATA_16   0x1F0   ; Data Register (16-bit)
%define ATA_PRIMARY_READ_SECTORS_8    0x1F2   ; Sector Count [7:0]
%define ATA_PRIMARY_LBA_7_0_8     0x1F3   ; LBA [7:0]
%define ATA_PRIMARY_LBA_15_8_8    0x1F4   ; LBA [15:8]
%define ATA_PRIMARY_LBA_23_16_8   0x1F5   ; LBA [23:16]
%define ATA_PRIMARY_LBA_27_24_8   0x1F6   ; Drive / LBA / Master
%define ATA_PRIMARY_STATUS_8      0x1F7   ; Status (R) / Command (W)

ata_secter_read:
    pusha
    push es
    
    ; Wait for ATA BSY to clear.
.wait_bsy:
    mov dx, ATA_PRIMARY_STATUS_8
    in al, dx
    test al, 0x80
    jnz .wait_bsy

    ; Drive / LBA / Master
    mov dx, ATA_PRIMARY_LBA_27_24_8
    mov al, 0xE0 ; LBA bits 24–27 are always zero.
    out dx, al

    ; Set the sector count from DAP+2.
    mov dx, ATA_PRIMARY_READ_SECTORS_8
    mov al, [si+2]
    out dx, al
    
    mov ax, [si+8] ; Low 32 bits of the LBA (only bits through 23 are used).

    ; LBA 0-7
    mov dx, ATA_PRIMARY_LBA_7_0_8
    out dx, al

    ; LBA 8-15
    mov dx, ATA_PRIMARY_LBA_15_8_8
    mov al, ah              ; LBA[15:8]
    out dx, al

    ; LBA 16-23
    mov dx, ATA_PRIMARY_LBA_23_16_8
    xor al, al              ; LBA[23:16] = 0 ; Always zero.
    out dx, al

    ; Issue the read command to the HDD.
    mov dx, ATA_PRIMARY_STATUS_8
    mov al, 0x20
    out dx, al

    ; Number of sectors to read
    xor cx, cx
    mov cl, [si+2]

    ; Load the buffer address from the DAP (si+4=offset, si+6=segment).
    mov bx, [si+4]      ; buffer offset
    mov ax, [si+6]      ; buffer segment
    mov es, ax

.read_sector:

.wait_drq:
    mov dx, ATA_PRIMARY_STATUS_8
    in al, dx
    test al, 0x08
    jz .wait_drq
    
    mov dx, ATA_PRIMARY_DATA_16
    mov di, 256             ; 512 bytes / 2
.read_word:
    in ax, dx
    mov [es:bx], ax
    add bx, 2
    dec di
    jnz .read_word
    loop .read_sector
    
    ; Success
    clc ; CF=0
    xor ah, ah
    jmp .done

.error:
    stc ; CF=1
    mov ah, 0x01

.done:
    pop es
    popa
    iret