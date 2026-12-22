ENTRY(panel_entry)

SECTIONS
{
    . = 0x807D0000;

    .text : {
        *(.text.entry)
        *(.text*)
    }

    .rodata : {
        *(.rodata*)
    }

    . = 0x807DF000;

    .data : {
        *(.data*)
        *(.sdata*)
    }

    .bss : {
        *(.bss*)
        *(.sbss*)
        *(COMMON)
    }

    panel_blob_end = .;
}
