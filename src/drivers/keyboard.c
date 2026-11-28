#include "x86/idt.h"
#include "x86/pic.h"
#include "x86/io.h"
#include "x86/console.h"
#include "lib/stdint.h"
#include "debug/debug_print.h"

extern void irq1(void);

/* ------------------------------
 * keymap[キー番号]=対応するASCLIIコード
 * ------------------------------ */
static const char keymap[128] = {
    0,  27,'1','2','3','4','5','6','7','8','9','0','-','=',
    '\b','\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,'\\','z','x','c','v','b','n','m',',','.','/',' ',
    [0x39] = ' '
};

/* ------------------------------
 * 入力バッファ
 * ------------------------------ */
#define KBD_BUF_SIZE 128


//buf: [ _ _ _ _ _ _ _ _ ]
//      ↑       ↑
//      tail    head
static char buf[KBD_BUF_SIZE]; // キー入力をためておく配列
static volatile int head = 0;  // バッファに文字を書き込む位置
static volatile int tail = 0;  // バッファから文字を読む位置

static void buf_push(char c) {
    int next = (head + 1) % KBD_BUF_SIZE; // バッファは円形なので、最後まで行くと0に戻る % KBD_BUF_SIZE
    if (next != tail) {   // 満杯でなければ
        buf[head] = c;
        head = next;
    }
}

/*
 バッファに文字があれば 1（真）
 バッファが空なら 0（偽）
 キーボードから取り出せる文字があるか？
*/
int keyboard_available(void) {
    return head != tail;
}

char keyboard_getchar(void) {
    while (!keyboard_available()) // 他のIRQが来ても又HLTさせる
        asm volatile("sti; hlt"); // 本来STIは不要だが、ユーザ側から呼ぶと固まってしまう為暫時置く
    char c = buf[tail];
    tail = (tail + 1) % KBD_BUF_SIZE;
    return c;
}

char keyboard_try_getchar(void) {
    if (!keyboard_available()) return 0;
    char c = buf[tail];
    tail = (tail + 1) % KBD_BUF_SIZE;
    return c;
}

/* ------------------------------
 * IRQ1 Cハンドラ
 * ------------------------------ */
void keyboard_handler(void) {

    uint8_t sc = inb(0x60);
    /* 離した場合は無視 */
    if (sc & 0x80) {
        pic_send_eoi(1);
        return;
    }

    unsigned char c = keymap[sc];
    if (c) {
        buf_push(c);
    }

    pic_send_eoi(1);
}

/* ------------------------------
 * IRQ1 Cハンドラ呼び出し
 * ------------------------------ */
__attribute__((naked))
void irq1(void) {             // 例:popa が無いとmov ax, 3 とadd ax, 2の間にIRQ1が発生した時答えが5にならないかもしれない
    __asm__ volatile (
        "pusha\n"
        "call keyboard_handler\n"
        "popa\n"
        "iret\n"
    );
}


/* ------------------------------
 * 初期化
 * ------------------------------ */
void keyboard_init(void) {

    // 8042 入力バッファ空くまで捨てる 捨てないと実機で立ち上げた瞬間大量の文字が入力されてしまう
    while (inb(0x64) & 1) {
        inb(0x60);
    }

    idt_set_gate(0x21, (uint32_t)irq1); // IRQ1
    pic_unmask_irq(1);
}