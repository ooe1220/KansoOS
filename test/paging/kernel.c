typedef unsigned int uint32_t;

/*
  - 1024 entries × 4 bytes = 4 KB
  - CR3 holds the physical address of this array.
  - Each entry points to a page table.
  - Linear address bits 31:22 (the upper ten bits) select the entry.
  - Each page table maps 4 KB × 1024 entries = 4 MB.
  - 1024 entries × 4 MB per page table = 4 GB (the entire virtual address space).
*/
__attribute__((aligned(4096)))
static uint32_t page_dir[1024];

__attribute__((aligned(4096)))
static uint32_t page_tables[1024 * 1024];  // 1024 page tables, each with 1024 entries in 4 KB

static inline void enable_paging(void) {

    // Identity-map all 1024 entries in page_table_0 and page_table_c0. Bit 0 = present, bit 1 = writable.
    // page_table_0[0]    = 0x00000003   → virtual page 0 → physical address 0x00000000
    // page_table_0[1]    = 0x00001003   → virtual page 1 → physical address 0x00001000
    // page_table_0[2]    = 0x00002003   → virtual page 2 → physical address 0x00002000
    // ...
    // page_table_0[1023] = 0x003FF003   → virtual page 1023 → physical address 0x003FF000
    // 
    // Example address translation
    // 0x00002003 (entry) = 0000 0000 0000 0010 0000 | 0000 0000 0011
    // Mask off the low 12 bits: 0x00002003 & 0xFFFFF000 = 0x00002000 (physical address).
    for (int i = 0; i < 1024; i++) {
        page_table_0[i] = (i * 0x1000) | 3;
        page_table_c0[i] = (i * 0x1000) | 3;
    }

    page_dir[0]   = (uint32_t)page_table_0 | 3;  // Maps 0x00000000–0x003FFFFF.
    page_dir[768] = (uint32_t)page_table_c0 | 3; // Maps 0xC0000000–0xC03FFFFF.
    for (int i = 1; i < 1024; i++) {
        if (i != 768) page_dir[i] = 0; // Mark unused regions as not present.
    }

    /*
      Output from objdump -d -M intel tmp/kernel.o
      mov cr3, eax              ; Load the address of page_dir into CR3.
      mov eax, cr0              ; Prepare to set bit 31 (PG) in CR0.
      or  eax, 0x80000000       ; 0x80000000 = 1000 0000 0000 0000 0000 0000 0000 0000
      mov cr0, eax
    */
    asm volatile (
        "mov %0, %%cr3\n\t"
        "mov %%cr0, %%eax\n\t"
        "or  $0x80000000, %%eax\n\t"
        "mov %%eax, %%cr0\n\t"
        : : "r"(page_dir) : "eax"
    );
}

static inline uint32_t read_cr0(void) {
    /*
      Output from objdump -d -M intel tmp/kernel.o
      mov    eax,cr0
    */
    uint32_t cr0;
    asm volatile ("mov %%cr0, %0" : "=r"(cr0));
    return cr0;
}

void kmain(void) {
    enable_paging();

    uint32_t cr0 = read_cr0();
    int pg_on = (cr0 >> 31) & 1;

    volatile unsigned char *vid = (unsigned char *)0xC00B8000;  // Use the virtual address in place of 0xB8000.
    
    if (pg_on) {
        const char *msg = "0xC00B8000 OK!";
        int i = 0;
        for (int j = 0; msg[j]; j++) {
            vid[i++] = msg[j];
            vid[i++] = 0x0A;
        }
    } else {
        const char *msg = "PAGING OFF!";
        int i = 0;
        for (int j = 0; msg[j]; j++) {
            vid[i++] = msg[j];
            vid[i++] = 0x04;
        }
    }

    for (;;) asm ("hlt");
}
