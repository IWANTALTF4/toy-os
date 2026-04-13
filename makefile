# 定义工具链路径
# 编译参数
# -ffreestanding: 裸机环境
# -fno-rtti/exceptions: 禁用 C++ 运行时特性
# 链接参数
# -Ttext 0x100000: 内核加载到 1MB 处
# -z max-page-size: 确保头信息在文件靠前的位置
# 目标文件
# 默认指令
CC = i686-elf-g++
LD = i686-elf-ld
NASM = nasm
QEMU = qemu-system-i386

CXXFLAGS = -m32 -ffreestanding -fno-stack-protector -fno-rtti -fno-exceptions -Wall -O2 \
           -mno-80387 -mno-fp-ret-in-387
LDFLAGS = -m elf_i386 -T linker.ld

BOOT_BIN   = boot.bin
KERNEL_ELF = kernel.elf
KERNEL_BIN = kernel.bin
IMAGE      = os-image.bin

all: $(IMAGE)

# 编译 C++ 内核
kernel.o: kernel.cpp
	$(CC) $(CXXFLAGS) -c $< -o $@

$(KERNEL_ELF): kernel.o linker.ld
	$(LD) $(LDFLAGS) -o $@ kernel.o

# 从 ELF 抽取纯二进制段，加载地址从 0x001000 开始
$(KERNEL_BIN): $(KERNEL_ELF)
	i686-elf-objcopy -O binary $(KERNEL_ELF) $(KERNEL_BIN)

# 生成 512 字节的引导扇区
$(BOOT_BIN): boot.asm
	$(NASM) -f bin $< -o $@

# 拼成裸磁盘镜像：MBR(boot.bin) + kernel.bin
$(IMAGE): $(BOOT_BIN) $(KERNEL_BIN)
	cat $(BOOT_BIN) $(KERNEL_BIN) > $(IMAGE)

run: $(IMAGE)
	$(QEMU) -drive format=raw,file=$(IMAGE)

clean:
	rm -f *.o $(KERNEL_ELF) $(KERNEL_BIN) $(BOOT_BIN) $(IMAGE)