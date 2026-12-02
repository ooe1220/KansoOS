20260117

# Introduction
This experiment examines the purpose of each ELF section.
KansoOS ultimately uses a flat binary, but the build produces an intermediate ELF file.

# Commands used in the experiment

```
gcc -m32 -ffreestanding -fno-pic -fno-pie -O0 -c test.c -o test.o

readelf -S test.o
objdump -s -j .data test.o
objdump -s -j .rodata test.o
objdump -D -j .text test.o -M intel
```


# Purpose of each section

.text : Executable machine code
.data : Initialized global variables
.bss : Zero-initialized global variables with no data bytes stored in the file
.rodata : Read-only constants and string literals such as "Hello" in `printf("Hello");`

# Source code

```test.c
/* .data section: initialized global variables */
int initialized_var = 42;

/* .bss section: uninitialized global variables */
int uninitialized_var;

/* With const: .rodata. Without const: .data. */
const char message[] = "Hello, ELF!";

void foo(char *s);

/* .text section: executable code */
void test_main() {
    initialized_var += 1;
    uninitialized_var = 100;

    volatile const char *msg = message;
    (void)msg;
    
    foo("ABC");
}

void foo(char *s) {
    s[0]='X';
    s[1]='Y';
}
```

# Inspecting section contents

```
test@test-fujitsu:~/kaihatsu/ctoasm$ readelf -S test.o
objdump -s -j .data test.o
objdump -s -j .rodata test.o
objdump -D -j .text test.o -M intel
There are 13 section headers, starting at offset 0x27c:

Section Headers:
  [Nr] Name              Type            Addr     Off    Size   ES Flg Lk Inf Al
  [ 0]                   NULL            00000000 000000 000000 00      0   0  0
  [ 1] .text             PROGBITS        00000000 000034 00004c 00  AX  0   0  1
  [ 2] .rel.text         REL             00000000 0001dc 000030 08   I 10   1  4
  [ 3] .data             PROGBITS        00000000 000080 000004 00  WA  0   0  4
  [ 4] .bss              NOBITS          00000000 000084 000004 00  WA  0   0  4
  [ 5] .rodata           PROGBITS        00000000 000084 000010 00   A  0   0  4
  [ 6] .comment          PROGBITS        00000000 000094 00002e 01  MS  0   0  1
  [ 7] .note.GNU-stack   PROGBITS        00000000 0000c2 000000 00      0   0  1
  [ 8] .eh_frame         PROGBITS        00000000 0000c4 000058 00   A  0   0  4
  [ 9] .rel.eh_frame     REL             00000000 00020c 000010 08   I 10   8  4
  [10] .symtab           SYMTAB          00000000 00011c 000090 10     11   4  4
  [11] .strtab           STRTAB          00000000 0001ac 000030 00      0   0  1
  [12] .shstrtab         STRTAB          00000000 00021c 00005f 00      0   0  1
Key to Flags:
  W (write), A (alloc), X (execute), M (merge), S (strings), I (info),
  L (link order), O (extra OS processing required), G (group), T (TLS),
  C (compressed), x (unknown), o (OS specific), E (exclude),
  D (mbind), p (processor specific)

test.o:     file format elf32-i386

Contents of section .data:
 0000 2a000000                             *...            

test.o:     file format elf32-i386

Contents of section .rodata:
 0000 48656c6c 6f2c2045 4c462100 41424300  Hello, ELF!.ABC.

test.o:     file format elf32-i386


Disassembly of section .text:

00000000 <test_main>:
   0:	55                   	push   ebp
   1:	89 e5                	mov    ebp,esp
   3:	83 ec 18             	sub    esp,0x18
   6:	a1 00 00 00 00       	mov    eax,ds:0x0
   b:	83 c0 01             	add    eax,0x1
   e:	a3 00 00 00 00       	mov    ds:0x0,eax
  13:	c7 05 00 00 00 00 64 	mov    DWORD PTR ds:0x0,0x64
  1a:	00 00 00 
  1d:	c7 45 f4 00 00 00 00 	mov    DWORD PTR [ebp-0xc],0x0
  24:	83 ec 0c             	sub    esp,0xc
  27:	68 0c 00 00 00       	push   0xc
  2c:	e8 fc ff ff ff       	call   2d <test_main+0x2d>
  31:	83 c4 10             	add    esp,0x10
  34:	90                   	nop
  35:	c9                   	leave  
  36:	c3                   	ret    

00000037 <foo>:
  37:	55                   	push   ebp
  38:	89 e5                	mov    ebp,esp
  3a:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
  3d:	c6 00 58             	mov    BYTE PTR [eax],0x58
  40:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
  43:	83 c0 01             	add    eax,0x1
  46:	c6 00 59             	mov    BYTE PTR [eax],0x59
  49:	90                   	nop
  4a:	5d                   	pop    ebp
  4b:	c3                   	ret    
test@test-fujitsu:~/kaihatsu/ctoasm$ 
```

`int initialized_var = 42;` is an initialized global, so it resides in `.data`.
```
Contents of section .data:
 0000 2a000000                             *...   
```

The array in `const char message[] = "Hello, ELF!";` and the string literal in `foo("ABC");` are read-only and reside in `.rodata`.
```
Contents of section .rodata:
 0000 48656c6c 6f2c2045 4c462100 41424300  Hello, ELF!.ABC.
```

Executable code resides in `.text`.
```
Disassembly of section .text:

00000000 <test_main>:
   0:	55                   	push   ebp
   1:	89 e5                	mov    ebp,esp
```

BSS has no file bytes to dump.

Remove the `const` qualifier and compare `.rodata` and `.data`.
```
const char message[] = "Hello, ELF!";
```

Change the declaration as shown below.
```
char message[] = "Hello, ELF!";
```

The writable array `message[]` now resides in `.data`.
```
test@test-fujitsu:~/kaihatsu/ctoasm$ objdump -s -j .data test.o
objdump -s -j .rodata test.o

test.o:     file format elf32-i386

Contents of section .data:
 0000 2a000000 48656c6c 6f2c2045 4c462100  *...Hello, ELF!.

test.o:     file format elf32-i386

Contents of section .rodata:
 0000 41424300                             ABC.     
```

