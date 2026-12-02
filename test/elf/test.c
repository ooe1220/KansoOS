int g = 0x42;        // Placed in .data because the initializer is nonzero.
int h;               // Placed in .bss (implicit zero initialization).
int arr[10];         // Placed in .bss.

int main() {
    h = 1;           // Reference .bss so optimization does not remove it.
    arr[0] = 2;
    return g;
}