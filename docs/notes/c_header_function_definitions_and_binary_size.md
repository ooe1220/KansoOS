20260124

# Purpose
To reduce the number of source files in the custom OS, the author defined some functions directly in .h files as `static` functions.

The resulting binaries seemed unusually large. Disassembly showed that the compiler emitted copies of the function in the calling translation units.
The experiment checks three cases.

1. Include `lib.h`, which defines `libfunc`, in `test.c` and check for `libfunc` in `test.o`. The symbol is present.
2. Include `lib.h` in both `test1.c` and `test2.c`, then link their object files. The combined object contains two copies of `libfunc`.
3. Define the function in `lib.c` and declare it in `lib.h`. A function called from another translation unit cannot have internal linkage. The definition of `libfunc` is absent from `test.o`.

# Experiment
The function is emitted in each calling translation unit because `static` gives it internal linkage.
A definition used from another .c file needs external linkage.
For a separate private definition in each translation unit, define the function as `static` in the header.

Header definitions can reduce the number of source files at the cost of a larger binary. The preferred organization depends on the case.

# Define the function in lib.h

```lib.h
static int libfunc(int x) {
    return x + 1;
}
```

# Check that test.o contains libfunc

```test.c
#include "lib.h"

int main(void) {
    return libfunc(3);
}
```

```bash
test@test-fujitsu:~/kaihatsu/ctoasm$ gcc -m32 -ffreestanding -nostdlib -fno-pic -fno-pie -O0 -g test.c -o test.o
/usr/bin/ld: warning: cannot find entry symbol _start; defaulting to 0000000000001000
test@test-fujitsu:~/kaihatsu/ctoasm$ objdump -d -M intel test.o

test.o:     file format elf32-i386


Disassembly of section .text:

00001000 <libfunc>:
    1000:	55                   	push   ebp
    1001:	89 e5                	mov    ebp,esp
    1003:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
    1006:	83 c0 01             	add    eax,0x1
    1009:	5d                   	pop    ebp
    100a:	c3                   	ret    

0000100b <main>:
    100b:	55                   	push   ebp
    100c:	89 e5                	mov    ebp,esp
    100e:	6a 03                	push   0x3
    1010:	e8 eb ff ff ff       	call   1000 <libfunc>
    1015:	83 c4 04             	add    esp,0x4
    1018:	c9                   	leave  
    1019:	c3                   	ret    
test@test-fujitsu:~/kaihatsu/ctoasm$ 
```

# Check whether two copies of libfunc are emitted

```test1.c
#include "lib.h"

int main(void) {
    return libfunc(10);
}
```

```test2.c
#include "lib.h"

int test2(void) {
    return libfunc(20);
}
```

```bash
test@test-fujitsu:~/kaihatsu/ctoasm$ gcc -m32 -ffreestanding -nostdlib -fno-pic -fno-pie -O0 -g -c test1.c -o test1.o
gcc -m32 -ffreestanding -nostdlib -fno-pic -fno-pie -O0 -g -c test2.c -o test2.o 
objdump -d -M intel test1.o
objdump -d -M intel test2.o

test1.o:     file format elf32-i386


Disassembly of section .text:

00000000 <libfunc>:
   0:	55                   	push   ebp
   1:	89 e5                	mov    ebp,esp
   3:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
   6:	83 c0 01             	add    eax,0x1
   9:	5d                   	pop    ebp
   a:	c3                   	ret    

0000000b <main>:
   b:	55                   	push   ebp
   c:	89 e5                	mov    ebp,esp
   e:	6a 0a                	push   0xa
  10:	e8 eb ff ff ff       	call   0 <libfunc>
  15:	83 c4 04             	add    esp,0x4
  18:	c9                   	leave  
  19:	c3                   	ret    

test2.o:     file format elf32-i386


Disassembly of section .text:

00000000 <libfunc>:
   0:	55                   	push   ebp
   1:	89 e5                	mov    ebp,esp
   3:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
   6:	83 c0 01             	add    eax,0x1
   9:	5d                   	pop    ebp
   a:	c3                   	ret    

0000000b <test2>:
   b:	55                   	push   ebp
   c:	89 e5                	mov    ebp,esp
   e:	6a 14                	push   0x14
  10:	e8 eb ff ff ff       	call   0 <libfunc>
  15:	83 c4 04             	add    esp,0x4
  18:	c9                   	leave  
  19:	c3                   	ret    
test@test-fujitsu:~/kaihatsu/ctoasm$ 
```

Link the two objects into a single object file.
```
test@test-fujitsu:~/kaihatsu/ctoasm$ ld -m elf_i386 -r test1.o test2.o -o combined.o
test@test-fujitsu:~/kaihatsu/ctoasm$ objdump -d -M intel combined.o

combined.o:     file format elf32-i386


Disassembly of section .text:

00000000 <libfunc>:
   0:	55                   	push   ebp
   1:	89 e5                	mov    ebp,esp
   3:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
   6:	83 c0 01             	add    eax,0x1
   9:	5d                   	pop    ebp
   a:	c3                   	ret    

0000000b <main>:
   b:	55                   	push   ebp
   c:	89 e5                	mov    ebp,esp
   e:	6a 0a                	push   0xa
  10:	e8 eb ff ff ff       	call   0 <libfunc>
  15:	83 c4 04             	add    esp,0x4
  18:	c9                   	leave  
  19:	c3                   	ret    

0000001a <libfunc>:
  1a:	55                   	push   ebp
  1b:	89 e5                	mov    ebp,esp
  1d:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
  20:	83 c0 01             	add    eax,0x1
  23:	5d                   	pop    ebp
  24:	c3                   	ret    

00000025 <test2>:
  25:	55                   	push   ebp
  26:	89 e5                	mov    ebp,esp
  28:	6a 14                	push   0x14
  2a:	e8 eb ff ff ff       	call   1a <libfunc>
  2f:	83 c4 04             	add    esp,0x4
  32:	c9                   	leave  
  33:	c3                   	ret    
test@test-fujitsu:~/kaihatsu/ctoasm$ 
```


# Define the function in lib.c and declare it in lib.h

```test.c
#include "lib.h"

int main(void) {
    return libfunc(10);
}
```

```lib.c
#include "lib.h"

int libfunc(int x) {
    return x + 1;
}
```

```lib.h
#ifndef LIB_H
#define LIB_H

int libfunc(int x);

#endif
```

```bash
test@test-fujitsu:~/kaihatsu/ctoasm$ gcc -m32 -ffreestanding -nostdlib -fno-pic -fno-pie -O0 -g -c test.c -o test.o
test@test-fujitsu:~/kaihatsu/ctoasm$ gcc -m32 -ffreestanding -nostdlib -fno-pic -fno-pie -O0 -g lib.c -o lib.o
/usr/bin/ld: warning: cannot find entry symbol _start; defaulting to 0000000000001000
test@test-fujitsu:~/kaihatsu/ctoasm$ objdump -d -M intel test.o

test.o:     file format elf32-i386


Disassembly of section .text:

00000000 <main>:
   0:	8d 4c 24 04          	lea    ecx,[esp+0x4]
   4:	83 e4 f0             	and    esp,0xfffffff0
   7:	ff 71 fc             	push   DWORD PTR [ecx-0x4]
   a:	55                   	push   ebp
   b:	89 e5                	mov    ebp,esp
   d:	51                   	push   ecx
   e:	83 ec 04             	sub    esp,0x4
  11:	83 ec 0c             	sub    esp,0xc
  14:	6a 0a                	push   0xa
  16:	e8 fc ff ff ff       	call   17 <main+0x17>
  1b:	83 c4 10             	add    esp,0x10
  1e:	8b 4d fc             	mov    ecx,DWORD PTR [ebp-0x4]
  21:	c9                   	leave  
  22:	8d 61 fc             	lea    esp,[ecx-0x4]
  25:	c3                   	ret    
test@test-fujitsu:~/kaihatsu/ctoasm$ objdump -d -M intel lib.o

lib.o:     file format elf32-i386


Disassembly of section .text:

00001000 <libfunc>:
    1000:	55                   	push   ebp
    1001:	89 e5                	mov    ebp,esp
    1003:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
    1006:	83 c0 01             	add    eax,0x1
    1009:	5d                   	pop    ebp
    100a:	c3                   	ret    
test@test-fujitsu:~/kaihatsu/ctoasm$ 
```

