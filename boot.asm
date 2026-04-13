; boot.asm - BIOS 引导扇区：实模式启动、读盘、进入保护模式并跳到 C++ 内核

org 0x7C00
bits 16

; 1. 实模式下设置段寄存器和栈
; 2. 用 BIOS int 13h 从磁盘读若干扇区到 0x0000:0x1000
; 3. 设置 GDT，切换到 32 位保护模式
; 4. 跳转到 0x001000（物理地址），那里是内核入口 kernel_entry

start:
    cli

    ; 设置段寄存器
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00

    ; 保存启动驱动器编号（BIOS 通过 dl 传入）
    mov [boot_drive], dl

    ; --------------------------------------
    ; 读盘：把后面的内核扇区读到 0x0000:0x1000
    ; 当前 kernel.bin 只有一个扇区大小，al=1 即可；
    ; 后续内核变大时，把 al 改成合适的扇区数即可。
    ; --------------------------------------
    mov ax, 0x0000
    mov es, ax
    mov bx, 0x1000          ; 目标地址 = 0x0000:0x1000

    mov ah, 0x02            ; BIOS 功能号：读扇区
    mov al, 4               ; 读 3 个扇区（512 字节）
    mov ch, 0x00            ; 柱面 0
    mov dh, 0x00            ; 磁头 0
    mov cl, 0x02            ; 从第 2 扇区开始（第 1 扇区是 boot 自己）
    mov dl, [boot_drive]    ; 驱动器号
    int 0x13
    jc disk_error           ; 出错就死循环

    ; --------------------------------------
    ; 切换到 32 位保护模式
    ; --------------------------------------
    cli
    lgdt [gdt_descriptor]

    mov eax, cr0
    or eax, 0x1             ; 置位 PE 标志
    mov cr0, eax

    jmp CODE_SEG:protected_mode

; --------------------------------------
; 32 位代码区
; --------------------------------------
bits 32
protected_mode:
    ; 重新设置段寄存器
    mov ax, DATA_SEG
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax

    mov esp, 0x90000        ; 简单设置一个栈

    ; 直接跳到内核入口物理地址 0x001000
    ; 对应 linker.ld 里把 kernel_entry 放在 0x001000
    jmp 0x001000

disk_error:
    hlt
    jmp disk_error

; --------------------------------------
; GDT
; --------------------------------------
align 8
gdt_start:

gdt_null:                   ; 空描述符
    dd 0
    dd 0

gdt_code:                   ; 代码段描述符
    dw 0xffff               ; limit 0..15
    dw 0x0000               ; base 0..15
    db 0x00                 ; base 16..23
    db 10011010b            ; 代码段, present, ring 0
    db 11001111b            ; 粒度 4KB, 32bit, limit 16..19
    db 0x00                 ; base 24..31

gdt_data:                   ; 数据段描述符
    dw 0xffff
    dw 0x0000
    db 0x00
    db 10010010b            ; 数据段, present, ring 0
    db 11001111b
    db 0x00

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

boot_drive db 0

; --------------------------------------
; MBR 结尾标志
; --------------------------------------
times 510-($-$$) db 0
dw 0xAA55