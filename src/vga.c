/* src/vga.c -- VGA text-mode screen driver. */

#include "vga.h"
#include "libft.h"
#include "io.h"

#define VGA_BUFFER      ((volatile u16 *)0xB8000)
#define VGA_CRTC_INDEX  0x3D4
#define VGA_CRTC_DATA   0x3D5
#define VGA_ATTR_INDEX  0x3C0
#define VGA_ATTR_READ   0x3C1
#define VGA_INPUT_STATUS 0x3DA

static volatile u16 *g_buffer = VGA_BUFFER;
static size_t        g_row;
static size_t        g_column;
static u8            g_color;

u8 terminal_make_color(enum e_vga_color fg, enum e_vga_color bg)
{
    return (u8)fg | (u8)((u8)bg << 4);
}

static u16 vga_entry(char c, u8 color)
{
    return (u16)(u8)c | (u16)((u16)color << 8);
}

/* Move the hardware cursor to the current position. */
static void vga_update_cursor(void)
{
    u16 offset;

    offset = (u16)(g_row * VGA_WIDTH + g_column);
    outb(VGA_CRTC_INDEX, 0x0F);
    outb(VGA_CRTC_DATA, (u8)(offset & 0xFF));
    outb(VGA_CRTC_INDEX, 0x0E);
    outb(VGA_CRTC_DATA, (u8)((offset >> 8) & 0xFF));
}

void terminal_clear(void)
{
    size_t i;

    i = 0;
    while (i < VGA_WIDTH * VGA_HEIGHT)
    {
        g_buffer[i] = vga_entry(' ', g_color);
        i++;
    }
    g_row = 0;
    g_column = 0;
    vga_update_cursor();
}

/*
 * By default bit 7 of a cell's attribute byte means "blink", which leaves only
 * 8 usable background colours. Clearing bit 3 of the Attribute Mode Control
 * register turns that bit into background intensity, giving all 16.
 */
static void vga_disable_blink(void)
{
    u8 mode;

    /* Reading the input status register resets the attribute address flip-flop. */
    (void)inb(VGA_INPUT_STATUS);
    /* Bit 5 keeps the palette enabled while we address the register. */
    outb(VGA_ATTR_INDEX, 0x10 | 0x20);
    mode = inb(VGA_ATTR_READ);

    (void)inb(VGA_INPUT_STATUS);
    outb(VGA_ATTR_INDEX, 0x10 | 0x20);
    outb(VGA_ATTR_INDEX, mode & (u8)~0x08);

    /* Re-enable video output. */
    (void)inb(VGA_INPUT_STATUS);
    outb(VGA_ATTR_INDEX, 0x20);
}

void terminal_init(void)
{
    vga_disable_blink();
    g_color = terminal_make_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    terminal_clear();
}

void terminal_set_color(u8 color)
{
    g_color = color;
}

u8 terminal_get_color(void)
{
    return g_color;
}

void terminal_set_cursor(size_t row, size_t column)
{
    if (row >= VGA_HEIGHT || column >= VGA_WIDTH)
        return;
    g_row = row;
    g_column = column;
    vga_update_cursor();
}

void terminal_show_cursor(void)
{
    /* Cursor scanline start register: clearing bit 5 turns the cursor on. */
    outb(VGA_CRTC_INDEX, 0x0A);
    outb(VGA_CRTC_DATA, 14);
    outb(VGA_CRTC_INDEX, 0x0B);
    outb(VGA_CRTC_DATA, 15);
    vga_update_cursor();
}

void terminal_hide_cursor(void)
{
    outb(VGA_CRTC_INDEX, 0x0A);
    outb(VGA_CRTC_DATA, 0x20);
}

void terminal_putentryat(char c, u8 color, size_t x, size_t y)
{
    if (x >= VGA_WIDTH || y >= VGA_HEIGHT)
        return;
    g_buffer[y * VGA_WIDTH + x] = vga_entry(c, color);
}

/* Shift every line up by one and blank the last one. */
static void terminal_scroll(void)
{
    size_t i;

    i = 0;
    while (i < (VGA_HEIGHT - 1) * VGA_WIDTH)
    {
        g_buffer[i] = g_buffer[i + VGA_WIDTH];
        i++;
    }
    while (i < VGA_HEIGHT * VGA_WIDTH)
    {
        g_buffer[i] = vga_entry(' ', g_color);
        i++;
    }
    g_row = VGA_HEIGHT - 1;
}

static void terminal_newline(void)
{
    g_column = 0;
    g_row++;
    if (g_row == VGA_HEIGHT)
        terminal_scroll();
}

void terminal_putchar(char c)
{
    if (c == '\n')
    {
        terminal_newline();
        vga_update_cursor();
        return;
    }
    if (c == '\r')
    {
        g_column = 0;
        vga_update_cursor();
        return;
    }
    if (c == '\t')
    {
        do
            terminal_putchar(' ');
        while (g_column % 4);
        return;
    }
    if (c == '\b')
    {
        if (g_column)
            g_column--;
        g_buffer[g_row * VGA_WIDTH + g_column] = vga_entry(' ', g_color);
        vga_update_cursor();
        return;
    }
    g_buffer[g_row * VGA_WIDTH + g_column] = vga_entry(c, g_color);
    g_column++;
    if (g_column == VGA_WIDTH)
        terminal_newline();
    vga_update_cursor();
}

void terminal_write(const char *s, size_t n)
{
    size_t i;

    i = 0;
    while (i < n)
        terminal_putchar(s[i++]);
}

void terminal_puts(const char *s)
{
    terminal_write(s, strlen(s));
}
