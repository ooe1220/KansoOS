#include "x86/io.h"
#include "beep.h"

/* 音階定義 */
#define NOTE_A3  220
#define NOTE_B3  247
#define NOTE_C4  262
#define NOTE_D4  294
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_FS4 370
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_AS4 466
#define NOTE_B4  494
#define NOTE_C5  523
#define NOTE_D5  587
#define NOTE_E5  659

struct note {
    uint16_t freq;
    uint16_t ms;
};

static const uint16_t scale[] = {
    NOTE_C4, NOTE_D4, NOTE_E4, NOTE_F4,
    NOTE_G4, NOTE_A4, NOTE_B4, NOTE_C5
};

/* きらきら星 */
static const struct note kirakira[] = {
    {NOTE_C4, 1600}, {NOTE_C4, 1600},
    {NOTE_G4, 1600}, {NOTE_G4, 1600},
    {NOTE_A4, 1600}, {NOTE_A4, 1600},
    {NOTE_G4, 3200},

    {NOTE_F4, 1600}, {NOTE_F4, 1600},
    {NOTE_E4, 1600}, {NOTE_E4, 1600},
    {NOTE_D4, 1600}, {NOTE_D4, 1600},
    {NOTE_C4, 3200},

    {0, 0}  /* 終端 */
};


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

// POST用ビープ
void beep_fatal(void) {
    /* 長音・低音・3回 → 「致命的」を音で識別 */
    for (int i = 0; i < 3; i++) {
        beep(440, 300);
        beep(0,   100);
    }
    beep(220, 800);   /* 最後は低く長く */
}


void beep_scale(void) {
    for (int i = 0; i < 8; i++) {
        beep(scale[i], 000);   /* 各音 300ms */
        beep(0, 50);           /* 少し休符を入れる */
    }
}

void play_kirakira(void) {
    for (int i = 0; kirakira[i].freq != 0; i++) {
        beep(kirakira[i].freq, kirakira[i].ms);
        beep(0, 50);   /* 音の間 */
    }
}