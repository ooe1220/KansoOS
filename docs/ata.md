
# Polling
 
## Status register

Port `0x1F7` provides access to the ATA Status register.

| Bit | Value | Name | Meaning |
| --- | ---- | ------- | ---------- |
| 7   | 0x80 | BSY | Device busy |
| 3   | 0x08 | DRQ | Data request (ready to transfer) |
| 0   | 0x01 | ERR | Error occurred |


## Waiting for the operation to complete

The device cannot accept commands or data while busy (BSY=1). Keep polling while bit 7 (BSY) is set.
```
while (inb(0x1F7) & 0x80);
```

`0x80` is `1000 0000` in binary.
```
    1XXX XXXX
AND 1000 0000
--------------
    1000 0000
```

## Waiting until the device is ready to transfer data


```
static int ata_wait_drq(void) {
    uint8_t s;
    while (1) {
        s = inb(0x1F7);
        if (s & 0x01) return -1; // ERR
        if (s & 0x08) return 0;  // DRQ
    }
}
```
