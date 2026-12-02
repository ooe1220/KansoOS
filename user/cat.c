#include "lib/mystdio.h"

int main(int argc, char **argv){ 

    if(argc < 2){
        write("Usage: cat <filename>\n");
        return -1;
    }  
    
    uint8_t buf[4096];

    // Open the file.
    int fd = open(argv[1]);
    if(fd < 0){
        write("open error\n");
        return -1;
    }

    // Read the file.
    int n = read(fd, buf, sizeof(buf));
    if(n < 0){
        write("read error\n");
        close(fd);
        return -1;
    }

    // Print the contents.
    write((char*)buf);

    // Close the file.
    close(fd);

    return 0;
}

