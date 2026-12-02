#include "lib/mystdio.h"

/*
    printf_d("test3 argc = %d\n", argc);
    
    int i=0;
    for(;i<argc;i++){
        write(argv[i]);
    }
    return 0;
}
*/    

// Test user program execution without system calls.
int main(int argc, char **argv) {
    volatile uint32_t* fb = (uint32_t*)0xFD000000;
    
    int width = 800;
    
    // Draw a red 100x100 square starting at the top left.
    for (int y = 0; y < 100; y++) {
        for (int x = 0; x < 100; x++) {
            fb[y * width + x] = 0x000000FF;
        }
    }
    
     //return 0;
    while(1);
}
