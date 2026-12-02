#ifndef X86_SYSCALL_H
#define X86_SYSCALL_H

// Initialize system calls by installing the handler at IDT vector 0x80.
void init_syscall(void);

#endif

