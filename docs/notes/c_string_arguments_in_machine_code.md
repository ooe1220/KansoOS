20260117
# Introduction
This experiment examines the machine code that passes a C string to a function.

A flat binary drops section information, so the disassembler interprets all bytes as machine code.
This makes strings harder to locate, so the experiment uses ELF.

# Commands used in the experiment

```bash
# Disable optimization.
gcc -m32 -ffreestanding -fno-pic -fno-pie -O0 -c test.c -o test.o

# Enable optimization.
gcc -m32 -ffreestanding -fno-pic -fno-pie -O2 -c test.c -o test.o


# Link at 0x8000 for simplicity.
ld -m elf_i386 \
   -T linker.ld \
   -nostdlib \
   -static \
   -o test.elf test.o

objdump -d -Mintel test.elf
objdump -s -j .data test.elf
objdump -s -j .rodata test.elf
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

# func("STRING")

First, pass a string literal directly as an argument and inspect how the caller supplies it.

```
void foo(char *s) {
    s[0]='X';
    s[1]='Y';
}


void main(void) {
    foo("ABC");
}
```

## Without optimization (-O0)

The string begins at address `8028`. Before calling `foo()`, the caller executes `push   0x8028` to place the **address of the first character** on the stack.


```
test@test-fujitsu:~/kaihatsu/ctoasm$ objdump -d -Mintel test.elf
objdump -s -j .data test.elf
objdump -s -j .rodata test.elf

test.elf:     file format elf32-i386


Disassembly of section .text:

00008000 <foo>:
    8000:	55                   	push   ebp
    8001:	89 e5                	mov    ebp,esp
    8003:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
    8006:	c6 00 58             	mov    BYTE PTR [eax],0x58
    8009:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
    800c:	83 c0 01             	add    eax,0x1
    800f:	c6 00 59             	mov    BYTE PTR [eax],0x59
    8012:	90                   	nop
    8013:	5d                   	pop    ebp
    8014:	c3                   	ret    

00008015 <main>:
    8015:	55                   	push   ebp
    8016:	89 e5                	mov    ebp,esp
    8018:	68 28 80 00 00       	push   0x8028
    801d:	e8 de ff ff ff       	call   8000 <foo>
    8022:	83 c4 04             	add    esp,0x4
    8025:	90                   	nop
    8026:	c9                   	leave  
    8027:	c3                   	ret    

test.elf:     file format elf32-i386

objdump: section '.data' mentioned in a -j option, but not found in any input file

test.elf:     file format elf32-i386

Contents of section .rodata:
 8028 41424300                             ABC.            
test@test-fujitsu:~/kaihatsu/ctoasm$ 
```

## With optimization (-O2)

The compiled definition of `foo()` remains. The caller no longer calls it.
The compiler can compute the result in advance and substitute it at the call site.

```
test@test-fujitsu:~/kaihatsu/ctoasm$ objdump -d -Mintel test.elf
objdump -s -j .data test.elf
objdump -s -j .rodata test.elf

test.elf:     file format elf32-i386


Disassembly of section .text:

00008000 <foo>:
    8000:	8b 44 24 04          	mov    eax,DWORD PTR [esp+0x4]
    8004:	ba 58 59 00 00       	mov    edx,0x5958
    8009:	66 89 10             	mov    WORD PTR [eax],dx
    800c:	c3                   	ret    
    800d:	66 90                	xchg   ax,ax
    800f:	90                   	nop

00008010 <main>:
    8010:	b8 58 59 00 00       	mov    eax,0x5958
    8015:	66 a3 1c 80 00 00    	mov    ds:0x801c,ax
    801b:	c3                   	ret    

test.elf:     file format elf32-i386

objdump: section '.data' mentioned in a -j option, but not found in any input file

test.elf:     file format elf32-i386

Contents of section .rodata:
 801c 41424300                             ABC.            
test@test-fujitsu:~/kaihatsu/ctoasm$ 
```

# func(p)

Next, pass the string through a pointer variable.

ASCII reference
　`0x58`=X
　`0x59`=Y

## Without optimization (-O0)

The caller loads the string address through a register and still pushes that address onto the stack.

```
test@test-fujitsu:~/kaihatsu/ctoasm$ objdump -d -Mintel test.elf
objdump -s -j .data test.elf
objdump -s -j .rodata test.elf

test.elf:     file format elf32-i386


Disassembly of section .text:

00008000 <foo>:
    8000:	55                   	push   ebp
    8001:	89 e5                	mov    ebp,esp
    8003:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
    8006:	c6 00 58             	mov    BYTE PTR [eax],0x58
    8009:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
    800c:	83 c0 01             	add    eax,0x1
    800f:	c6 00 59             	mov    BYTE PTR [eax],0x59
    8012:	90                   	nop
    8013:	5d                   	pop    ebp
    8014:	c3                   	ret    

00008015 <main>:
    8015:	55                   	push   ebp
    8016:	89 e5                	mov    ebp,esp
    8018:	83 ec 10             	sub    esp,0x10
    801b:	c7 45 fc 30 80 00 00 	mov    DWORD PTR [ebp-0x4],0x8030
    8022:	ff 75 fc             	push   DWORD PTR [ebp-0x4]
    8025:	e8 d6 ff ff ff       	call   8000 <foo>
    802a:	83 c4 04             	add    esp,0x4
    802d:	90                   	nop
    802e:	c9                   	leave  
    802f:	c3                   	ret    

test.elf:     file format elf32-i386

objdump: section '.data' mentioned in a -j option, but not found in any input file

test.elf:     file format elf32-i386

Contents of section .rodata:
 8030 41424300                             ABC. 
```

## With optimization (-O2)

The compiler eliminates the function call.
```
test@test-fujitsu:~/kaihatsu/ctoasm$ objdump -d -Mintel test.elf
objdump -s -j .data test.elf
objdump -s -j .rodata test.elf

test.elf:     file format elf32-i386


Disassembly of section .text:

00008000 <foo>:
    8000:	8b 44 24 04          	mov    eax,DWORD PTR [esp+0x4]
    8004:	ba 58 59 00 00       	mov    edx,0x5958
    8009:	66 89 10             	mov    WORD PTR [eax],dx
    800c:	c3                   	ret    
    800d:	66 90                	xchg   ax,ax
    800f:	90                   	nop

00008010 <main>:
    8010:	b8 58 59 00 00       	mov    eax,0x5958
    8015:	66 a3 1c 80 00 00    	mov    ds:0x801c,ax
    801b:	c3                   	ret    

test.elf:     file format elf32-i386

objdump: section '.data' mentioned in a -j option, but not found in any input file

test.elf:     file format elf32-i386

Contents of section .rodata:
 801c 41424300                             ABC.            
test@test-fujitsu:~/kaihatsu/ctoasm$ 

```



