#include "x86/console.h"
#include "drivers/keyboard.h"
#include "command.h"
#include "user_exec.h"

// Keep the input buffer off the stack.
static char line[128]; // Command input buffer
static  int len = 0; // Current input position (character count)
static int initialized = 0;

void shell_run(void) {

    if (!initialized) {
        while (keyboard_available()) keyboard_getchar();// Discard spurious characters queued at startup on physical hardware.
        kputs("\n>");
        initialized = 1;
        return;
    }

    if (!keyboard_available()) return; // Return if the keyboard buffer is empty.

    // Read the next buffered character.
    char c = keyboard_try_getchar(); 

    if (c == '\n') { // ENTER: Execute the command and start a new line.
        line[len] = 0; // NUL-terminate the input without clearing the buffer.
    
        int buildin_res = run_builtin_command(line); // Try a built-in command.
        int runfile_res = 0;
        if(buildin_res!=0){
            runfile_res = run_file(line); // Try running an executable file.
        }
        if(buildin_res==-1 && runfile_res==-1){ // Neither a built-in command nor an executable file was found.
            kputs("Unknown command or file not found: ");
            kputs(line);
        }
    
        len = 0; // Reset the input buffer for the next command.
        kputs("\n>");
    } else if (c == '\b') { // BACKSPACE: Delete one character.
        if (len > 0) {
            // Handle BACKSPACE.
            // Remove one character, move left, overwrite with a space, then move left again because printing the space advances the cursor.
            len--;
            kputc('\b'); kputc(' '); kputc('\b');
        }
    } else { // Store the input character's ASCII code in the buffer and display it.
        if (len < sizeof(line)-1) {
            line[len++] = c;
            kputc(c);
        }
    }

}