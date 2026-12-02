20260116
# Purpose

Bare-metal C development often involves manually linking multiple source files. This experiment checks whether a call resolves to a function defined in another file.
Two C source files call the same function. The disassembly shows whether both calls target the same address.

# Source code

```main1.c
#include "func.h"

int main1(void) {
    foo();
    return 0;
}
```

```main2.c
#include "func.h"

int main2(void) {
    foo();
    return 0;
}
```

```func.h
void foo(void);
```

```func.c
#include "func.h"

void foo(void) {
    asm volatile("nop");  // Placeholder instruction
}
```

```linker.ld
ENTRY(main1) # Entry point

SECTIONS {
    /* The program is loaded at 0x8000. */
    . = 0x8000;

    .text : {
        *(.text*)
    }

    .rodata : {
        *(.rodata*)
    }

    .data : {
        *(.data*)
    }

    .bss : {
        *(.bss*)
        *(COMMON)
    }
    
    /DISCARD/ : {
        *(.eh_frame*)
        *(.eh_frame_hdr*)
        *(.comment*)
        *(.note*)
    }
}
```


# Compilation and disassembly

```cmp.sh
# chmod +x cmp.sh
gcc -m32 -ffreestanding -nostdlib -fno-pic -fno-pie -c main1.c -o main1.o
gcc -m32 -ffreestanding -nostdlib -fno-pic -fno-pie -c main2.c -o main2.o
gcc -m32 -ffreestanding -nostdlib -fno-pic -fno-pie -c func.c  -o func.o

ld -m elf_i386 -T linker.ld main1.o main2.o func.o -o kernel.elf
objcopy -O binary kernel.elf kernel.bin
objdump -D -b binary -m i386 -M intel kernel.bin
```

```bash
test@test-fujitsu:~/kaihatsu/ctoasm$ ./cmp.sh

kernel.bin:     file format binary


Disassembly of section .data:

00000000 <.data>:
   0:	55                   	push   ebp
   1:	89 e5                	mov    ebp,esp
   3:	83 ec 08             	sub    esp,0x8
   6:	e8 19 00 00 00       	call   0x24
   b:	b8 00 00 00 00       	mov    eax,0x0
  10:	c9                   	leave  
  11:	c3                   	ret    
  12:	55                   	push   ebp
  13:	89 e5                	mov    ebp,esp
  15:	83 ec 08             	sub    esp,0x8
  18:	e8 07 00 00 00       	call   0x24
  1d:	b8 00 00 00 00       	mov    eax,0x0
  22:	c9                   	leave  
  23:	c3                   	ret    
  24:	55                   	push   ebp
  25:	89 e5                	mov    ebp,esp
  27:	90                   	nop
  28:	90                   	nop
  29:	5d                   	pop    ebp
  2a:	c3                   	ret    
test@test-fujitsu:~/kaihatsu/ctoasm$ 
```

# Analysis
The two `call   0x24` instructions show that both main1() and main2() call foo().

# Why the two `call   0x24` instructions have different encodings

Machine-code format for `call`
`xx xx xx xx` is the **relative** distance from the next instruction to the target function.

```
E8 xx xx xx xx
```

The starting address of foo() is 0x24=36.
```
  24:	55                   	push   ebp
```

First call
```
   6:	e8 19 00 00 00       	call   0x24
```
Instruction address = 0x19=25. CALL instruction length = 5.
6+5+25=36


Second call
```
  18:	e8 07 00 00 00       	call   0x24
```
0x18=24
Instruction address = 0x07=7. CALL instruction length = 5.
7+5+24=36



