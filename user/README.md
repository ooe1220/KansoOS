
# KansoOS system call flow

## User space

The wrappers in `lib/os.h` put the system call number in EAX and execute `int 0x80`.

## Kernel

The system call functions are in `x86/syscall.c`. The `syscall_handler` entry point is implemented in `syscall_entry.S`.

Executing `int 0x80` in a user program transfers control to `syscall_handler` in `syscall_entry.S`.

The handler selects a system call using EAX, pushes its arguments from EBX and subsequent registers onto the stack, and calls the corresponding function in `x86/syscall.c`. That function invokes the kernel operation.

