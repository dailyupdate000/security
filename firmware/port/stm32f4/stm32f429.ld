/* stm32f429.ld -- linker script for GCC / clang / zig builds.
 * Code in flash sectors 0..10 (896 KB). Sector 11 (0x080E0000, 128 KB) holds
 * the saved phone numbers (hal_f429.c), so it is left out here. Works with
 * 1 MB and 2 MB parts (STM32F429VG / VI). RAM: the 192 KB of SRAM1..3
 * (the 64 KB CCM RAM is not used: the DMA cannot reach it).
 * stm32f429.ld —— GCC / clang / zig 的链接脚本。
 * 代码放在闪存扇区 0..10（896 KB）。扇区 11（0x080E0000，128 KB）保存电话号码（hal_f429.c），所以这里不使用。
 * 适用于 1 MB 和 2 MB 型号（STM32F429VG / VI）。RAM：SRAM1..3 共 192 KB（不用 64 KB 的 CCM，DMA 访问不到它）。 */
ENTRY(Reset_Handler)
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 896K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 192K
}
_estack = ORIGIN(RAM) + LENGTH(RAM);
_min_stack = 0x2000;

SECTIONS
{
    .isr_vector : { KEEP(*(.isr_vector)) } > FLASH
    .text : { *(.text*) *(.rodata*) . = ALIGN(4); } > FLASH
    .ARM.exidx : { *(.ARM.exidx*) } > FLASH
    _sidata = LOADADDR(.data);
    .data : { . = ALIGN(4); _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT > FLASH
    .bss (NOLOAD) : { . = ALIGN(4); _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > RAM
    ASSERT(_ebss + _min_stack <= _estack, "RAM: not enough room for the stack")
    /DISCARD/ : { *(.ARM.attributes) *(.comment) }
}
