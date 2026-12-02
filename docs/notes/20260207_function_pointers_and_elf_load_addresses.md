
# Purpose
This experiment examines function pointers in C.
The author needs to understand how function pointers work to use them to access common libraries from a custom OS.

# Test code

```test.c
#include <stdio.h>

void hello() {
    printf("hello\n");
}

int main() {

    void (*fp)();

    fp = hello;

    printf("hello addr = %p\n", hello);
    printf("fp    addr = %p\n", fp);

    fp();   // Indirect call
    
    asm volatile("int3");  // Stop execution.

    return 0;
}
```

# Experiment

```bash
gcc -m32 -g test.c -o test
objdump -d test
readelf -l test

gdb ./test
run
info proc mappings
```

## Offset of hello in the ELF file

Inspect the ELF program headers to identify the segment containing `.text`.
The E flag identifies the executable segment that contains `.text`.

```
test@test-fujitsu:~/kaihatsu/ctest$ readelf -l test

Elf file type is DYN (Position-Independent Executable file)
Entry point 0x1080
There are 11 program headers, starting at offset 52

Program Headers:
  Type           Offset   VirtAddr   PhysAddr   FileSiz MemSiz  Flg Align
  PHDR           0x000034 0x00000034 0x00000034 0x00160 0x00160 R   0x4
  INTERP         0x000194 0x00000194 0x00000194 0x00013 0x00013 R   0x1
      [Requesting program interpreter: /lib/ld-linux.so.2]
  LOAD           0x000000 0x00000000 0x00000000 0x003f4 0x003f4 R   0x1000
  LOAD           0x001000 0x00001000 0x00001000 0x00260 0x00260 R E 0x1000  << executable segment
  LOAD           0x002000 0x00002000 0x00002000 0x00140 0x00140 R   0x1000
  LOAD           0x002ed4 0x00003ed4 0x00003ed4 0x00134 0x00138 RW  0x1000
  ...(omitted)...
```

The loader reads this segment starting at file offset 0x1000 and maps it at virtual address load base + 0x1000.

```
  Type           Offset   VirtAddr 
  LOAD           0x001000 0x00001000
```

The offset of `hello` is `11ad`.
```
test@test-fujitsu:~/kaihatsu/ctest$ objdump -d test

test:     file format elf32-i386


Disassembly of section .init:

00001000 <_init>:
    1000:	f3 0f 1e fb          	endbr32 
    1004:	53                   	push   %ebx

...(omitted)...

000011ad <hello>:
    11ad:	55                   	push   %ebp
    11ae:	89 e5                	mov    %esp,%ebp
    11b0:	53                   	push   %ebx

...(omitted)...
```

## Locating the runtime mapping

The executable can be loaded at different addresses.
(The author's custom OS uses a fixed load address for simplicity.)
```
test@test-fujitsu:~/kaihatsu/ctest$ ./test
hello addr = 0x5956d1ad
fp    addr = 0x5956d1ad
hello
test@test-fujitsu:~/kaihatsu/ctest$ ./test
hello addr = 0x63dfa1ad
fp    addr = 0x63dfa1ad
hello
test@test-fujitsu:~/kaihatsu/ctest$ ./test
hello addr = 0x597b71ad
fp    addr = 0x597b71ad
hello
```

The actual address is determined at runtime, so use GDB to inspect it.

```
test@test-fujitsu:~/kaihatsu/ctest$ gdb ./test

...(omitted)...
hello addr = 0x565561ad
fp    addr = 0x565561ad
hello

Program received signal SIGTRAP, Trace/breakpoint trap.

main () at test.c:30
30	    return 0;
(gdb) info proc mappings
process 9321
Mapped address spaces:

	Start Addr   End Addr       Size     Offset  Perms   objfile
	0x56555000 0x56556000     0x1000        0x0  r--p   /home/test/kaihatsu/ctest/test
		0x56556000 0x56557000     0x1000     0x1000  r-xp   /home/test/kaihatsu/ctest/test  << executable mapping
	0x56557000 0x56558000     0x1000     0x2000  r--p   /home/test/kaihatsu/ctest/test
		...(omitted)...
```

The mapping with r-xp permissions contains `.text`.
The executable segment is therefore mapped starting at `0x56556000`.

# What a function pointer holds
The ELF offset of hello is `11ad`.
The offset of hello within the executable segment is 0x11ad-0x1000=0x1ad.
Adding this offset to the mapping base gives 0x56556000+0x1ad=0x565561ad, which matches the runtime address.

A function pointer holds a code address that an indirect CALL or JMP can use as its target.

The compiler translates `fp()` into the following machine code.
```
    122c:	8b 45 f4             	mov    -0xc(%ebp),%eax
    122f:	ff d0                	call   *%eax
```
