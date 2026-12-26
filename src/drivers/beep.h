#ifndef DRIVERS_BEEP_H
#define DRIVERS_BEEP_H

#include <stdint.h>

#define PIT_CH2      0x42
#define PIT_CTRL     0x43
#define SPEAKER_PORT 0x61

#define PIT_BASE     1193180u   /* PITの基準クロック */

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

/*
 * 指定周波数・指定時間でビープを鳴らす。
 * freq_hz: 周波数(Hz)。0を渡すと消音（スピーカだけ切る）。
 * ms     : 鳴動時間(ミリ秒)。busy-waitで待つため、cli後でも動作する。
 */
void beep(uint16_t freq_hz, uint32_t ms);

/* 致命的エラー用の音（低音・長め・3回＋最後に低く長く） */
void beep_fatal(void);

void beep_scale(void);

void play_note(const struct note *score);

#endif