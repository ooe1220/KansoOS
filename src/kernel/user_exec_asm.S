#include "lib/memmap.h"
// argc: argument count. argv: argument vector.
// If no arguments are supplied, argc=1 and argv[0] is the filename.
.global user_exec
    .type   user_exec, @function
user_exec:
    push    %ebp
    mov     %esp, %ebp
    push    %ebx
    push    %esi
    push    %edi

    /* Save the kernel ESP and EBP in static storage. */
    cli
    mov     %esp, saved_kernel_esp
    mov     %ebp, saved_kernel_ebp
    sti

    /* Load arguments into registers (calling convention: [ebp+8]=entry, +12=argc, +16=argv). */
    mov     0x8(%ebp),  %ebx      /* entry */
    mov     0xc(%ebp),  %esi      /* argc  */
    mov     0x10(%ebp), %edi      /* argv  */

    /* Switch to the user stack. */
    mov     $USER_STACK_TOP, %esp
    xor     %ebp, %ebp

    /* cdecl: Push arguments in reverse order. */
    push    %edi                  /* argv */
    push    %esi                  /* argc */
    call    *%ebx

    /* Release the arguments and restore the kernel ESP and EBP. */
    add     $8, %esp // Reserved for future stack saving.
    cli
    mov     saved_kernel_esp, %esp
    mov     saved_kernel_ebp, %ebp
    sti

    pop     %edi
    pop     %esi
    pop     %ebx
    pop     %ebp
    ret
    .size   user_exec, .-user_exec

    .section .bss
    .global saved_kernel_esp
    .global saved_kernel_ebp
    .align 4
saved_kernel_esp:
    .long 0
saved_kernel_ebp:
    .long 0