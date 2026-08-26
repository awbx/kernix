/* include/vga.h -- interface between the kernel and the screen. */

#ifndef VGA_H
# define VGA_H

# include "types.h"

# define VGA_WIDTH  80
# define VGA_HEIGHT 25

enum e_vga_color
{
    VGA_COLOR_BLACK = 0,
    VGA_COLOR_BLUE,
    VGA_COLOR_GREEN,
    VGA_COLOR_CYAN,
    VGA_COLOR_RED,
    VGA_COLOR_MAGENTA,
    VGA_COLOR_BROWN,
    VGA_COLOR_LIGHT_GREY,
    VGA_COLOR_DARK_GREY,
    VGA_COLOR_LIGHT_BLUE,
    VGA_COLOR_LIGHT_GREEN,
    VGA_COLOR_LIGHT_CYAN,
    VGA_COLOR_LIGHT_RED,
    VGA_COLOR_LIGHT_MAGENTA,
    VGA_COLOR_LIGHT_BROWN,
    VGA_COLOR_WHITE
};

u8      terminal_make_color(enum e_vga_color fg, enum e_vga_color bg);

void    terminal_init(void);
void    terminal_clear(void);
void    terminal_set_color(u8 color);
u8      terminal_get_color(void);

void    terminal_putchar(char c);
void    terminal_write(const char *s, size_t n);
void    terminal_puts(const char *s);

void    terminal_set_cursor(size_t row, size_t column);
void    terminal_show_cursor(void);
void    terminal_hide_cursor(void);

/* Draw one cell without moving the cursor, for direct screen addressing. */
void    terminal_putentryat(char c, u8 color, size_t x, size_t y);

#endif
