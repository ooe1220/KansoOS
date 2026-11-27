bits 32
global start
extern kernel_main

start:
    mov esp, 0x900000
    jmp  kernel_main