# KansoOS boot sequence
Power on → BIOS → boot/mbr.asm → boot/vbr.asm → kernel/switch32.asm → kernel/kernel.c
kernel.c calls the remaining functions.


# Program layout on the hard disk
| Source file | Binary | Sector | Track | Load address |
|----------|----------|------------|----------|------------------|
| boot/mbr.asm | mbr.bin | 0 | 0 | 0x7C00 |
| boot/vbr.asm | vbr.bin | 63 | 1 | 0x7C00 |
| kernel/* | kernel.bin | 112 | 2 | 0x8000 |

* Sector size: 512 bytes
* Sectors 64–111: unused
* Sector 112 onward: kernel region

# MBR（Master Boot Record）

## Overview
The MBR is the first program the BIOS invokes.

## Responsibilities
- Run first after the BIOS hands off control.
- Store the partition table, which holds up to four partition entries.
- Load the VBR from the hard disk into memory.
- Transfer control to the VBR with a `jmp` instruction.

## KansoOS implementation
1. **Load address**
   - The BIOS loads the MBR into memory at `0x7C00`.
   
2. **Loading the VBR**
   - The VBR must load at `0x7C00`, the same address as the MBR.
   - The MBR first copies itself to `0x0600`.
   - It then transfers control to `0x0600`.
   - Finally, it loads the VBR at `0x7C00` and transfers control to it.

---

# VBR（Volume Boot Record）

## Overview
The VBR is a program stored in the first sector of the partition.

## Layout
1. **Jump instruction** (required)
   - Place the `jmp start` instruction in the first three bytes.
   - This skips the BPB and branches to executable code.
   - Without it, the CPU would interpret the BPB as machine code.

2. **BPB（BIOS Parameter Block）**
   - Contains basic filesystem information.
   - Main fields include
     - Sector size
     - Cluster size
     - FAT information
     - Reserved sector count
     - Other filesystem parameters

3. **Executable code**
   - Loads and runs kernel.bin.

## Load address
- The MBR loads the VBR into memory at `0x7C00`.
- The MBR and VBR therefore execute at the same address.
