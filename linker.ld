OUTPUT_FORMAT("elf32-i386")
OUTPUT_ARCH(i386)
ENTRY(kernel_entry)
SECTIONS
{
    /*
     * 虚拟地址从 0x001000 开始，和 boot.asm 里的 jmp 0x001000 对应。
     * kernel.bin 会在物理 0x001000 处被加载，代码中的绝对地址一致。
     */
    . = 0x001000;

    .text :
    {
        *(.text.entry)
        *(.text*)
        *(.rodata*)
    }

    /DISCARD/ :
    {
        *(.comment)
        *(.eh_frame*)
        *(.note.GNU-stack)
    }
}