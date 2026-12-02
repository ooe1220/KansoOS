
This experiment demonstrates paging.
GRUB handles entry into 32-bit mode so the experiment can focus on paging.

# Commands

```
mkdir tmp

nasm -f elf32 start.asm -o tmp/start.o
gcc -m32 -ffreestanding -nostdlib -c kernel.c -o tmp/kernel.o
ld -m elf_i386 -T link.ld -o tmp/kernel.bin tmp/start.o tmp/kernel.o

grub-file --is-x86-multiboot tmp/kernel.bin

mkdir -p iso/boot/grub
cp tmp/kernel.bin iso/boot/kernel.bin
cp grub.cfg iso/boot/grub/grub.cfg
grub-mkrescue -o tmp/myos.iso iso

qemu-system-i386 -cdrom tmp/myos.iso
```

# CPU translation from virtual to physical addresses


Virtual address (32 bits)
 = [upper 10 bits][middle 10 bits][lower 12 bits]
 
 Bit range	Use
31–22 (10 bits)	Index into page_dir
21–12 (10 bits)	Index into page_table
11–0 (12 bits)	Offset within the page

The low 12 bits address 4096 bytes (4 KB), the size of one page.

page_dir[1024] ← One active page directory per CPU
  Contains 1024 entries.
    Each entry identifies the page table to use.
  CR3 holds the physical address of this array.
    Indices 0–1023 cover the 4 GB virtual address space (4 MB per entry).


page_dir[0]   = (uint32_t)page_table_0 | 3;
page_dir[768] = (uint32_t)page_table_c0 | 3;





Translation sequence

The program accesses 0xC00B8000.

1. Read CR3, which holds the physical address of page_dir.

2. Find the page table in page_dir.
page_dir[768] → physical address of page_table_c0

3. Look up the physical page in the page table.
Read page_table_c0[0] → physical address 0x00000000.

4. Add the offset.
0x00000000 + 0xB8000 = 0x000B8000

5. Result
Virtual address 0xC00B8000 → physical address 0x000B8000



0xC00B8000
=1100000000 | 0000000000 | 1011100000000000  (split into 10-bit, 10-bit, and 12-bit fields)

Field	Binary	Decimal	Hexadecimal
page_dir index	1100000000	768​	0x300
page_table_c0 index	0000000000	0​	0x000
Offset within the page	1011100000000000	—	0xB8000​

Field	Value	CPU use
Upper 10 bits	768	Select entry 768 in page_dir.
Middle 10 bits	0	Select entry 0 in page_table.
Lower 12 bits	0xB8000	Select byte 0xB8000 within the page.


1. CR3 → base address of page_dir
2. Read page_dir[768] → address of page_table_c0
3. Read page_table_c0[0] → physical address


