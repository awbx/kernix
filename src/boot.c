/* src/boot.c
 *
 * Multiboot header, stack and entry point — written in C instead of assembly.
 */

#include "types.h"

/* Multiboot 1 constants */
#define MULTIBOOT_ALIGN    (1 << 0)
#define MULTIBOOT_MEMINFO  (1 << 1)
#define MULTIBOOT_FLAGS    (MULTIBOOT_ALIGN | MULTIBOOT_MEMINFO)
#define MULTIBOOT_MAGIC    0x1BADB002
#define MULTIBOOT_CHECKSUM (-(MULTIBOOT_MAGIC + MULTIBOOT_FLAGS))

#define STACK_SIZE 16384

void kernel_main(u32 magic, u32 multiboot_info);

/* GRUB searches for this header near the beginning of the kernel.
 * The linker script places .multiboot first. */
struct multiboot_header
{
    u32 magic;
    u32 flags;
    u32 checksum;
};

__attribute__((section(".multiboot"), aligned(4), used))
static const struct multiboot_header multiboot_header = {
    MULTIBOOT_MAGIC,
    MULTIBOOT_FLAGS,
    (u32)MULTIBOOT_CHECKSUM,
};

/* Reserve a 16 KiB stack in .bss. */
__attribute__((aligned(16), used))
static u8 stack[STACK_SIZE];

/* Kernel entry point.
 *
 * `naked` stops GCC from emitting a prologue/epilogue: there is no valid stack
 * yet, so the very first thing we do is point ESP at our own.
 *
 * GRUB provides:
 *   EAX = Multiboot bootloader magic
 *   EBX = address of the Multiboot information structure
 * They are pushed as the arguments of kernel_main (32-bit C calling
 * convention: right to left). If kernel_main returns, halt forever. */
__attribute__((naked, noreturn))
void _start(void)
{
    __asm__ volatile(
        "mov %[stack_top], %%esp\n\t"
        "mov %%esp, %%ebp\n\t"
        "push %%ebx\n\t"
        "push %%eax\n\t"
        "call kernel_main\n\t"
        "add $8, %%esp\n"
        "1:\n\t"
        "cli\n\t"
        "hlt\n\t"
        "jmp 1b"
        :
        : [stack_top] "i"(stack + STACK_SIZE)
    );
}
