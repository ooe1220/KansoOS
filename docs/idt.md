# The IDT

The Interrupt Descriptor Table (IDT) tells the CPU which handler to execute when an interrupt occurs.

# Relationship to the PIC

The PIC supplies an interrupt vector to the CPU.
The CPU uses that vector to look up and invoke the corresponding interrupt handler in the IDT.
The PIC supplies the vector, and the IDT maps it to the handler.

# IDT layout

The IDT can hold up to 256 entries. Each entry contains

- The address of the interrupt handler
- The code segment to use (see the GDT documentation)
- The gate type
- The privilege level required to invoke the gate

# Structure used by KansoOS

KansoOS defines the following structure to represent this information.
```c
struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  zero;
    uint8_t  type_attr;
    uint16_t offset_high;
} __attribute__((packed));
```
The structure represents one IDT entry. There is one entry per interrupt vector.

## offset_low / offset_high

The handler address is 32 bits. The IDT entry stores it in two 16-bit fields.
- offset_low : low 16 bits of the address
- offset_high : high 16 bits of the address
Reconstruct the 32-bit address with `offset_high << 16 | offset_low`.
Together, offset_low and offset_high hold the two halves of a single address.


## selector

The selector field identifies the code segment in which the interrupt handler executes.
See the GDT documentation for details.

## type_attr

The type_attr field encodes
- Whether the entry is present
- The gate type
- The privilege level required to invoke the gate

KansoOS sets this field to `0x8E`.
`0x8E = 1000 1110b`
| Bits | Field | Description |
| ------ | ---- | ----------------- |
| bit7 | P | 1 = present (this entry is usable) |
| bit6-5 | DPL | 00 = kernel only |
| bit3-0 | Type | 1110 = interrupt gate |

With an interrupt gate, the CPU automatically disables maskable interrupts on entry to the handler.
A trap gate leaves interrupts enabled, so it is unsuitable for ordinary interrupt handling in this implementation.

## zero

This field is reserved and must always be set to `0`.





