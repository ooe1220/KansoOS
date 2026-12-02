# The entry point was originally written as inline assembly in C.
# When compiling the C code as position-independent code (PIC), GCC
# inserted an `add $0x1,%eax` instruction that clobbered EAX, the system call number.
# The system call entry point was therefore rewritten in assembly.
#include "syscall_num.h" 
.intel_syntax noprefix
.global syscall_handler

syscall_handler:
    pusha

    ## Debug check: Display 'B' in VRAM.
    # mov edi, 0xB8002
    # mov byte ptr [edi], 'B'
    # mov byte ptr [edi+1], 0x0F
    
    # Dispatch by system call number.
    cmp eax, SYS_WRITE
    je syscall_write

    cmp eax, SYS_READ_SECT
    je syscall_read_sector
    
    cmp eax, SYS_FS_OPEN
    je syscall_fs_open

    cmp eax, SYS_FS_READ
    je syscall_fs_read

    cmp eax, SYS_FS_CLOSE
    je syscall_fs_close
    
    cmp eax, SYS_UMALLOC
    je syscall_umalloc

    cmp eax, SYS_UFREE
    je syscall_ufree

    cmp eax, SYS_GFX_FLIP
    je syscall_gfx_flip

    cmp eax, SYS_GETCHAR
    je syscall_getchar

    
syscall_write:
    push ebx                # Argument (string pointer)
    call handle_write
    add esp, 4
    jmp syscall_done
    
syscall_read_sector:
    push ecx        # buffer
    push ebx        # lba
    call handle_read_sector
    add esp, 8
    # EAX holds the return value (0 on success).
    jmp syscall_done
    
syscall_fs_open:
    push ebx                # filename
    call handle_fs_open
    add esp, 4
    jmp syscall_done

syscall_fs_read:
    push edx                # size
    push ecx                # buf
    push ebx                # fd
    call handle_fs_read
    add esp, 12
    jmp syscall_done

syscall_fs_close:
    push ebx                # fd
    call handle_fs_close
    add esp, 4
    jmp syscall_done
    
    
syscall_umalloc:
    push ebx                # size
    call handle_umalloc
    add esp, 4
    jmp syscall_done

syscall_ufree:
    push ebx                # ptr
    call handle_ufree
    add esp, 4
    jmp syscall_done

syscall_gfx_flip:
    push ebx                # EBX = &g_gfx (pointer to the user-space struct gfx_buf).
    call handle_gfx_flip
    add esp, 4
    jmp syscall_done

syscall_getchar:               # No arguments to push.
    call handle_getchar
    jmp syscall_done

syscall_done:
    mov [esp+28], eax # Replace the EAX saved by pusha with the return value so popa preserves it.
    popa
    iret

