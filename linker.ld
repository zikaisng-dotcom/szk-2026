/* Minimal linker script for QEMU mps2-an385 (Cortex-M3, 4 MB SSRAM at 0x00000000) */
ENTRY(Reset_Handler)

MEMORY
{
    RAM (rwx) : ORIGIN = 0x00000000, LENGTH = 4M
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    .isr_vector :
    {
        KEEP(*(.isr_vector))
    } > RAM

    .text :
    {
        *(.text*)
        *(.rodata*)
    } > RAM

    .data :
    {
        _sdata = .;
        *(.data*)
        _edata = .;
    } > RAM
    _sidata = _sdata;

    .bss (NOLOAD) :
    {
        _sbss = .;
        *(.bss*)
        *(COMMON)
        _ebss = .;
    } > RAM
}
