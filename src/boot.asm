; src/boot.asm
BITS 32

; Multiboot 1 constants
MBALIGN  equ 1 << 0
MEMINFO  equ 1 << 1
FLAGS    equ MBALIGN | MEMINFO
MAGIC    equ 0x1BADB002
CHECKSUM equ -(MAGIC + FLAGS)

; GRUB searches for this header near the beginning of the kernel.
section .multiboot
align 4
    dd MAGIC
    dd FLAGS
    dd CHECKSUM

; Reserve a 16 KiB stack.
section .bss
align 16

stack_bottom:
    resb 16384
stack_top:

; Kernel entry point
section .text
global _start
extern kernel_main

_start:
    ; Use the top of our stack.
    mov esp, stack_top
    mov ebp, esp

    ; GRUB provides:
    ; EAX = Multiboot bootloader magic
    ; EBX = address of Multiboot information structure
    ;
    ; Pass them to kernel_main using the 32-bit C calling convention.
    push ebx
    push eax
    call kernel_main

    ; Remove the two arguments if kernel_main returns.
    add esp, 8

.hang:
    cli
    hlt
    jmp .hang