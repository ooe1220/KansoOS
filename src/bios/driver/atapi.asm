; ============================================================
; ATAPI extended read driver
;
; DS:SI points to the DAP. Preserve both registers.
; DAP layout (relative to DS:SI):
; +0x00 : db 0x10        ; Size (16 bytes)
; +0x01 : db 0x00        ; Reserved
; +0x02 : dw sectors     ; Number of sectors to read
; +0x04 : dw offset     ; Buffer offset
; +0x06 : dw segment    ; Buffer segment
; +0x08 : dd lba_low    ; Low 32 bits of the LBA
; +0x0C : dd lba_high   ; High 32 bits of the LBA
;
; ATAPI (CD/DVD) uses 2048-byte sectors.
; Interpret the DAP sector count in 2048-byte units (ATA uses 512-byte units).
; READ(10) addresses 2048-byte blocks, so use the LBA at DAP+0x08 directly.
; ============================================================

%define ATA_DATA    0x170
%define ATA_FEAT    0x171
%define ATA_BC_LOW  0x174
%define ATA_BC_HIGH 0x175
%define ATA_DEV     0x176
%define ATA_CMD     0x177

%define DEV_MASTER  0xA0
%define ST_ERR      0x01
%define ST_DRQ      0x08
%define ST_BSY      0x80

%define CMD_IDENTIFY    0xA1
%define CMD_PACKET      0xA0
%define CMD_READ_10     0x28

%define SECTOR_SIZE 2048

; ------------------------------------------------------------
; atapi_secter_read
;   DS:SI -> DAP
; Read the requested number of 2048-byte sectors into ES:BX.
; ------------------------------------------------------------
atapi_secter_read:
    pusha
    push es

    ; Load the sector count from the DAP into CX for the loop.
    movzx cx, word [si+2]       ; DAP+2 = sector count
    test cx, cx
    jz  .error                  ; A zero sector count is an error.

    mov bx, [si+4]              ; BX = DAP+0x04 (offset)
    mov ax, [si+6]              ; AX = DAP+0x06 (segment)
    mov es, ax                  ; ES ← AX

.next_sector:
    push cx
    push bx                     ; Save ES:BX, the destination for this sector.

    ; Preserve DS:SI (DAP). Reload the LBA from DAP+0x08 before passing it to the reader.
    mov ax, [si+0x08]           ; Low 16 bits of the LBA
    mov dx, [si+0x0A]           ; High 16 bits of the LBA
    call atapi_read_sector      ; Read one sector (2048 bytes) into ES:BX.

    pop bx                      ; Restore the destination and advance it by 2048 bytes.
    add bx, SECTOR_SIZE
    pop cx
    jc  .error                  ; Exit on error.

    inc dword [si+0x08]         ; Increment the low half of the DAP LBA.
    jnz .no_lba_hi
    inc dword [si+0x0C]         ; Increment the high half only on carry.
.no_lba_hi:

    dec cx
    jnz .next_sector

    clc
    xor ah, ah
    jmp .done

.error:
    stc
    mov ah, 0x01
.done:
    pop es
    popa
    iret

; ------------------------------------------------------------
; atapi_read_sector: Read one sector (2048 bytes).
; Input: DX:AX = LBA (low 32 bits), ES:BX = buffer.
; Return: CF=0 on success, CF=1 on failure.
; Preserves DS:SI (DAP).
; ------------------------------------------------------------
atapi_read_sector:
    pusha
    push es
    push ds
    push si                     ; Preserve DS:SI (DAP).

    push cs
    pop  ds                     ; Access the scratch area (atapi_cdb) through CS.

    mov [atapi_lba], ax         ; Low half of the LBA
    mov [atapi_lba+2], dx       ; High half of the LBA

    ; --- Build the READ(10) CDB ---
    mov byte [atapi_cdb+0], CMD_READ_10
    mov byte [atapi_cdb+1], 0
    mov al, [atapi_lba+3]
    mov [atapi_cdb+2], al       ; LBA[31:24]
    mov al, [atapi_lba+2]
    mov [atapi_cdb+3], al       ; LBA[23:16]
    mov al, [atapi_lba+1]
    mov [atapi_cdb+4], al       ; LBA[15:8]
    mov al, [atapi_lba+0]
    mov [atapi_cdb+5], al       ; LBA[7:0]
    mov byte [atapi_cdb+6], 0
    mov byte [atapi_cdb+7], 0
    mov byte [atapi_cdb+8], 1   ; Read one sector at a time.
    mov byte [atapi_cdb+9], 0
    mov byte [atapi_cdb+10], 0
    mov byte [atapi_cdb+11], 0

    mov di, bx                  ; DI = buffer offset (ES is unchanged).

    ; --- Wait for both BSY and DRQ to clear ---
    mov dx, ATA_CMD
.wait_idle:
    in  al, dx
    test al, (ST_BSY | ST_DRQ)
    jnz .wait_idle

    ; --- Features=0 (PIO) ---
    mov dx, ATA_FEAT
    xor al, al
    out dx, al

    ; --- Byte Count = 2048 (0x0800) ---
    mov dx, ATA_BC_LOW
    xor al, al
    out dx, al
    mov dx, ATA_BC_HIGH
    mov al, 0x08
    out dx, al
    call io_wait

    ; --- Device = Master ---
    mov dx, ATA_DEV
    mov al, DEV_MASTER
    out dx, al
    call io_wait

    ; --- Issue PACKET ---
    mov dx, ATA_CMD
    mov al, CMD_PACKET
    out dx, al
    call io_wait

    call wait_drq
    jc  .fail

    ; --- Send the CDB (12 bytes, 6 words) ---
    mov dx, ATA_DATA
    mov si, atapi_cdb
    mov cx, 6
.cdb_loop:
    lodsw                       ; AX = [DS:SI], SI += 2
    out dx, ax
    loop .cdb_loop

    call wait_drq
    jc  .fail

    mov dx, ATA_CMD
    in  al, dx
    test al, ST_DRQ
    jz  .fail

    ; --- Actual transfer size in bytes ---
    mov dx, ATA_BC_LOW
    in  al, dx
    mov cl, al
    mov dx, ATA_BC_HIGH
    in  al, dx
    mov ch, al                  ; CX = limit
    jcxz .use_default
    cmp cx, SECTOR_SIZE
    jbe .limit_ok
.use_default:
    mov cx, SECTOR_SIZE
.limit_ok:
    and cx, 0xFFFE              ; Round down to an even byte count.

    ; --- Transfer to ES:DI ---
    mov dx, ATA_DATA
    shr cx, 1                   ; Word count
.recv_loop:
    in  ax, dx
    mov es:[di], ax
    add di, 2
    loop .recv_loop

    clc
    jmp .done
.fail:
    stc
.done:
    pop si
    pop ds
    pop es
    popa
    ret

; ------------------------------------------------------------
; wait_drq: Wait for DRQ to be set (CF=1 on ERR).
; ------------------------------------------------------------
wait_drq:
    mov dx, ATA_CMD
.loop:
    in  al, dx
    test al, ST_ERR
    jnz .fail
    test al, ST_BSY
    jnz .loop
    test al, ST_DRQ
    jz  .loop
    clc
    ret
.fail:
    stc
    ret

io_wait:
    out 0x80, al
    ret

; ------------------------------------------------------------
; Driver-local scratch storage, separate from the DAP.
; ------------------------------------------------------------
    align 2
atapi_lba:  dd 0
atapi_cdb:  times 12 db 0