
# PIC initialization

This chapter describes initialization of the Intel 8259A programmable interrupt controller (PIC).
KansoOS uses the following initialization code.

```c
void pic_init(void) {
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    outb(0x21, 0x20);
    outb(0xA1, 0x28);
    outb(0x21, 0x04);
    outb(0xA1, 0x02);
    outb(0x21, 0x01);
    outb(0xA1, 0x01);

    // Mask all IRQs initially.
    outb(0x21, 0xFF);
    outb(0xA1, 0xFF);
}
```

These values are conventional for operating systems targeting x86 PCs.
Each value specifies part of the controller configuration.

# Initialization sequence

## Initialization Command Words
An Initialization Command Word (ICW) is a control value
sent to initialize the 8259 PIC.

The PIC receives ICW1 through ICW4 in order
to configure its interrupt vector mapping and operating mode.


## Configuration ports
| PIC | Command port | Data port |
| ------- | ------- | ------ |
| Master PIC | `0x20` | `0x21` |
| Slave PIC | `0xA0` | `0xA1` |

- Command port
ICW1
OCW2 / OCW3

- Data port
ICW2〜ICW4
Interrupt Mask Register (IMR)

## ICW1 — Start initialization and select basic options

```c
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
```

Main ICW1 bits
| Bit | Name | Value | Meaning |
| ---- | ---- | - | ---------- |
| bit4 | INIT | 1 | Begin PIC initialization |
| bit3 | LTIM | 0 | Edge-triggered |
| bit2 | ADI  | 0 | Unused in 8086 mode |
| bit1 | SNGL | 0 | Cascade two PICs |
| bit0 | IC4  | 1 | ICW4 follows |

These selections give the following value.
```
bit7 bit6 bit5 bit4 bit3 bit2 bit1 bit0
  0    0    0    1    0    0    0    1
```
`00010001b` is `0x11` in hexadecimal.

## ICW2 — Map IRQs to CPU interrupt vectors

ICW2 sets the interrupt vector base used to map IRQs onto CPU vectors.

```
    outb(0x21, 0x20);
    outb(0xA1, 0x28);
```

0x20 is the interrupt vector base for the master PIC.
IRQ0 → interrupt vector 0x20
IRQ1 → 0x21
…
IRQ7 → 0x27
The master PIC supplies the CPU with the IRQ number plus 0x20.

0x28 is the vector base for the slave PIC.
IRQ8 → 0x28
IRQ9 → 0x29
…
IRQ15 → 0x2F
Since 0x28 = 0x20 + 8, the slave's vectors follow those for master IRQs 0–7.

CPU exception vectors occupy `0x00–0x1F`, so PIC interrupts start at `0x20`.
See the following article for more on interrupt vectors.
https://qiita.com/earthen94/items/f5afe5d83462f54b7907


## ICW3 — Describe the master and slave connections

```c
    outb(0x21, 0x04);
    outb(0xA1, 0x02);
```

`0x04` = `0000 0100b`
This tells the master PIC that a slave is wired to its IRQ2 input.

`0x02` = `0000 0010b`
This tells the slave PIC that it is wired to IRQ2 on the master.

- Master PIC
Use a bitmask to indicate the IRQ lines with a slave attached.
(For IRQ2, set bit 2.)

- Slave PIC
Use the number of the master IRQ line to which the slave is connected.
（IRQ2 → 2）

The two values use different encodings
as specified by the 8259 PIC.

ICW3 describes the existing physical wiring to the PIC.
On x86 PCs, this connection is hardwired and software cannot change it.

## ICW4 — Select the operating mode

```
    outb(0x21, 0x01);
    outb(0xA1, 0x01);
```

Set bit 0 to `1` to select 8086/88 mode.  
KansoOS leaves the other options disabled by setting the remaining bits to `0`.


