
# Purpose

I am developing my own operating system.
When booting on physical hardware, I want to reconfigure the chips and memory on the board after the machine's BIOS has run.
This document investigates the chipsets and other hardware in the author's computer.

Target model: dynabook M10 11L/2

# Identifying the motherboard chips from Linux

```
sudo sh -c "cd \"$PWD\" && lspci -nn > pci_nn.txt 2>/dev/null"
sudo sh -c "cd \"$PWD\" && cat /proc/iomem > iomem.txt"
sudo sh -c "cd \"$PWD\" && lspci -nn 2>/dev/null | grep -iE 'host bridge|isa bridge|lpc|vga' > pci_bridge.txt"
sudo sh -c "cd \"$PWD\" && cat /proc/cpuinfo > cpuinfo.txt"
sudo sh -c "cd \"$PWD\" && ( [ -d /sys/firmware/memmap ] && find /sys/firmware/memmap -type f -exec sh -c 'echo == {}; cat {}' \; > e820.txt || dmesg | grep -iE 'e820|BIOS-e820' > e820.txt )"
```

# Northbridge

https://www.intel.com/content/dam/doc/datasheet/852gm-852gmv-chipset-graphics-memory-controller-hub-datasheet.pdf

```pci_bridge.txt
00:00.0 Host bridge [0600]: Intel Corporation 82852/82855 GM/GME/PM/GMV Processor to I/O Controller [8086:3580] (rev 02)
00:02.0 VGA compatible controller [0300]: Intel Corporation 82852/855GM Integrated Graphics Device [8086:3582] (rev 02)
```

# Southbridge

https://www.intel.cn/content/dam/doc/datasheet/82801dbm-i-o-controller-hub-4-mobile-datasheet.pdf
https://www.intel.cn/content/dam/doc/specification-update/82801dbm-io-controller-hub-4-mobile-specification-update.pdf

```pci_bridge.txt
00:1f.0 ISA bridge [0601]: Intel Corporation 82801DBM (ICH4-M) LPC Interface Bridge [8086:24cc] (rev 03)
```

# CPU datasheet
https://www.intel.com/content/www/us/en/content-details/841542/intel-pentium-m-processor-datasheet.html
https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html

Evidence
```cpuinfo.txt
model name	: Intel(R) Pentium(R) M processor 1.10GHz
```

