/**
 * @file STM32L4S5VITx_FLASH.ld
 * @brief Linker script for STM32L4S5VIT6 (B-L4S5I-IOT01A board).
 *
 * Memory configuration:
 *   - Flash: 2 MB at 0x08000000
 *   - SRAM1: 256 KB at 0x20000000
 *   - SRAM2: 64 KB at 0x20040000
 *   - SRAM3: 320 KB at 0x20050000
 *   Total SRAM: 640 KB
 *
 * Note: For simplicity, all SRAM regions are mapped as a single
 * contiguous 640 KB block starting at 0x20000000.
 */

/* Entry point */
ENTRY(Reset_Handler)

/* Highest address of the user mode stack */
_estack = ORIGIN(RAM) + LENGTH(RAM);

/* Generate a link error if heap and stack don't fit into RAM */
_Min_Heap_Size = 0x2000;   /* 8 KB minimum heap */
_Min_Stack_Size = 0x1000;  /* 4 KB minimum stack */

/* Memory layout for STM32L4S5VIT6 */
MEMORY
{
    RAM    (xrw) : ORIGIN = 0x20000000, LENGTH = 640K
    FLASH  (rx)  : ORIGIN = 0x08000000, LENGTH = 2048K
}

/* Sections definition */
SECTIONS
{
    /* Vector table and startup code go first in Flash */
    .isr_vector :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))  /* Startup code / vector table */
        . = ALIGN(4);
    } >FLASH

    /* Program code and read-only data */
    .text :
    {
        . = ALIGN(4);
        *(.text)           /* .text sections (code) */
        *(.text*)          /* .text* sections (code) */
        *(.glue_7)         /* ARM-to-Thumb glue code */
        *(.glue_7t)        /* Thumb-to-ARM glue code */
        *(.eh_frame)

        KEEP(*(.init))
        KEEP(*(.fini))

        . = ALIGN(4);
        _etext = .;        /* End of text section */
    } >FLASH

    /* Read-only data */
    .rodata :
    {
        . = ALIGN(4);
        *(.rodata)         /* .rodata sections (constants, strings, etc.) */
        *(.rodata*)        /* .rodata* sections */
        . = ALIGN(4);
    } >FLASH

    /* ARM exception table */
    .ARM.extab :
    {
        *(.ARM.extab* .gnu.linkonce.armextab.*)
    } >FLASH

    .ARM :
    {
        __exidx_start = .;
        *(.ARM.exidx*)
        __exidx_end = .;
    } >FLASH

    /* Constructors */
    .preinit_array :
    {
        PROVIDE_HIDDEN(__preinit_array_start = .);
        KEEP(*(.preinit_array*))
        PROVIDE_HIDDEN(__preinit_array_end = .);
    } >FLASH

    .init_array :
    {
        PROVIDE_HIDDEN(__init_array_start = .);
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array*))
        PROVIDE_HIDDEN(__init_array_end = .);
    } >FLASH

    .fini_array :
    {
        PROVIDE_HIDDEN(__fini_array_start = .);
        KEEP(*(SORT(.fini_array.*)))
        KEEP(*(.fini_array*))
        PROVIDE_HIDDEN(__fini_array_end = .);
    } >FLASH

    /* Initialized data section (copied from Flash to RAM at startup) */
    _sidata = LOADADDR(.data);

    .data :
    {
        . = ALIGN(4);
        _sdata = .;        /* Start of initialized data in RAM */
        *(.data)           /* .data sections */
        *(.data*)          /* .data* sections */

        . = ALIGN(4);
        _edata = .;        /* End of initialized data in RAM */
    } >RAM AT> FLASH

    /* Uninitialized data section (BSS - zeroed at startup) */
    . = ALIGN(4);
    .bss :
    {
        _sbss = .;         /* Start of BSS in RAM */
        __bss_start__ = _sbss;
        *(.bss)
        *(.bss*)
        *(COMMON)

        . = ALIGN(4);
        _ebss = .;         /* End of BSS in RAM */
        __bss_end__ = _ebss;
    } >RAM

    /* User heap and stack section */
    ._user_heap_stack :
    {
        . = ALIGN(8);
        PROVIDE(end = .);
        PROVIDE(_end = .);
        . = . + _Min_Heap_Size;
        . = . + _Min_Stack_Size;
        . = ALIGN(8);
    } >RAM

    /* Discard debug sections from libraries */
    /DISCARD/ :
    {
        libc.a(*)
        libm.a(*)
        libgcc.a(*)
    }

    /* ARM attributes */
    .ARM.attributes 0 : { *(.ARM.attributes) }
}
