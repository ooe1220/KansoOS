20260116
# Purpose
This experiment examines the code a compiler generates when a pointer is assigned a literal address and used to store a value in memory.

```test.c
void foo(void) {
    volatile unsigned char* vram = (unsigned char*)0xB8000;
    vram[0] = 'A';
    vram[1] = 0x0F;
}
```

```linker.ld
ENTRY(foo) # Entry point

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

```
gcc -m32 -ffreestanding -fno-pic -fno-pie -c test.c -o test.o

ld -m elf_i386 \
   -T linker.ld \
   -nostdlib \
   -static \
   -o test.elf test.o

objcopy -O binary test.elf test.bin

objdump -D -b binary -m i386 -M intel test.bin
```

```bash
test@test-fujitsu:~/kaihatsu/ctoasm$ objdump -D -b binary -m i386 -M intel test.bin

test.bin:     file format binary


Disassembly of section .data:

00000000 <.data>:
   0:	55                   	push   ebp
   1:	89 e5                	mov    ebp,esp
   3:	83 ec 10             	sub    esp,0x10
   6:	c7 45 fc 00 80 0b 00 	mov    DWORD PTR [ebp-0x4],0xb8000
   d:	8b 45 fc             	mov    eax,DWORD PTR [ebp-0x4]
  10:	c6 00 41             	mov    BYTE PTR [eax],0x41
  13:	8b 45 fc             	mov    eax,DWORD PTR [ebp-0x4]
  16:	83 c0 01             	add    eax,0x1
  19:	c6 00 0f             	mov    BYTE PTR [eax],0xf
  1c:	90                   	nop
  1d:	c9                   	leave  
  1e:	c3                   	ret    
test@test-fujitsu:~/kaihatsu/ctoasm$ 
```

EAX=0xB8000
[EAX]=0x41 (ASCII 'A')
The instructions above perform this store.
The generated code loads the address into a register and stores the value through that register.

# With optimization

Compile with `-O2` and examine the result.

```bash
gcc -m32 -ffreestanding -fno-pic -fno-pie -O2 -c test.c
```

```bash
test@test-fujitsu:~/kaihatsu/ctoasm$ objdump -D -b binary -m i386 -M intel test.bin

test.bin:     file format binary


Disassembly of section .data:

00000000 <.data>:
   0:	c6 05 00 80 0b 00 41 	mov    BYTE PTR ds:0xb8000,0x41
   7:	c6 05 01 80 0b 00 0f 	mov    BYTE PTR ds:0xb8001,0xf
   e:	c3                   	ret    
test@test-fujitsu:~/kaihatsu/ctoasm$ 
```

The compiler now uses an absolute-address store.
