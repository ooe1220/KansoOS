// PIC.c
#include "io.h"

// The second-stage bootloader already initializes the PIC.

void pic_send_eoi(uint8_t irq) {
    (void)irq;              // Only IRQ1 is currently used.
    outb(0x20, 0x20);
}

// -------------------------
// Mask the specified IRQ.
// -------------------------
void pic_mask_irq(uint8_t irq) {
    uint16_t port;
    uint8_t mask;

    if (irq < 8) {
        port = 0x21;
        mask = inb(port);
        mask |= (1 << irq); // Example for IRQ=1: 00000001b << 1 = 00000010.
    } else {
        port = 0xA1;
        irq -= 8;
        mask = inb(port);
        mask |= (1 << irq);
    }

    outb(port, mask);
}

// -------------------------
// Unmask the specified IRQ.
// -------------------------
void pic_unmask_irq(uint8_t irq) {
    uint16_t port;
    uint8_t mask;

    if (irq < 8) {
        port = 0x21;
        mask = inb(port);
        mask &= ~(1 << irq);  // Clear the corresponding mask bit.
    } else {
        port = 0xA1;
        irq -= 8;
        mask = inb(port);
        mask &= ~(1 << irq);
    }

    outb(port, mask);
}
