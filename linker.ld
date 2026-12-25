ENTRY(_start)
SECTIONS
{
    . = 0x10000;
    .text : {
        *(.text)
    }
    .rodata : {
        *(.rodata*)
    }
    .data : {
        *(.data)
    }
    .bss : {
        __bss_start = .;
        *(.bss)
        *(COMMON)
        __bss_end = .;
    }
}

/* La pila empieza en 0x90000 y crece hacia abajo: se le reservan 64 KiB */
ASSERT(__bss_end <= 0x80000, "El kernel y su .bss superan 0x80000 e invaden la pila")
