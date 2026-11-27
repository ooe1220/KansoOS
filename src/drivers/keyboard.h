#ifndef KEYBOARD_H
#define KEYBOARD_H

void keyboard_init(void);
int  keyboard_available(void);
int keyboard_try_getchar(void);
char keyboard_getchar(void);

#endif

