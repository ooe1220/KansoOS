
# What does ptr** point to?

```test.c
#include <stdio.h>

int main() {
    // Array of string pointers
    char *arr[] = {"Hello", "World", "C", "Lang", NULL};
    char **ptr = arr;

    // Retrieve and print each string.
    for (int i = 0; ptr[i] != NULL; i++) {
        printf("%p : ptr[%d] = \"%s\"\n", (void*)ptr[i], i, ptr[i]);

        // Print one character at a time.
        for (int j = 0; ptr[i][j] != '\0'; j++) {
            printf("%p :   ptr[%d][%d] = '%c'\n", 
                   (void*)&ptr[i][j], i, j, ptr[i][j]);
        }
        puts("");
    }

    return 0;
}
```

The following form is equivalent.
```test.c
#include <stdio.h>

int main() {
    // Array of string pointers
    char *arr[] = {"Hello", "World", "C", "Lang", NULL};
    char **ptr = arr;  // Pointer used to walk the array.

    // Print strings while advancing to the end of the array.
    for (int i = 0; *ptr != NULL; ptr++, i++) {
        printf("%p : ptr[%d] = \"%s\"\n", (void*)*ptr, i, *ptr);

        // Use another pointer to walk the characters of the string.
        char *s = *ptr;
        for (int j = 0; *s != '\0'; s++, j++) {
            printf("%p :   ptr[%d][%d] = '%c'\n", 
                   (void*)s, i, j, *s);
        }
        puts("");
    }

    return 0;
}
```


```
test@test-fujitsu:~/kaihatsu/ctest$ gcc -m32 -O0 -g test.c -o test
test@test-fujitsu:~/kaihatsu/ctest$ ./test
0x5de7a008 : ptr[0] = "Hello"
0x5de7a008 :   ptr[0][0] = 'H'
0x5de7a009 :   ptr[0][1] = 'e'
0x5de7a00a :   ptr[0][2] = 'l'
0x5de7a00b :   ptr[0][3] = 'l'
0x5de7a00c :   ptr[0][4] = 'o'

0x5de7a00e : ptr[1] = "World"
0x5de7a00e :   ptr[1][0] = 'W'
0x5de7a00f :   ptr[1][1] = 'o'
0x5de7a010 :   ptr[1][2] = 'r'
0x5de7a011 :   ptr[1][3] = 'l'
0x5de7a012 :   ptr[1][4] = 'd'

0x5de7a014 : ptr[2] = "C"
0x5de7a014 :   ptr[2][0] = 'C'

0x5de7a016 : ptr[3] = "Lang"
0x5de7a016 :   ptr[3][0] = 'L'
0x5de7a017 :   ptr[3][1] = 'a'
0x5de7a018 :   ptr[3][2] = 'n'
0x5de7a019 :   ptr[3][3] = 'g'

test@test-fujitsu:~/kaihatsu/ctest$ 
```

ptr[0] and &ptr[0][0] refer to the same address, but the types of ptr[0] and ptr[0][0] differ.

ptr[0] : char* (pointer)
Meaning: address of the first character of the string

ptr[0][0] : char (value)
Meaning: first character of the string

# How assembly handles the pointers

```bash
gcc -m32 -ffreestanding -fno-pic -fno-pie -c test.c -o test.o
objdump -d -M intel test.o
objdump -s -j .rodata test.o
```

```test.c
#include <stdint.h>
#include <stddef.h>

int main() {
    // Array of string pointers
    volatile char *arr[] = {"Hello", "World", "C", "Lang", NULL};
    volatile char **ptr = arr;

    // Read ptr[0] (char*).
    volatile char *p0 = ptr[0];

    // Read ptr[0][0] (char).
    volatile char c0 = ptr[0][0];

    // Read ptr[0][1] (char).
    volatile char c1 = ptr[0][1];

    return 0;
}
```

The author added the annotations.
```
test@test-fujitsu:~/kaihatsu/ctest$ objdump -d -M intel test.o

test.o:     file format elf32-i386


Disassembly of section .text:

00000000 <main>:
   0:	55                   	push   ebp
   1:	89 e5                	mov    ebp,esp
   3:	83 ec 20             	sub    esp,0x20
   
  ; char *arr[] = {"Hello", "World", "C", "Lang", NULL};
  ; Store the starting offsets of the strings on the stack.
  ; In a 32-bit environment each pointer occupies four bytes.
   6:	c7 45 e4 00 00 00 00 	mov    DWORD PTR [ebp-0x1c],0x0 ; Start offset of "Hello"
   d:	c7 45 e8 06 00 00 00 	mov    DWORD PTR [ebp-0x18],0x6 ; Start offset of "World" (unused)
  14:	c7 45 ec 0c 00 00 00 	mov    DWORD PTR [ebp-0x14],0xc ; Start offset of "C" (unused)
  1b:	c7 45 f0 0e 00 00 00 	mov    DWORD PTR [ebp-0x10],0xe ; Start offset of "Lang" (unused)
  22:	c7 45 f4 00 00 00 00 	mov    DWORD PTR [ebp-0xc],0x0  ; NULL pointer (unused)
  
  29:	8d 45 e4             	lea    eax,[ebp-0x1c]           ; Load the address of the "Hello" pointer slot into EAX.

  ; Save ptr[0] in p0.
  2c:	89 45 fc             	mov    DWORD PTR [ebp-0x4],eax  ; Start of the string pointer array
  2f:	8b 45 fc             	mov    eax,DWORD PTR [ebp-0x4]  ; Load [ebp-0x4] (the value of ptr) into EAX.
  32:	8b 00                	mov    eax,DWORD PTR [eax]      ; eax = ptr[0]
  34:	89 45 f8             	mov    DWORD PTR [ebp-0x8],eax  ; Save in p0.
  
  ; Save ptr[0][0] in c0.
  37:	8b 45 fc             	mov    eax,DWORD PTR [ebp-0x4]
  3a:	8b 00                	mov    eax,DWORD PTR [eax]      ; eax = ptr[0], the address of "Hello".
  3c:	0f b6 00             	movzx  eax,BYTE PTR [eax]       ; eax = ptr[0][0]. Zero-extend the character 'H' to EAX.
  3f:	88 45 e3             	mov    BYTE PTR [ebp-0x1d],al   ; c0 = 'H'
  
  ; Save ptr[0][1] in c1.
  42:	8b 45 fc             	mov    eax,DWORD PTR [ebp-0x4]
  45:	8b 00                	mov    eax,DWORD PTR [eax]
  47:	83 c0 01             	add    eax,0x1                  ; Advance to the next character in the string.
  4a:	0f b6 00             	movzx  eax,BYTE PTR [eax]
  4d:	88 45 e2             	mov    BYTE PTR [ebp-0x1e],al
  
  50:	b8 00 00 00 00       	mov    eax,0x0 ; return 0;
  55:	c9                   	leave  
  56:	c3                   	ret    
test@test-fujitsu:~/kaihatsu/ctest$ objdump -s -j .rodata test.o

test.o:     file format elf32-i386

Contents of section .rodata:
 0000 48656c6c 6f00576f 726c6400 43004c61  Hello.World.C.La
 0010 6e6700                               ng.             
test@test-fujitsu:~/kaihatsu/ctest$ 
```

Absolute addresses have yet to be assigned, so the addresses shown are offsets.

