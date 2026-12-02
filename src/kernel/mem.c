#include "stdint.h"
#include "string.h"

#define UHEAP_START  0x00600000  // Starts at 6 MB.
#define UKBLOCK_SIZE  4096        // One block = 4 KB
#define UBLOCK_COUNT 256        // Manage 256 blocks.

// 0 = free, 1 = in use
static unsigned char uheap_state[UBLOCK_COUNT];

void uheap_init(void) {

    // Initialize the allocation table.
    for (int i = 0; i < UBLOCK_COUNT; i++) {
        uheap_state[i] = 0;  // Mark every block as free.
    }
    
    // Zero-fill the heap.
    memset((void*)UHEAP_START, 0, UKBLOCK_SIZE * UBLOCK_COUNT);
}

void* umalloc(size_t size) {
    (void)size;  // Ignore size for now. Support for other sizes can be added later.
    for (int i = 0; i < UBLOCK_COUNT; i++) {
        if (uheap_state[i] == 0) { // Found a free block.
            uheap_state[i] = 1;  // Mark the block as in use.
            return (void*)(UHEAP_START + (i * UKBLOCK_SIZE));
        }
    }
    return NULL;  // Out of memory
}

// Compute the block index from the supplied address and mark that block free.
void ufree(void* ptr) { // An out-of-range free check is planned.
    if (!ptr) return;
    unsigned int addr = (unsigned int)ptr;
    int block = (addr - UHEAP_START) / UKBLOCK_SIZE;
    uheap_state[block] = 0;  // Mark the block free again.
}
