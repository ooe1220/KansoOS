During BIOS development, use the methods below to debug when printf() and INT 10h are unavailable.

# -serial stdio

## Checking whether execution reached an instruction
```
   mov dx, 0x3F8
   mov al, '-'
   out dx, al
```

# -monitor stdio

## Inspecting registers
Stop with `hlt` and run `(qemu)info registers`.

Use `xp /512bx 0x7c00` to check whether the data was loaded into memory.

xp /512bx 0x8000
xp /3000bx 0x8000

## QEMU font

The font comes from the QEMU source code.
`qemu-11.1.0/roms/openbios/libopenbios/font_8x16.c`
`/qemu-11.1.0/roms/openbios/include/libopenbiosc/fontdata.h`

Run the following command to generate the font binary.
```bash
gcc -c bios/font_8x16.c -o bios/font_8x16.o
objcopy -O binary bios/font_8x16.o bios/font_8x16.bin
```

