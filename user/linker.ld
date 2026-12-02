ENTRY(_start)

SECTIONS
{
    /* Load user code starting at memory address 0x600000. */
    . = 0x600000;

    /* Executable code */
    .text : {
        *(.text*)
    }

    /* Read-only data (such as strings) */
    .rodata : {
        *(.rodata*)
    }

    /* Initialized data */
    .data : {
        *(.data*)
    }

    /* Uninitialized data (omitted from the raw binary) */
    .bss : {
        *(.bss*)
        *(COMMON)
    }
}

