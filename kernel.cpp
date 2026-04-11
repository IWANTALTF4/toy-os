/* kernel.cpp - 极简 32 位 C++ 内核 */

static void k_print(const char* str) {
    volatile unsigned short* video_memory = (volatile unsigned short*)0xB8000;
    for (int i = 0; str[i] != '\0'; i++) {
        video_memory[i] = (unsigned short)str[i] | (unsigned short)0x0F << 8;
    }
}

extern "C" void kernel_main() {
    k_print("Kernel Initialized Successfully! Hello from C++ kernel.");
    while (true) {
        __asm__ volatile ("hlt");
    }
}

// 入口桩：放在 .text.entry 段，虚拟地址为 0x001000
extern "C" void kernel_entry() __attribute__((section(".text.entry")));

extern "C" void kernel_entry() {
    kernel_main();
}

