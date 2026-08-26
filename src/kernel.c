/* src/kernel.c */

#include "types.h"
#include "vga.h"
#include "demo.h"

#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002

/* Turn the geometry macros into a printable string. */
#define STR(x)  #x
#define XSTR(x) STR(x)

void kernel_main(u32 magic, u32 multiboot_info)
{
    (void)multiboot_info;

    terminal_init();

    if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
    {
        terminal_set_color(terminal_make_color(VGA_COLOR_WHITE, VGA_COLOR_RED));
        terminal_puts("error: kernel was not booted by a multiboot loader\n");
        return;
    }

    terminal_set_color(terminal_make_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
    terminal_puts("42\n");
    terminal_set_color(terminal_make_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK));
    terminal_puts("VGA text mode " XSTR(VGA_WIDTH) "x" XSTR(VGA_HEIGHT)
        ", 8x" XSTR(VGA_FONT_HEIGHT) " font\n");

    /* Screen colour tests. Remove these two calls for a bare mandatory kernel. */
    demo_color_bar(3);
    demo_pyramid(5);
}
