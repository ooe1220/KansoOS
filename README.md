# Introduction
KansoOS is an operating system for 32-bit x86.
The goal is to keep the source code small enough to read in full and learn how an OS works. Practical use is outside the project's scope.
A GUI is the long-term goal. The system currently runs in 32-bit mode and provides a DOS-like environment.
System calls use `int 80h`. Privilege separation is unimplemented, so user programs also run in ring 0.

The project includes ATA (hard disk) and ATAPI (optical disc) drivers. They have been tested in different environments.

- ATA  : Tested only in QEMU because the author has no physical ATA device.
- ATAPI: Tested in QEMU and on a physical Toshiba dynabook SS M10.

# Building
Run `./build.sh` to build the entire project.
The author uses a shell script because they find Makefiles difficult to maintain.

# Memory layout

```
0x7c00 Bootloader (the CD bootloader image is 2048 bytes and overlaps 0x8000, but uses less than 512 bytes, so the layout stays as shown)
0x8000 kernel.bin (to be relocated if it approaches the BIOS region)
0x600000 User program
0x610000 User program arguments
0x900000 Kernel stack (separation from the user stack is in progress)
0xAFF000 User stack
0xB00000 User framebuffer
```

# Environment

## Development environment

Current environment (the OS was reinstalled during development)
```
OS  :Linux Lite 8.2
CPU : Intel(R) Core(TM) i5-7200U CPU @ 2.50GHz
Compiler : gcc version 15.2.0 (Ubuntu 15.2.0-16ubuntu1)
Assembler : NASM version 3.01
```

Previous environment
```
OS : Ubuntu 22.04.5 LTS
CPU : Intel(R) Core(TM) i5-7200U CPU @ 2.50GHz
Compiler : gcc version 11.4.0 (Ubuntu 11.4.0-1ubuntu1~22.04.3)
Assembler : NASM version 2.15.05
```

## Runtime environment

```
Emulator : (current) QEMU emulator version 10.2.1 (Debian 1:10.2.1+ds-1ubuntu3.3)
           (previous) QEMU emulator version 6.2.0 (Debian 1:6.2+dfsg-2ubuntu6.31)
Physical hardware : Toshiba dynabook SS M10 (Intel(R) Pentium(R) M Processor 1.10GHz)
```

## Kanso BIOS

This is a minimal BIOS for booting KansoOS in QEMU.
Physical machines use their own, more complex BIOS.
　

1. Test the CPU for faults.
2. Initialize the keyboard.
3. Install interrupt handlers in the IVT.
4. Set VGA to 80*25 text mode.
5. Enable A20.
6. Load the bootloader from LBA 0 on the boot device into memory at 0x7C00 and execute jmp 0x0000:0x7C00.

## KansoOS

MBR : Load 64 KB of kernel.bin at 0x8000, then execute jmp 0x0000:0x8000.
switch32.asm (start of kernel.bin) : Enable A20, set VBE to 800*600*16bpp, switch to 32-bit mode, and call kernel_main.

# Kanso BIOS services

The BIOS implements only the services required to boot KansoOS.

## int10h

### AH=00H
Display one character.

### AH=0EH 
Set VGA text mode 3 (80*25).

### AX=4F00
Report whether VBE is supported (it is).

### AX=4F01 
Return a structure with display information such as the VRAM base address, width, and height.

### AX=4F02
Set VBE to 800*600*16bpp.

## int12h

Return the amount of conventional memory below 1 MB, in KB, in AX.

## int13h

An AH=0x02 implementation was removed because of the complexity of CHS calculations.

### AH=0x42

Currently supports ATA only.
ATAPI (optical drive support) is in development.

## int19h

Call `int13h` to load the bootloader at 0x7C00, then execute jmp 0x0000:0x7C00.

# Setting up the development environment

```bash
sudo apt install nasm
sudo apt install qemu-system-x86
sudo apt install -y gcc-multilib libc6-dev-i386


sudo apt install flatpak
flatpak remote-add --if-not-exists flathub https://flathub.org/repo/flathub.flatpakrepo
flatpak install flathub net._86box._86Box
flatpak install flathub net._86box._86Box.ROMs  # Install any packages that failed individually.
flatpak run net._86box._86Box # Verify that 86Box starts.
```



