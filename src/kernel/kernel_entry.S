#include "lib/memmap.h"
.code32
.global start
.extern kernel_main

start:
    mov $KERNEL_STACK_TOP, %esp
    jmp kernel_main