bits 32

checksum:

    mov   edi, 0x200000
    mov   ecx, 65536
    call  calc

    ; (qemu) x/4xb 0x8006
    ; (qemu) info registers
    cmp   eax, [expected_sum]     ; Verify using an additive checksum.
    jne   .fail
    ret

.fail:
    cli
    hlt
    jmp   .fail

; EDI = start address, ECX = byte count
; Returns EAX = sum.
calc:
    xor   eax, eax
.loop:
    movzx ebx, byte [edi]
    add   eax, ebx
    inc   edi
    loop  .loop
    ret
