// PIC.h
#ifndef PIC_H
#define PIC_H

#include "lib/stdint.h"

// Initialize the PIC by remapping vectors and masking all IRQs.
void pic_init(void);

// Configure IRQ masks.
void pic_mask_irq(uint8_t irq);
void pic_unmask_irq(uint8_t irq);

void pic_send_eoi(uint8_t irq);

#endif // PIC_H

