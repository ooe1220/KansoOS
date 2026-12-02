
# Run QEMU

fat16
```
qemu-system-i386 -hda build/fat16.img  -monitor stdio

# Adjust these values as the OS grows
qemu-system-i386   -bios build/KansoFW​.bin   -drive file=build/fat16.img,format=raw,if=ide,index=0   -serial stdio   -machine isapc   -vga std
```

iso
```
qemu-system-i386 -m 64M  -enable-kvm -cpu qemu32,+pse -device ide-cd,bus=ide.0,unit=0 -cdrom build/os.iso -boot d -serial stdio
qemu-system-i386 -m 64M  -enable-kvm -cpu qemu32,+pse -device ide-cd,bus=ide.0,unit=0 -cdrom build/os.iso -boot d -monitor stdio
```

qemu-system-i386 -m 64M   -machine isapc  -cpu qemu32,+pse  -bios build/KansoFW​.bin    -cdrom build/os.iso   -boot d   -serial stdio
qemu-system-i386 -m 64M   -machine isapc  -cpu qemu32,+pse  -bios build/KansoFW​.bin    -cdrom build/os.iso   -boot d   -monitor stdio
 xp /64xb 0x7c00 


# Write the optical disc

The CD bootloader hard-codes the LBA of `kernel.bin`.
If the ISO suddenly stops booting, check that LBA.

# DVD

```bash
  sudo dvd+rw-format -blank=fast /dev/sr0
  sudo growisofs -dvd-compat -Z /dev/sr0=build/os.iso 
```

sudo growisofs -dvd-compat -Z /dev/sr0=build/os.iso
 
# CD

```bash
  sudo umount /dev/sr0
  sudo wodim -v dev=/dev/sr0 blank=fast
  sudo wodim -v -sao speed=4 dev=/dev/sr0 build/os.iso
```

# Boot from USB
The kernel cannot open files on USB because it has no USB driver.

Use PLOP BOOT MANAGER if the physical machine cannot boot from USB.
https://www.plop.at/en/bootmanager/download.html

```bash
lsblk # Identify sdX.

sudo dd if=build/fat16.img of=/dev/sdb bs=1M count=16 conv=notrunc status=progress

# Verify that the image was written to the USB device.
sudo qemu-system-x86_64 \
  -drive file=/dev/sdb,format=raw \
  -m 2048 \
  -enable-kvm
```

# Restore a file to its state in the previous commit.
```
git restore .
```