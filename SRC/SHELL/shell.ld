SECTIONS { .text 0 : AT(0) { *(.text) } .data 0 : AT(0x10000) { *(.data) } }
