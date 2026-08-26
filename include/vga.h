/* include/vga.h -- interface between the kernel and the screen. */

#ifndef VGA_H
# define VGA_H

# include "types.h"

/*
 * Screen geometry. Override from the Makefile with -DVGA_WIDTH / -DVGA_HEIGHT.
 *
 * The CRTC keeps scanning 720x400 pixels, so the geometry is really a choice of
 * font cell: 80 columns of 9-pixel-wide cells, and 400 / VGA_FONT_HEIGHT rows.
 * 25 rows uses the 8x16 font the BIOS already loaded; 50 rows uses the 8x8 font
 * in vga_font.c. Anything else needs the CRTC timings reprogrammed as well.
 */
# ifndef VGA_WIDTH
#  define VGA_WIDTH  80
# endif

# ifndef VGA_HEIGHT
#  define VGA_HEIGHT 50
# endif

# define VGA_SCANLINES 400

/* A literal, not VGA_SCANLINES / VGA_HEIGHT, so it can be stringified. */
# if VGA_HEIGHT == 50
#  define VGA_FONT_HEIGHT 8
# elif VGA_HEIGHT == 25
#  define VGA_FONT_HEIGHT 16
# else
#  error "VGA_HEIGHT must be 25 (8x16 font) or 50 (8x8 font)"
# endif

_Static_assert(VGA_WIDTH == 80,
    "only 80 columns fit in the 720-pixel line this mode scans");
_Static_assert(VGA_FONT_HEIGHT * VGA_HEIGHT == VGA_SCANLINES,
    "the character cells must exactly fill the 400 scanned lines");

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
