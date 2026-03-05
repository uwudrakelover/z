ENTRY(NtoskrnlEntry)

SECTIONS {
    /* The bootloader jumps to 0x8000. Our code starts here. */
    . = 0x8000;

    .text : ALIGN(4K) {
        *(.text.entry)  /* Ensure the entry point is at the very beginning */
        *(.text)
        *(.text.*)
    }

    .rodata : ALIGN(4K) {
        *(.rodata)
        *(.rodata.*)
    }

    .data : ALIGN(4K) {
        *(.data)
    }

    .bss : ALIGN(4K) {
        *(COMMON)
        *(.bss)
    }
}
