bits 16
real_to_prot:
    
    ; Save the return address.
    pop ax                      ; Return IP pushed by the near call
    mov [pm_return_ip16], ax
    mov [pm_return_cs16], cs

    ; Load the GDT.
    lgdt [gdt_descriptor]

    ; Enable 32-bit protected mode.
    mov eax, cr0
    or eax, 1
    mov cr0, eax

    ; Jump to 32-bit code.
    jmp dword 0x08:pm_start

bits 32
pm_start:
    ; Set up flat data segments.
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x900000

    ; Return address = CS * 16 + IP. Convert the saved 16-bit CS:IP to a linear address.
    xor  eax, eax
    mov  ax, [pm_return_cs16]     ; CS
    shl  eax, 4                   ; CS << 4
    movzx ebx, word [pm_return_ip16]
    add  eax, ebx                 ; EAX = CS*16 + IP (20-bit real-mode address)
    push eax
    ret


bits 32

align 4
prot_to_real: ; 32bit mode -> 16bit mode

    pop eax
    mov [pm_return_eip32], eax

    ; Select the 16-bit data segment. 0x20 selects GDT[4].
    ; D=0 selects 16-bit default instruction sizes.
    mov ax, 0x20
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    jmp 0x18:rm_seg

bits 16

rm_seg:

    ; PE = 0
    mov eax, cr0
    and eax, 0xFFFFFFFE
    mov cr0, eax
    
    ; Enter 16-bit mode with CS = 0.
    jmp 0:real_mode

real_mode:

    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax
    mov sp, 0x7C00

    mov si, enter_rm
    call print_string

    mov eax,  [pm_return_eip32]

    mov edx, eax
    and dx, 0x0F                 ; IP = low four bits (remainder).
    shr eax, 4                   ; CS = upper bits (divide by 16).

    push ax                      ; CS
    push dx                      ; IP
    retf                         ; far return

; ------------------GDT--------------------
gdt_start:
    dq 0x0000000000000000            ; NULL

gdt_code:                             ; 0x08
    dq 0x00CF9A000000FFFF           ; limit 0-15 / base 0-23 / code / flags

gdt_data:                              ; 0x10
    dq 0x00CF92000000FFFF            ; limit 0-15 / base 0-23 / data / flags

gdt_code16:                         ; 0x18
    dq 0x00009E000000FFFF            ; 16bit code / base=0 / limit=0xFFFF / G=0 D=0

gdt_data16:                          ; 0x20
    dq 0x000092000000FFFF            ; 16bit data / base=0 / limit=0xFFFF / G=0

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

; ----------RETURN ADDRESS------------

align 4
pm_return_ip16:   dw 0x0000            ; Return IP pushed by the 16-bit to 32-bit call
pm_return_cs16:   dw 0x0000            ; 16-bit return CS

pm_return_eip32:  dd 0x00000000   ; Return EIP pushed by the 32-bit to 16-bit call

enter_rm db "Returned to Real Mode.", 0x0D, 0x0A, 0
