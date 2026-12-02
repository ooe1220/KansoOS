#include "idt.h"

/*
 Structure for one IDT entry
*/
struct idt_entry {
    uint16_t offset_low;;  // Low 16 bits of the ISR address
    uint16_t selector;     // Code segment
    uint8_t  zero;         // Always zero
    uint8_t  type_attr;
    uint16_t offset_high;  // High 16 bits of the ISR address
} __attribute__((packed));

/*
 * Descriptor loaded into IDTR.
 * The lidt instruction requires:
 *     limit : total size of the IDT minus one
 *     base  : address of the first IDT entry
 *  These fields form the IDTR operand.
 */
struct idt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));


/*
 * Interrupt Descriptor Table
 * 256 entries, as specified by the CPU.
 *
 * 0–31  : CPU exceptions
 * 32–47 : IRQs after PIC remapping
 * 48〜255 : 
 */
static struct idt_entry idt[256];

/*
 * Install a handler in one IDT entry.
 *
 *   n       : IDT vector (exception or IRQ)
 *   handler : ISR address
 */
void idt_set_gate(int n, uint32_t handler) {
    idt[n].offset_low  = handler & 0xFFFF;
    idt[n].selector    = 0x08;
    idt[n].zero        = 0;
    idt[n].type_attr   = 0x8E;
    idt[n].offset_high = handler >> 16;
}

/*
 * Load the empty IDT into the CPU.
 */
void idt_init(void) {
    struct idt_ptr idtp;

    idtp.limit = sizeof(idt) - 1;
    idtp.base  = (uint32_t)&idt;

    asm volatile("lidt (%0)" :: "r"(&idtp));
}

