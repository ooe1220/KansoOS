[BITS 16]
[ORG 0x7C00]

jmp start
nop

times 59 db 0

start:
    ; Normalize CS:IP to 0x0000:0x7C00 for BIOSes that enter at 0x07C0:0x0000.

    jmp 0x0000:real_start
real_start:

    xor ax, ax
    mov ds, ax
    mov es, ax
    mov si, 0x7C00

    push dx
    mov si, msg_loaded
    call print_string
    pop dx    ; Drive number

    ; --- Check for INT 13h extensions ---
    mov ah, 0x41
    mov bx, 0x55AA
    int 0x13
    jc  .no_ext             ; CF=1 means extensions are unavailable.
    cmp bx, 0xAA55
    jne .no_ext
    test cx, 1              ; Bit 0 indicates packet read/write support.
    jz  .no_ext
    jmp .ext_ok

.no_ext:
    mov si, msg_noext
    call print_string
    jmp hang_hlt
.ext_ok:

    ; mshowfat -i build/fat16.img '::POST.BIN'
    ; mshowfat -i build/fat16.img '::KERNEL.BIN'
    mov  ah, 0x42      ; Extended LBA read
    mov  si, dap_post       ; Pointer to the DAP
    int  0x13
    jc   load_error

    mov  ah, 0x42
    mov  si, dap_kernel
    int  0x13
    jc   load_error

    ; Jump to the POST code.
    ;jmp  0x0000:0x8000
    jmp  0x0800:0x0000

; === DAP (Disk Address Packet) ===
dap_kernel:
    db 0x10            ; DAP size (16 bytes)
    db 0x00            ; Reserved
    dw 128             ; Number of sectors to read
    dw 0x0000       ; Offset
    dw 0x1800       ; Segment
    dd 200             ; Low 32 bits of the LBA. Using mcopy to copy kernel.bin just after FAT16 initialization puts it at LBA 72, the start of the data area. A future version will derive this from the BPB.
    dd 0               ; High 32 bits of the LBA (normally 0)

dap_post:
    db 0x10
    db 0x00
    dw 128
    dw 0x0000
    dw 0x0800
    dd 72
    dd 0
    
print_string:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    int 0x10
    jmp print_string
.done:
    ret
    
; Failed to load the kernel.
load_error:
    mov si, error_msg
    call print_string

hang_hlt:
    cli
    jmp hang_hlt
    
msg_loaded db "[VBR] Execution started at 0x0000:0x7C00", 0x0D, 0x0A, 0
msg_noext db "INT 13h extensions (AH=42h) not supported", 0x0D, 0x0A, 0
error_msg db "Failed to load KERNEL.BIN / POST.BIN", 0x0D, 0x0A, 0

; Record the boot device for the initial filesystem mount.
times 0x1FD-($-$$) db 0   ; Zero-pad to 0x1FD (509).
rootdev_sig db 'H' ; HDD

; Pad the rest of the sector to 512 bytes.
times 510-($-$$) db 0
dw 0xAA55

;hexdump -C build/vbr.bin
;objdump -b binary -m i8086 -D build/vbr.bin
