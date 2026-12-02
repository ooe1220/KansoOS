// Test user program execution without system calls.
void main(void) {
    volatile unsigned char* vram = (unsigned char*)0xB8000;
    vram[0] = 'A';      // Character
    vram[1] = 0x0F;     // White text on a black background
}
