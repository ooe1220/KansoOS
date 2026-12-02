#include "console.h"
#include "io.h"

static void hw_move_cursor(int x, int y);

#define VRAM       ((volatile unsigned short*)0xB8000)
#define COLS       80
#define ROWS       25
//#define ATTR       0x0F00  // White text on a black background
#define ATTR       0x0A00  // Light green text on a black background

static int cursor_x = 0;
static int cursor_y = 0;


void init_cursor_from_hardware() {
    unsigned short pos;

    // Read the hardware cursor position.
    outb(0x3D4, 0x0F);           // Low byte
    pos = inb(0x3D5);
    outb(0x3D4, 0x0E);           // High byte
    pos |= ((unsigned short)inb(0x3D5)) << 8;

    // Start writing at the beginning of the next row.
    cursor_x = 0;
    cursor_y = (pos / COLS) + 1;

    // Keep the cursor within the screen bounds.
    if (cursor_y >= ROWS) cursor_y = ROWS - 1;

    hw_move_cursor(cursor_x, cursor_y);
}


/* Internal helper: Scroll the screen. */
static void scroll() {
    // Skip scrolling until the cursor reaches the bottom.
    if (cursor_y < ROWS)
        return;

    // Shift the contents up by one row (row 2 to row 1).
    for (int y = 1; y < ROWS; y++) {
        for (int x = 0; x < COLS; x++) {
            VRAM[(y - 1) * COLS + x] = VRAM[y * COLS + x];
        }
    }

    // Fill the last row with spaces.
    for (int x = 0; x < COLS; x++) {
        VRAM[(ROWS - 1) * COLS + x] = ATTR | ' ';
    }

    cursor_y = ROWS - 1;  // Set the cursor to the last row.
}

/* Print one character. */
void kputc(char c) {

    if (c == '\n') {        // Handle a newline.
        cursor_x = 0;
        cursor_y++;
        scroll();
        return;
    }
    
    if (c == '\b') {        // BACKSPACE
        if (cursor_x > 0) {
            cursor_x--;
        }
        hw_move_cursor(cursor_x, cursor_y);
        return;
    }

    // Write to VRAM.
    VRAM[cursor_y * COLS + cursor_x] = ATTR | c;

    cursor_x++;

    // Wrap at the end of the row.
    if (cursor_x >= COLS) {
        cursor_x = 0;
        cursor_y++;
        scroll();
    }
    
     hw_move_cursor(cursor_x, cursor_y);
}

/* Print a string. */
void kputs(const char* s) {
    while (*s) {
        kputc(*s++);
    }
}

/* Clear the screen (optional). */
void console_clear() {
    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLS; x++) {
            VRAM[y * COLS + x] = ATTR | ' ';
        }
    }
    cursor_x = 0;
    cursor_y = 0;
    hw_move_cursor(cursor_x, cursor_y);
}

/* Move the hardware cursor. */
/*
 x: 0–79 (column)
 y: 0–24 (row)
*/
static void hw_move_cursor(int x, int y) {
    unsigned short pos = y * COLS + x;

    outb(0x3D4, 0x0F);           // Low byte
    outb(0x3D5, pos & 0xFF);
    outb(0x3D4, 0x0E);           // High byte
    outb(0x3D5, (pos >> 8) & 0xFF);
}

/**
 * Convert a signed integer to a string.
 * @param value Input integer
 * @param buffer Output string buffer
 */
static void itoa(int value, char *buffer) {
    char temp[12];
    int i = 0, j;
    int negative = 0;

    if (value < 0) {
        negative = 1;
        value = -value;
    }

    do {
        temp[i++] = '0' + (value % 10);
        value /= 10;
    } while (value);

    if (negative)
        temp[i++] = '-';

    for (j = 0; j < i; j++)
        buffer[j] = temp[i - j - 1];

    buffer[i] = '\0';
}

static void utoa(unsigned int value, char *buffer, int base) {
    char temp[12];
    int i = 0, j;

    do {
        int remainder = value % base;
        temp[i++] = (remainder < 10) ? ('0' + remainder) : ('a' + remainder - 10);
        value /= base;
    } while (value);

    for (j = 0; j < i; j++)
        buffer[j] = temp[i - j - 1];

    buffer[i] = '\0';
}

// -----------------
// printf_d (one %d conversion)
// -----------------
void kprintf_d(const char *fmt, int val) {
    char buffer[128];
    char numbuf[12];
    int i = 0, j = 0;

    while (fmt[i] != '\0' && j < sizeof(buffer) - 1) {
        if (fmt[i] == '%' && fmt[i+1] == 'd') {
            itoa(val, numbuf);

            int k = 0;
            while (numbuf[k] != '\0' && j < sizeof(buffer) - 1)
                buffer[j++] = numbuf[k++];

            i += 2;
        } else {
            buffer[j++] = fmt[i++];
        }
    }
    buffer[j] = '\0';

    kputs(buffer);
}

void kprintf(const char* format, ...) {
    // Variadic arguments
    char* arg_ptr = (char*)&format + sizeof(char*);
    const char* p = format;
    char buffer[32];
    
    while (*p) {
        if (*p == '%') {
            p++;
            switch (*p) {
                case '%':  // %% -> %
                    kputc('%');
                    break;
                    
                case 'c':  // %c -> character
                    kputc(*((char*)arg_ptr));
                    arg_ptr += sizeof(char);
                    break;
                    
                case 's':  // %s -> string
                    kputs(*((char**)arg_ptr));
                    arg_ptr += sizeof(char*);
                    break;
                    
                case 'd':  // %d -> signed integer
                case 'i':
                    itoa(*((int*)arg_ptr), buffer);
                    kputs(buffer);
                    arg_ptr += sizeof(int);
                    break;
                    
                case 'u':  // %u -> unsigned integer
                    utoa(*((unsigned int*)arg_ptr), buffer, 10);
                    kputs(buffer);
                    arg_ptr += sizeof(unsigned int);
                    break;
                    
                case 'x':  // %x -> hexadecimal integer
                    utoa(*((unsigned int*)arg_ptr), buffer, 16);
                    kputs(buffer);
                    arg_ptr += sizeof(unsigned int);
                    break;
                    
                default:  // Print unrecognized specifiers literally.
                    kputc('%');
                    kputc(*p);
                    break;
            }
        } else {
            kputc(*p);
        }
        p++;
    }
}
