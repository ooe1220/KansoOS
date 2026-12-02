#include "user_exec.h"
#include "lib/string.h"
#include "x86/console.h"
#include "lib/stddef.h" // For NULL
#include "fs/fs_file.h"
#include "debug/serial.h"
#include "debug/debug_print.h"
#include "lib/memmap.h"

extern uint32_t saved_kernel_esp;
extern uint32_t saved_kernel_ebp;

int run_file(const char *line){
    if (line[0] == 0) return 1; // Do nothing for an empty line.
    
    char filename[64];
    const char *argstr = NULL;
    
    // Split at the first space to extract the filename (e.g. hello.bin param1 param2 gives filename=hello.bin).
    int i = 0;
    while (line[i] && line[i] != ' ' && i < sizeof(filename)-1) {
        filename[i] = line[i];
        i++;
    }
    filename[i] = 0;
    
    // Append ".bin" if the filename lacks that suffix.
    int len = strlen(filename);
    if(len < 4 || strcmp(filename + len - 4, ".bin") != 0){
        if(len + 4 < sizeof(filename)){
            filename[len] = '.';
            filename[len+1] = 'b';
            filename[len+2] = 'i';
            filename[len+3] = 'n';
            filename[len+4] = 0;
        } else {
            kputs("Filename too long: ");
            kputs(filename);
            return 2;
        }
    }
    
    // Check whether the file exists and return if it does not.
    int fd = fs_open(filename);
    kputs("\n");
    if (fd < 0) {   
        return -1;
    }
    
    // Arguments start after the first space.
    if (line[i] == ' ') {
        argstr = line + i + 1;
    }
    
    // Copy the arguments to the user program's argument area.
    char *p = (char*)USER_ARG_ADDR;
    for (int j = 0; j < 256; j++) p[j] = 0; // Clear the previous argument data.
    if (argstr) {
        strcpy((char*)USER_ARG_ADDR, argstr); // Copy the argument string.
    }
    
    // Compute argc.
    int argc = 1; // argv[0] = filename
    if (argstr) {
        int in_word = 0;
        for (int j = 0; argstr[j]; j++) {
            if (argstr[j] != ' ' && !in_word) {
                in_word = 1;   // Start a new argument.
                argc++;        // Count the argument.
            } else if (argstr[j] == ' ') {
                in_word = 0;   // End the argument.
            }
        }
    }
    
    // Build the argv array.
    char *argv[argc];
    argv[0] = filename;
    
    if (argstr) {
        int arg_index = 1;
        char *s = (char*)USER_ARG_ADDR; // Copied argument string
        argv[arg_index] = s;
        for (int j = 0; s[j]; j++) {
            if (s[j] == ' ') {
                s[j] = 0; // Replace the space with a NUL terminator.
                arg_index++;
                if (arg_index < argc) {
                    argv[arg_index] = &s[j+1]; // Start address of the next argument
                }
            }
        }
    }
    
    /* Example
    argv[0] → start of filename[64] (on the kernel stack)
    argv[1] → USER_ARG_MEM + 0   (start of "param1")
    argv[2] → USER_ARG_MEM + 7   (start of "param2")
    argv[3] → NULL
    
    char **argv;  Why argv is a pointer to a pointer
    argv[i] gives the start address of string i.
    argv[i][j] gives character j of string i.
    */
                 
    // Always load the file at 0x10000 and execute it there.
    uint32_t size;
    fs_get_file_size(fd, &size); // Get the user program size.
    fs_read(fd, (void*)USER_PROG_ADDR, size); // Load the user program at 0x10000 (drivers/ata.h).
    fs_close(fd);

    uint32_t esp;
    asm volatile ("mov %%esp, %0" : "=r"(esp));
    debug_printf("ESP = 0x%x\n", esp);
    
    int ret = user_exec((void*)USER_PROG_ADDR, argc, argv);// Transfer control to the user program (kernel/user_exec.h).

    asm volatile ("mov %%esp, %0" : "=r"(esp));
    debug_printf("ESP = 0x%x\n", esp);

    //kprintf("ret = %d\n",ret);
    
    return 0;
}

