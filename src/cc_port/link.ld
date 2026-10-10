/* Linker script: provisional placement at tail base (assumption A1).
 * Verifies .text+.rodata against the 128KB flash ceiling and leaves the
 * overlap audit to build.sh (checks every known out-of-image data address).
 */
PORT_BASE = 0x0801D540;
PORT_RAM_BASE = 0x20003C00;
PORT_RAM_SIZE = 0x400;

ENTRY(APP_RunQuickMenu);

MEMORY {
    FLASH (rx)  : ORIGIN = PORT_BASE, LENGTH = 0x2ABC
    RAM (rwx)   : ORIGIN = PORT_RAM_BASE, LENGTH = PORT_RAM_SIZE
}

SECTIONS {
    .text PORT_BASE : {
        KEEP(*(.vectors.port))
        *(.text*)
        *(.rodata*)
    } > FLASH
    .data PORT_RAM_BASE : {
        _sdata = .;
        *(.data*)
        _edata = .;
    } > RAM AT > FLASH
    .bss : {
        _sbss = .;
        *(.bss*)
        *(COMMON)
        _ebss = .;
    } > RAM
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
