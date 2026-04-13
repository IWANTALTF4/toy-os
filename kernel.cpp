/* kernel.cpp - 极简 32 位 C++ 内核 */
#include <stdint.h>

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}
static void pic_remap() {
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    outb(0x21, 0x20); // 主 PIC 起始向量 0x20
    outb(0xA1, 0x28); // 从 PIC 起始向量 0x28
    outb(0x21, 0x04);
    outb(0xA1, 0x02);
    outb(0x21, 0x01);
    outb(0xA1, 0x01);

    // IMR 屏蔽位：0=开中断，1=关中断
    outb(0x21, 0b11111101); // 只开 IRQ1 (键盘)
    outb(0xA1, 0xFF);       // 关掉从 PIC 全部 IRQ
}

struct IDTEntry {
    uint16_t offset_low;   // handler 地址低 16 位
    uint16_t selector;     // 代码段选择子
    uint8_t  zero;         // 必须为 0
    uint8_t  type_attr;    // 类型/属性，比如 0x8E
    uint16_t offset_high;  // handler 地址高 16 位
} __attribute__((packed));

struct IDTPointer {
    uint16_t limit; // 表的总字节数 - 1
    uint32_t base;  // idt 数组的起始地址
} __attribute__((packed));

struct InterruptFrame {
    uint32_t ip;
    uint32_t cs;
    uint32_t flags;
    uint32_t sp;
    uint32_t ss;
};

class output{
    private:
        volatile char* video_memory;
        static int currRow;
        static int currCol;

        static const int screenWidth =80;
        static const int screenHeight =25;
    public:
    
        output(){
            video_memory = (volatile char*)0xb8000;
            currRow = 0;
            currCol = 0;
            clean_screen();
        }

        void rollScreen(){
            volatile char* video=video_memory;

            for(int i=0;i<screenHeight-1;i++){
                for(int j=0;j<screenWidth;j++){
                    video[(i*screenWidth+j)*2]=video[((i+1)*screenWidth+j)*2];
                    video[(i*screenWidth+j)*2+1]=video[((i+1)*screenWidth+j)*2+1];
                }
            }

            for(int j=0;j<screenWidth;j++){
                video[((screenHeight-1)*screenWidth+j)*2]=' ';
                video[((screenHeight-1)*screenWidth+j)*2+1]=0x07;
            }
            currRow = screenHeight - 1; // 这里直接放在最后一行更直观
        }

        void print_char(char c){
            volatile char* video;
            if(c=='\n'){
                currRow++;
                currCol=0;
                print_char('>'); 
            }else if(c=='\b'){
                if(currCol>1){
                    currCol--;
                    video=video_memory+(currRow*screenWidth+currCol)*2;
                    *video=' ';
                    *(video+1)=0x07;
                }else if(currRow>0){
                    currRow--;
                    currCol=screenWidth-1;
                    video=video_memory+(currRow*screenWidth+currCol)*2;
                    *video=' ';
                    *(video+1)=0x07;
                }
            }else{
                video=video_memory+(currRow*screenWidth+currCol)*2;
                *video=c;
                *(video+1)=0x07;
                currCol++;
            }
            if (currCol>=screenWidth)
            {
                currRow++;
                currCol=0;
            }
            if (currRow>=screenHeight)
            {
                rollScreen();
            }
            set_hardware_cursor(currRow, currCol);
        }

        void print(const char* str){
            while(*str){
                print_char(*str++);
            }
        }

        void clean_screen(){
            volatile char* video;
            for(int i=0;i<screenWidth*screenHeight;i++){
                video=video_memory+(i*2);
                *video=' ';
                *(video+1)=0x07;
            }
            currRow = 0;
            currCol = 0;
            set_hardware_cursor(currRow, currCol);
        }

        static void set_hardware_cursor(int row, int col) {
            uint16_t pos = row * 80 + col;   // 当前位置在 0..(80*25-1)

            outb(0x3D4, 0x0F);
            outb(0x3D5, (uint8_t)(pos & 0xFF));        // 低 8 位

            outb(0x3D4, 0x0E);
            outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF)); // 高 8 位
        }
};

class input{
    public:
        static char scancode_to_ascii(uint8_t sc) {
            switch (sc) {
                case 0x02: return '1';
                case 0x03: return '2';
                case 0x04: return '3';
                case 0x05: return '4';
                case 0x06: return '5';
                case 0x07: return '6';
                case 0x08: return '7';
                case 0x09: return '8';
                case 0x0A: return '9';
                case 0x0B: return '0';
                case 0x1E: return 'a';
                case 0x30: return 'b';
                case 0x2E: return 'c';
                case 0x20: return 'd';
                case 0x12: return 'e';
                case 0x21: return 'f';
                case 0x22: return 'g';
                case 0x23: return 'h';
                case 0x17: return 'i';
                case 0x24: return 'j';
                case 0x25: return 'k';
                case 0x26: return 'l';
                case 0x32: return 'm';
                case 0x31: return 'n';
                case 0x18: return 'o';
                case 0x19: return 'p';
                case 0x10: return 'q';
                case 0x13: return 'r';
                case 0x1F: return 's';
                case 0x14: return 't';
                case 0x16: return 'u';
                case 0x2F: return 'v';
                case 0x11: return 'w';
                case 0x2D: return 'x';
                case 0x15: return 'y';
                case 0x2C: return 'z';
                case 0x1C: return '\n'; // Enter
                case 0x39: return ' ';
                case 0x0E: return '\b'; 
                default:   return 0;    // 不支持的键先忽略
            }
        }
};

class command{
    public:
        static bool is_helper_command(const char* cmd){
            for(int i=0;i<4;i++){
                if(cmd[i]!= "help"[i]){
                    return false;
                }
            }
            return true;
        }

        static void execute_helper_command(output& out){
            out.print("this a os kernel written in C++ by Zhang Zhixuan,the student of Chongqing University of posts and telecommunications\n");
        }
};

static IDTEntry idt[256];
static IDTPointer idt_ptr;

static inline void set_idt_gate(int n, uint32_t handler) {
    idt[n].offset_low  = handler & 0xFFFF;
    idt[n].selector    = 0x08;      // 你的内核代码段选择子（boot.asm 里的 CODE_SEG 通常是 0x08）
    idt[n].zero        = 0;
    idt[n].type_attr   = 0x8E;      // present, ring0, 32-bit interrupt gate
    idt[n].offset_high = (handler >> 16) & 0xFFFF;
}

static inline void load_idt() {
    idt_ptr.limit = sizeof(idt) - 1;
    idt_ptr.base  = (uint32_t)&idt[0];
    __asm__ volatile ("lidt %0" : : "m"(idt_ptr));
}

// 除零异常处理函数：用 C++ 写，GCC 帮你生成 iret 之类
extern "C" __attribute__((interrupt))
void isr0(InterruptFrame* frame) {
    (void)frame;
    output out;
    out.print("Divide by zero exception!\n");
    while (true) {
        __asm__ volatile ("hlt");
    }
}

//处理输入中断的函数

static char buffer[256];
static int buf_len = 0;
static output* g_out = nullptr;
extern "C" __attribute__((interrupt))
void isr1(InterruptFrame* frame) {
    (void)frame;

    if (!g_out) {
        outb(0x20, 0x20);
        return;
    }

    uint8_t scancode = inb(0x60);

    if (scancode & 0x80) {         // 松键，忽略
        outb(0x20, 0x20);
        return;
    }

    char ch = input::scancode_to_ascii(scancode);
    if (ch) {
        // 立刻在屏幕上显示这个字符
        g_out->print_char(ch);

        // 如果还想保留 buffer，顺便存一下
        if (ch == '\n') {
            buffer[buf_len] = 0;
            buf_len = 0;
            if(command::is_helper_command(buffer)){
                command::execute_helper_command(*g_out);
                buf_len = 0;
            }
        } else if (buf_len < 255) {
            buffer[buf_len++] = ch;
        }
        
    }

    outb(0x20, 0x20);
}

void idt_init() {
    // 先把所有表项清零
    for (int i = 0; i < 256; ++i) {
        idt[i].offset_low  = 0;
        idt[i].selector    = 0;
        idt[i].zero        = 0;
        idt[i].type_attr   = 0;
        idt[i].offset_high = 0;
    }

    // 只设置 0 号（除零异常）的入口为 isr0
    set_idt_gate(0, (uint32_t)isr0);
    set_idt_gate(0x21, (uint32_t)isr1);
    // 加载 IDT
    load_idt();
}

int output::currRow = 0;
int output::currCol = 0;

extern "C" void kernel_main() {
    
    idt_init(); // 初始化 IDT
    pic_remap();  // 如果你加了这个的话

    output out;   // 放 static 更安全，栈不用太纠结
    g_out = &out;
    out.print("this is XUANUIX's kernel\n");
    out.print("Hello, World! This is a simple 32-bit C++ kernel.\n");
    __asm__ volatile ("sti");

    while (true) {
        __asm__ volatile ("hlt");
    }
}

// 入口桩：放在 .text.entry 段，虚拟地址为 0x001000
extern "C" void kernel_entry() __attribute__((section(".text.entry")));

extern "C" void kernel_entry() {
    kernel_main();
}