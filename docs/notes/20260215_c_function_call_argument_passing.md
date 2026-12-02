# C

```
//gcc -m32 -O0 test.c -o test.out
//objdump -d -M intel test.out

#include <stdio.h>

int func(int a1,int b1,char c1,int d1)
{
    volatile int a2=a1;
    volatile int b2=b1;
    volatile char c2=c1;
    volatile int d2=d1;
    return 123;
}

int main() {
    return func(1,2,'a',4);
}
```

# Reading arguments in the callee
```
ebp saved EBP
ebp+4 return address
ebp+8 a1
ebp+12(c) b1
ebp+16(10) c1
ebp+20(14) d1
```

a1
`mov    eax,DWORD PTR [ebp+0x8]`

b1
`mov    eax,DWORD PTR [ebp+0xc]`

c1
`mov    eax,DWORD PTR [ebp+0x10]`

d1
`mov    eax,DWORD PTR [ebp+0x14]`

```
0000118d <func>:
    118d:	55                   	push   ebp
    118e:	89 e5                	mov    ebp,esp
    1190:	83 ec 14             	sub    esp,0x14
    1193:	e8 4a 00 00 00       	call   11e2 <__x86.get_pc_thunk.ax>
    1198:	05 44 2e 00 00       	add    eax,0x2e44
    119d:	8b 45 10             	mov    eax,DWORD PTR [ebp+0x10]
    11a0:	88 45 ec             	mov    BYTE PTR [ebp-0x14],al
    11a3:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
    11a6:	89 45 f4             	mov    DWORD PTR [ebp-0xc],eax
    11a9:	8b 45 0c             	mov    eax,DWORD PTR [ebp+0xc]
    11ac:	89 45 f8             	mov    DWORD PTR [ebp-0x8],eax
    11af:	0f b6 45 ec          	movzx  eax,BYTE PTR [ebp-0x14]
    11b3:	88 45 f3             	mov    BYTE PTR [ebp-0xd],al
    11b6:	8b 45 14             	mov    eax,DWORD PTR [ebp+0x14]
    11b9:	89 45 fc             	mov    DWORD PTR [ebp-0x4],eax
    11bc:	b8 7b 00 00 00       	mov    eax,0x7b
    11c1:	c9                   	leave  
    11c2:	c3                   	ret  
```

# Passing arguments
The caller pushes arguments from right to left.
The caller reclaims argument space with `add esp,0x10`.

```
000011c3 <main>:
    11c3:	55                   	push   ebp
    11c4:	89 e5                	mov    ebp,esp
    11c6:	e8 17 00 00 00       	call   11e2 <__x86.get_pc_thunk.ax>
    11cb:	05 11 2e 00 00       	add    eax,0x2e11
    11d0:	6a 04                	push   0x4
    11d2:	6a 61                	push   0x61
    11d4:	6a 02                	push   0x2
    11d6:	6a 01                	push   0x1
    11d8:	e8 b0 ff ff ff       	call   118d <func>
    11dd:	83 c4 10             	add    esp,0x10
    11e0:	c9                   	leave  
    11e1:	c3                   	ret     
```

