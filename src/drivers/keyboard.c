#include "x86/idt.h"
#include "x86/pic.h"
#include "x86/io.h"
#include "x86/console.h"
#include "lib/stdint.h"
#include "debug/debug_print.h"

extern void irq1(void);

/* ------------------------------
 * keymap[scan code] = corresponding ASCII code
 * ------------------------------ */
static const char keymap[128] = {
    0,  27,'1','2','3','4','5','6','7','8','9','0','-','=',
    '\b','\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,'\\','z','x','c','v','b','n','m',',','.','/',' ',
    [0x39] = ' '
};

/* ------------------------------
 * Input buffer
 * ------------------------------ */
#define KBD_BUF_SIZE 128


//buf: [ _ _ _ _ _ _ _ _ ]
//      ↑       ↑
//      tail    head
static char buf[KBD_BUF_SIZE]; // Array that holds pending keyboard input.
static volatile int head = 0;  // Write position in the buffer.
static volatile int tail = 0;  // Read position in the buffer.

static void buf_push(char c) {
    int next = (head + 1) % KBD_BUF_SIZE; // Wrap to 0 at the end of the circular buffer using % KBD_BUF_SIZE.
    if (next != tail) {   // If the buffer is not full
        buf[head] = c;
        head = next;
    }
}

/*
 Return 1 (true) if the buffer contains a character.
 Return 0 (false) if the buffer is empty.
 Is a character available from the keyboard?
*/
int keyboard_available(void) {
    return head != tail;
}

char keyboard_getchar(void) {
    while (!keyboard_available()) // Halt again if a different IRQ wakes the CPU.
        asm volatile("sti; hlt"); // STI is normally unnecessary. Keep it for now because calls from user programs otherwise hang.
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
 * IRQ1 handler in C
 * ------------------------------ */
void keyboard_handler(void) {

    uint8_t sc = inb(0x60);
    /* Ignore key releases. */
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
 * Invoke the IRQ1 C handler.
 * ------------------------------ */
__attribute__((naked))
void irq1(void) {             // Without popa, an IRQ1 between mov ax, 3 and add ax, 2 might leave a result other than 5.
    __asm__ volatile (
        "pusha\n"
        "call keyboard_handler\n"
        "popa\n"
        "iret\n"
    );
}


/* ------------------------------
 * Initialization
 * ------------------------------ */
void keyboard_init(void) {

    // Flush pending 8042 data to avoid spurious keystrokes at startup on physical hardware.
    while (inb(0x64) & 1) {
        inb(0x60);
    }

    idt_set_gate(0x21, (uint32_t)irq1); // IRQ1
    pic_unmask_irq(1);
}