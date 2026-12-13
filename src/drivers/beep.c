#include "x86/io.h"
#include "beep.h"

void beep(uint16_t freq_hz, uint32_t ms) {
    uint16_t div;

    if (freq_hz == 0) {
        /* 無音：スピーカーだけ切る */
        uint8_t v = inb(SPEAKER_PORT);
        outb(SPEAKER_PORT, (uint8_t)(v & ~0x03));
        return;
    }

    div = (uint16_t)(PIT_BASE / freq_hz);

    outb(PIT_CTRL, 0xB6);        /* ch2, LSB/MSB, mode3(矩形波) */
    outb(PIT_CH2, (uint8_t)(div & 0xFF));
    outb(PIT_CH2, (uint8_t)(div >> 8));

    uint8_t v = inb(SPEAKER_PORT);
    outb(SPEAKER_PORT, (uint8_t)(v | 0x03));   /* bit0=ゲート, bit1=スピーカ */
    /* 指定ms待つ（ポーリングでも busy wait でも） */
    for (volatile uint32_t i = 0; i < ms * 30000u; i++) asm volatile("nop");
}

void beep_fatal(void) {
    /* 長音・低音・3回 → 「致命的」を音で識別 */
    for (int i = 0; i < 3; i++) {
        beep(440, 300);
        beep(0,   100);
    }
    beep(220, 800);   /* 最後は低く長く */
}