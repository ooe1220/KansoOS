bits 16

; ============================================================
; Check CPUID support in real mode.
; Check whether EFLAGS bit 21 (ID) can be toggled.
; Returns AL = 1 if CPUID is supported, or 0 otherwise.
; ============================================================
; The unsupported path is untested because no CPU without CPUID was available. Testing in 86Box is planned.
cpuid_check:
    pushfd                  ; Save the current EFLAGS.
    pop     eax
    mov     ecx, eax        ; Save a copy for comparison.
    xor     eax, 0x200000   ; Toggle bit 21 (ID).
    push    eax
    popfd
    pushfd
    pop     eax             ; Read back EFLAGS to check whether the bit changed.
    push    ecx
    popfd                   ; Restore EFLAGS.

    xor     eax, ecx        ; The result is nonzero if bit 21 changed.
    jz      .no_cpuid

    mov si, msg_cpuid_ok
    call print_string

    mov     al, 1
    jmp     .done

.no_cpuid:

    mov si, msg_no_cpuid
    call print_string

    xor     al, al
.done:
    ret

msg_cpuid_ok    db "CPUID supported", 0x0D, 0x0A, 0
msg_no_cpuid    db "CPUID not supported", 0x0D, 0x0A, 0