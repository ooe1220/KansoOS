# Purpose

Compiling C to 32-bit x86 assembly on Linux often produces a function called `__x86.get_pc_thunk`.
```
0000118d <main>:
    118d:	55                   	push   ebp
    118e:	89 e5                	mov    ebp,esp
    1190:	e8 10 00 00 00       	call   11a5 <__x86.get_pc_thunk.ax>
    1195:	05 47 2e 00 00       	add    eax,0x2e47
    119a:	8b 80 2c 00 00 00    	mov    eax,DWORD PTR [eax+0x2c]
    11a0:	83 c0 03             	add    eax,0x3
    11a3:	5d                   	pop    ebp
    11a4:	c3                   	ret    
```

```test.c
//gcc -m32 -O0 test.c -o test.out
//objdump -d -M intel test.out
//readelf -S test.out

int global_var = 5;

int main(void)
{
    return global_var + 3;
}
```

# What `__x86.get_pc_thunk` does

The `x86` instruction set has no `mov eax, eip` instruction.
The compiler calls `__x86.get_pc_thunk` to obtain a code address from the instruction pointer.

A `call` pushes the address of the following instruction and jumps to the specified target.
Conceptually, `call target` pushes the return address and jumps to target.

`__x86.get_pc_thunk` loads that return address from the stack into EAX.
```
000011a5 <__x86.get_pc_thunk.ax>:
    11a5:	8b 04 24             	mov    eax,DWORD PTR [esp]
    11a8:	c3                   	ret    
```

# How main uses the thunk

The code uses the global variable `global_var`. It locates the variable using an offset from the Global Offset Table (GOT).

The GOT address is shown below.
```
 [Nr] Name              Type            Addr     Off    Size   ES Flg Lk Inf Al
 [22] .got              PROGBITS        00003fdc 002fdc 000024 04  WA  0   0  4
```

In main, the call to `__x86.get_pc_thunk.ax` obtains `1195`.
```
    1190:	e8 10 00 00 00       	call   11a5 <__x86.get_pc_thunk.ax>
    1195:	05 47 2e 00 00       	add    eax,0x2e47
    119a:	8b 80 2c 00 00 00    	mov    eax,DWORD PTR [eax+0x2c]
```

Adding the displacement as shown below yields the GOT address.
```
 0x1195
+0x2e47
--------
 0x3fdc
```

# GOT-relative access

```
test@test-fujitsu:~/kaihatsu/ctest$ readelf -S test.out | grep got
  [13] .plt.got          PROGBITS        00001050 001050 000008 08  AX  0   0  8
  [22] .got              PROGBITS        00003fdc 002fdc 000024 04  WA  0   0  4                            ....      
```

```
test@test-fujitsu:~/kaihatsu/ctest$ objdump -s -j .got test.out

test.out:     file format elf32-i386

Contents of section .got:
 3fdc e43e0000 00000000 00000000 46100000  .>..........F...
 3fec 00000000 00000000 00000000 8d110000  ................
 3ffc 00000000                             ....            
test@test-fujitsu:~/kaihatsu/ctest$ 
```

`mov eax,DWORD PTR [eax+0x2c]` uses the GOT address as its base,
then loads global_var directly from the calculated address.
Adding `0x2c` to the GOT base `0x3fdc` yields the address of `global_var`.

3fdc + 0x2c = 4008

The bytes at that address match the initializer in `int global_var = 5;`.
```
test@test-fujitsu:~/kaihatsu/ctest$ objdump -s --start-address=0x4000 --stop-address=0x4020 test.out

test.out:     file format elf32-i386

Contents of section .data:
 4000 00000000 04400000 05000000           .....@......
```

# Thunks for other registers

This example uses a thunk for `EAX`. The compiler also generates variants for other destination registers.

```
00001090 <__x86.get_pc_thunk.bx>:
    1090:	8b 1c 24             	mov    ebx,DWORD PTR [esp]
    1093:	c3                   	ret 
```

```
00001189 <__x86.get_pc_thunk.dx>:
    1189:	8b 14 24             	mov    edx,DWORD PTR [esp]
    118c:	c3                   	ret  
```

