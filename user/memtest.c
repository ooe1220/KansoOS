#include "lib/mystdio.h"

int main(int argc, char **argv) {

    char* msg = (char*)malloc(64);
    if (msg) {
        printf_x("malloc1 succeeded! addr=%x\n", (unsigned int)msg);
    }
    
    char* msg2 = (char*)malloc(64);
    if (msg2) {
        printf_x("malloc2 succeeded! addr=%x\n", (unsigned int)msg2);
    }

    char* msg3 = (char*)malloc(64);
    if (msg3) {
        printf_x("malloc3 succeeded! addr=%x\n", (unsigned int)msg3);
    }

    free(msg);
    free(msg2);
    free(msg3);
    
    return 0;
}
