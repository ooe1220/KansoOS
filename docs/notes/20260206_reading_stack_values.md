
# Purpose
To rebuild the stack during OS development, inspect the values already on it using ESP as the base address.

# Test code

Execution stops at `int3`, so the memory contents can be inspected in GDB.

```bash
gcc -m32 -g test.c -o test
gdb ./test
run
```

```test.c
#include <stdio.h>

int main() {

    asm volatile(
        "push $0x12345678\n"
        "push $0x99AABBCC\n"
        "push $0xDDEEFF12\n"
    );

    asm volatile("int3");   // Stop in GDB.

    return 0;
}
```

# Stack

```
(gdb) x/wx $esp
0xffffd1dc:	0xddeeff12
(gdb) x/wx $esp+4
0xffffd1e0:	0x99aabbcc
(gdb) x/wx $esp+8
0xffffd1e4:	0x12345678
```

The stack looks as shown below. `ESP` points to the most recently pushed value.
push A
push B
push C

ESP → C
ESP+4 → B
ESP+8 → A

# Which byte of a value does ESP point to?

`0xddeeff12` occupies four bytes from `ESP` through `ESP+3`.
ESP points to the byte at the lowest address.
In the written hexadecimal value, this is the final byte, `12`.

```bash
(gdb) x/bx $esp
0xffffd1dc:	0x12
(gdb) x/bx $esp+1
0xffffd1dd:	0xff
(gdb) x/bx $esp+2
0xffffd1de:	0xee
(gdb) x/bx $esp+3
0xffffd1df:	0xdd
```

The diagram shows the byte layout.
```
Low address
┌────────┐ ← ESP
│   C    │
├────────┤ ← ESP+4
│   B    │
├────────┤ ← ESP+8
│   A    │
└────────┘
High address
```

