20260124
# Review of main's arguments

argc counts the entries in argv, including argv[0], so it is one greater than the number of arguments supplied on the command line. argv[] holds the argument strings.

```test.c
#include <stdio.h>

int main(int argc, char *argv[])
{
    int i;

    printf("argc = %d\n", argc);

    for (i = 0; i < argc; i++) {
        printf("argv[%d] = \"%s\"\n", i, argv[i]);
    }

    return 0;
}
```

```bash
test@test-fujitsu:~/kaihatsu/ctoasm$ gcc test.c -o test
test@test-fujitsu:~/kaihatsu/ctoasm$ ./test aaa bbb 123
argc = 4
argv[0] = "./test"
argv[1] = "aaa"
argv[2] = "bbb"
argv[3] = "123"
```

# Disassembly

Omit the standard library to simplify the machine code.

```test.c
int main(int argc, char **argv)
{
    volatile char *sink; // Store the value here so the access to argv[i] is visible in the machine code. The result is unused.

    for (int i = 0; i < argc; i++) {
        char *p = argv[i];

        while (*p != 0) {
            sink = p;
            p++;
        }
    }
    return 0;
}

```

```
test@test-fujitsu:~/kaihatsu/ctoasm$ gcc -m32 -ffreestanding -nostdlib -fno-pic -fno-pie -O0 -g test.c -o test
/usr/bin/ld: warning: cannot find entry symbol _start; defaulting to 0000000000001000
test@test-fujitsu:~/kaihatsu/ctoasm$ objdump -d -M intel test

test:     file format elf32-i386


Disassembly of section .text:

00001000 <main>:
    1000:	55                   	push   ebp
    1001:	89 e5                	mov    ebp,esp
    1003:	83 ec 10             	sub    esp,0x10
    1006:	c7 45 fc 00 00 00 00 	mov    DWORD PTR [ebp-0x4],0x0
    100d:	eb 2e                	jmp    103d <main+0x3d>
    100f:	8b 45 fc             	mov    eax,DWORD PTR [ebp-0x4]
    1012:	8d 14 85 00 00 00 00 	lea    edx,[eax*4+0x0]
    1019:	8b 45 0c             	mov    eax,DWORD PTR [ebp+0xc]
    101c:	01 d0                	add    eax,edx
    101e:	8b 00                	mov    eax,DWORD PTR [eax]
    1020:	89 45 f8             	mov    DWORD PTR [ebp-0x8],eax
    1023:	eb 0a                	jmp    102f <main+0x2f>
    1025:	8b 45 f8             	mov    eax,DWORD PTR [ebp-0x8]
    1028:	89 45 f4             	mov    DWORD PTR [ebp-0xc],eax
    102b:	83 45 f8 01          	add    DWORD PTR [ebp-0x8],0x1
    102f:	8b 45 f8             	mov    eax,DWORD PTR [ebp-0x8]
    1032:	0f b6 00             	movzx  eax,BYTE PTR [eax]
    1035:	84 c0                	test   al,al
    1037:	75 ec                	jne    1025 <main+0x25>
    1039:	83 45 fc 01          	add    DWORD PTR [ebp-0x4],0x1
    103d:	8b 45 fc             	mov    eax,DWORD PTR [ebp-0x4]
    1040:	3b 45 08             	cmp    eax,DWORD PTR [ebp+0x8]
    1043:	7c ca                	jl     100f <main+0xf>
    1045:	b8 00 00 00 00       	mov    eax,0x0
    104a:	c9                   	leave  
    104b:	c3                   	ret    
test@test-fujitsu:~/kaihatsu/ctoasm$ 

```

# Analysis of the generated machine code

Reserve 16 bytes (0x10) for local variables.
```
    1000:	55                   	push   ebp
    1001:	89 e5                	mov    ebp,esp
    1003:	83 ec 10             	sub    esp,0x10
```

Initialize the local variable `i` to zero and jump to the for loop condition.
```
    1006:	c7 45 fc 00 00 00 00 	mov    DWORD PTR [ebp-0x4],0x0 ; i=0
    100d:	eb 2e                	jmp    103d <main+0x3d>        ; Jump to the for loop condition.
```

p = argv[i];
Pointers occupy four bytes on a 32-bit system. On a 64-bit system, the index expression would use i*8.
```
    100f:	8b 45 fc             	mov    eax,DWORD PTR [ebp-0x4]     ; eax = i
    1012:	8d 14 85 00 00 00 00 	lea    edx,[eax*4+0x0]             ; edx = i*4
    1019:	8b 45 0c             	mov    eax,DWORD PTR [ebp+0xc]     ; eax = argv
    101c:	01 d0                	add    eax,edx                     ; eax = &argv[i] (base of argv plus i*4)
    101e:	8b 00                	mov    eax,DWORD PTR [eax]         ; eax = argv[i]
    1020:	89 45 f8             	mov    DWORD PTR [ebp-0x8],eax
```    
    
Jump to the `while (*p != 0)` condition.
```
    1023:	eb 0a                	jmp    102f <main+0x2f> ; Jump to the while loop condition.
```

sink = p;p++; 
```
    1025:	8b 45 f8             	mov    eax,DWORD PTR [ebp-0x8]      ; eax = p
    1028:	89 45 f4             	mov    DWORD PTR [ebp-0xc],eax      ; sink = p
    102b:	83 45 f8 01          	add    DWORD PTR [ebp-0x8],0x1      ; p++
```

Condition test: while (*p != 0)
``` 
    102f:	8b 45 f8             	mov    eax,DWORD PTR [ebp-0x8]      ; eax = p
    1032:	0f b6 00             	movzx  eax,BYTE PTR [eax]           ; eax = *p
    1035:	84 c0                	test   al,al
    1037:	75 ec                	jne    1025 <main+0x25>
```

i++
```
    1039:	83 45 fc 01          	add    DWORD PTR [ebp-0x4],0x1
```

Condition test: i < argc
```
    103d:	8b 45 fc             	mov    eax,DWORD PTR [ebp-0x4]      ; eax = i
    1040:	3b 45 08             	cmp    eax,DWORD PTR [ebp+0x8]      ; i < argc
    1043:	7c ca                	jl     100f <main+0xf>
```
    
return 0;
```
    1045:	b8 00 00 00 00       	mov    eax,0x0
    104a:	c9                   	leave  
    104b:	c3                   	ret    
```

# Stack layout

```
Higher addresses
────────────
ebp+0x0c  argv
ebp+0x08  argc
ebp+0x04  Return address
ebp+0x00  Saved EBP
────────────
ebp-0x04  i
ebp-0x08  p
ebp-0x0c  sink
────────────
Lower addresses
```

