/*============================================================================
 *  s32k3xx_flash.ld  -  GNU ld script for NXP S32K3xx (Cortex-M7, CM7_0)
 *
 *  Sizes come from make/device/<device>.mk via  -Wl,--defsym,NAME=VALUE :
 *     __PFLASH_SIZE   usable program flash from 0x00400000
 *     __DTCM_SIZE     data TCM at 0x20000000  (.data/.bss/heap/stack)
 *     __SRAM_SIZE     system SRAM at 0x20400000 (section ".sram")
 *
 *  Layout of program flash:
 *     0x00400000  .boot_header   Image Vector Table (must be exactly here)
 *     0x00401000  .isr_vector    CM7_0 vector table (address stored in IVT)
 *     ...         .text/.rodata/init arrays/.data load image
 *===========================================================================*/

ENTRY(Reset_Handler)

MEMORY
{
    PFLASH (rx)  : ORIGIN = 0x00400000, LENGTH = __PFLASH_SIZE
    ITCM   (rwx) : ORIGIN = 0x00000000, LENGTH = 64K
    DTCM   (rw)  : ORIGIN = 0x20000000, LENGTH = __DTCM_SIZE
    SRAM   (rw)  : ORIGIN = 0x20400000, LENGTH = __SRAM_SIZE
}

/* Regions initialised for ECC by Reset_Handler (64-bit writes) */
__DTCM_START = ORIGIN(DTCM);
__DTCM_END   = ORIGIN(DTCM) + LENGTH(DTCM);
__SRAM_START = ORIGIN(SRAM);
__SRAM_END   = ORIGIN(SRAM) + LENGTH(SRAM);

/* Stack at top of DTCM (full-descending, 8-byte aligned) */
_estack = __DTCM_END;

_Min_Heap_Size  = 0x1000;   /* 4 KiB */
_Min_Stack_Size = 0x2000;   /* 8 KiB */

SECTIONS
{
    /* Image Vector Table - SBAF looks for it at the start of PFLASH */
    .boot_header :
    {
        KEEP(*(.boot_header))
    } > PFLASH

    /* Vector table: VTOR needs alignment >= table size (1 KiB);
     * 4 KiB keeps it on its own flash page like the NXP RTD layout. */
    .isr_vector :
    {
        . = ALIGN(4096);
        g_vector_table_start = .;
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } > PFLASH

    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text*)
        *(.glue_7)
        *(.glue_7t)
        *(.eh_frame)
        KEEP(*(.init))
        KEEP(*(.fini))
        . = ALIGN(4);
        _etext = .;
    } > PFLASH

    .rodata :
    {
        . = ALIGN(4);
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
    } > PFLASH

    .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } > PFLASH
    .ARM :
    {
        __exidx_start = .;
        *(.ARM.exidx*)
        __exidx_end = .;
    } > PFLASH

    .preinit_array :
    {
        PROVIDE_HIDDEN(__preinit_array_start = .);
        KEEP(*(.preinit_array*))
        PROVIDE_HIDDEN(__preinit_array_end = .);
    } > PFLASH

    .init_array :
    {
        PROVIDE_HIDDEN(__init_array_start = .);
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array*))
        PROVIDE_HIDDEN(__init_array_end = .);
    } > PFLASH

    .fini_array :
    {
        PROVIDE_HIDDEN(__fini_array_start = .);
        KEEP(*(SORT(.fini_array.*)))
        KEEP(*(.fini_array*))
        PROVIDE_HIDDEN(__fini_array_end = .);
    } > PFLASH

    _sidata = LOADADDR(.data);

    .data :
    {
        . = ALIGN(8);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(8);
        _edata = .;
    } > DTCM AT> PFLASH

    .bss (NOLOAD) :
    {
        . = ALIGN(8);
        _sbss = .;
        __bss_start__ = _sbss;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(8);
        _ebss = .;
        __bss_end__ = _ebss;
    } > DTCM

    /* Heap after .bss, stack reserved up to the top of DTCM */
    ._user_heap_stack (NOLOAD) :
    {
        . = ALIGN(8);
        PROVIDE(end = .);
        PROVIDE(_end = .);
        . = . + _Min_Heap_Size;
        . = . + _Min_Stack_Size;
        . = ALIGN(8);
    } > DTCM

    /* Large buffers:  uint8_t buf[N] __attribute__((section(".sram")));
     * Zero-initialised by the ECC init in Reset_Handler.                    */
    .sram (NOLOAD) :
    {
        . = ALIGN(8);
        *(.sram)
        *(.sram*)
        . = ALIGN(8);
    } > SRAM

    .ARM.attributes 0 : { *(.ARM.attributes) }
}
