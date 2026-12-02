; Unexpected QEMU behavior
; INT 13h fails if DL is saved to memory and restored. Leave DL untouched until INT 13h runs.
; (xor ax,ax xor ax,ax) and (sub ax,ax xor ax,ax) fail, but (mov ax,0 xor ax,ax) succeeds. The cause is unknown.
[BITS 16]
[ORG 0x7C00]

start
jmp code

boot_drive:
dw 0

code:
    ; Normalize CS:IP to 0x0000:0x7C00 for BIOSes that enter at 0x07C0:0x0000.
    jmp 0x0000:real_start
real_start:

    ; Initialize the segment registers.
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    
    ; Relocate the MBR to a safe address (0x0600).
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov si, 0x7C00
    mov di, 0x0600
    mov cx, 512
    rep movsb

    ; Do not boot on an 8086.
    call is8086
    je not_8086
    jne is_8086
    
is_8086:
    mov si, msg_386only
    call print_string
hang:
    cli
    hlt
    jmp hang
    
not_8086: ; Boot the OS if the CPU is newer than the 8086.

    mov si, msg_not_8086
    call print_string
    
    mov si, msg_loading - start + 0x0600
    call print_string
        
    ; After relocation to 0x600, near calls and jumps remain relative and can still use the same labels.
    ; Relocate to 0x0600. Relative calls and jumps still work. Recalculate far jump targets.
    jmp 0x0000:(continue - start + 0x0600)

continue:

    mov si, msg_relocated - start + 0x0600
    call print_string
    
    ; Load the VBR into 0x7C00, overwriting this code.
    xor ax, ax
    mov ds, ax
    mov ah, 0x42
    mov si, mbr_dap
    int 0x13
    jc disk_error

    push dx           ; Pass the drive number to the MBR.
    jmp 0x0000:0x7C00 ; Transfer control to the VBR.

; === DAP ===
mbr_dap:
    db 0x10
    db 0x00
    dw 1                  ; One sector (512-byte VBR)
    dw 0x7C00             ; Buffer offset
    dw 0x0000             ; Buffer segment
    dd 63                 ; LBA matches the partition table.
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

disk_error:
    mov si, msg_disk_error - start + 0x0600
    call print_string
    jmp $

; =========================================
; 8086 detection: ZF=1 for 286 or newer, ZF=0 for the 8086 family.
; =========================================
is8086:
    push sp          ; An 8086-family CPU pushes SP-2.
    pop  bx
    cmp  bx, sp      ; Matching values indicate a newer CPU.
    ret

msg_loading db "[MBR] Execution started at 0x0000:0x7C00", 0x0D, 0x0A, 0
msg_relocated db "[MBR] Relocated to 0x0000:0x0600", 0x0D, 0x0A, 0
msg_disk_error db "Disk read error!", 0x0D, 0x0A, 0

msg_386only   db "[MBR] This OS is 386-only. Booting from an 8086 is not supported.", 0x0D, 0x0A, 0
msg_not_8086  db "[MBR] CPU check passed. Continuing...", 0x0D, 0x0A, 0

; Pad the remainder of the MBR.
times 446-($-$$) db 0

; --- First partition ---
db 0x80               ; Active partition
db 0x01, 0x01, 0x00   ; CHS start = C=0, H=1, S=1
db 0x06               ; Partition type (FAT16)
db 0xFF, 0xFF, 0xFF   ; Ending CHS address (maximum value, ignored)
dd 63                ; Starting LBA
dd 1985              ; Partition size: 2048 - 63 = 1985 sectors

; --- Three remaining empty partitions ---
times 16*3 db 0       ; Zero-fill three 16-byte partition entries.

dw 0xAA55
; nasm -f bin src/boot/mbr.asm -o build/mbr.bin -l build/mbr.lst
; cat build/mbr.lst
; hexdump -C build/mbr.bin
