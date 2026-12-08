/* src/vga.c -- VGA text-mode screen driver. */

#include "vga.h"
#include "libft.h"
#include "io.h"
#include "vga_font.h"

#define VGA_BUFFER      ((volatile t_vga_cell *)0xB8000)
#define VGA_CRTC_INDEX  0x3D4
#define VGA_CRTC_DATA   0x3D5
#define VGA_ATTR_INDEX  0x3C0
#define VGA_ATTR_READ   0x3C1
#define VGA_INPUT_STATUS 0x3DA
#define VGA_SEQ_INDEX   0x3C4
#define VGA_SEQ_DATA    0x3C5
#define VGA_GC_INDEX    0x3CE
#define VGA_GC_DATA     0x3CF

/* Plane 2 is mapped here while a font is being uploaded. */
#define VGA_PLANE2      ((volatile u8 *)0xA0000)
/* The hardware reserves 32 bytes per glyph whatever the font height. */
#define VGA_GLYPH_STRIDE 32

/*
 * One character cell as the hardware stores it: the code point in the low
 * byte, the attribute (foreground | background << 4) in the high byte. x86 is
 * little-endian, so the struct lays out exactly like that pair.
 */
typedef struct s_vga_cell
{
    u8 c;
    u8 color;
}   t_vga_cell;

_Static_assert(sizeof(t_vga_cell) == 2, "a VGA cell is exactly two bytes");

static volatile t_vga_cell *g_buffer = VGA_BUFFER;
static size_t               g_row;
static size_t               g_column;
static u8                   g_color;

u8 terminal_make_color(enum e_vga_color fg, enum e_vga_color bg)
{
    return (u8)fg | (u8)((u8)bg << 4);
}

static t_vga_cell vga_cell(char c, u8 color)
{
    return (t_vga_cell){ (u8)c, color };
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
        g_buffer[i] = vga_cell(' ', g_color);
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

static void seq_write(u8 index, u8 value)
{
    outb(VGA_SEQ_INDEX, index);
    outb(VGA_SEQ_DATA, value);
}

static void gc_write(u8 index, u8 value)
{
    outb(VGA_GC_INDEX, index);
    outb(VGA_GC_DATA, value);
}

/*
 * Glyph bitmaps live in plane 2, which text mode normally hides: reads and
 * writes to 0xB8000 are steered to planes 0 and 1 (character and attribute) by
 * odd/even addressing. To reach plane 2 we switch the sequencer and graphics
 * controller into a flat mode, copy the font in, then put them back.
 */
static void vga_load_font(const u8 *font, u8 height)
{
    volatile u8 *plane;
    size_t       glyph;
    size_t       line;

    /* Address plane 2 linearly at 0xA0000. */
    seq_write(0x00, 0x01);  /* synchronous reset                     */
    seq_write(0x02, 0x04);  /* map mask: write to plane 2 only        */
    seq_write(0x04, 0x07);  /* memory mode: sequential, no odd/even   */
    seq_write(0x00, 0x03);  /* end reset                              */
    gc_write(0x04, 0x02);   /* read map select: plane 2               */
    gc_write(0x05, 0x00);   /* write mode 0, no odd/even              */
    gc_write(0x06, 0x04);   /* map 0xA0000-0xAFFFF, alphanumeric      */

    plane = VGA_PLANE2;
    glyph = 0;
    while (glyph < VGA_FONT_GLYPHS)
    {
        line = 0;
        while (line < height)
        {
            plane[glyph * VGA_GLYPH_STRIDE + line] = font[glyph * height + line];
            line++;
        }
        /* Blank the padding so a taller previous font leaves no residue. */
        while (line < VGA_GLYPH_STRIDE)
            plane[glyph * VGA_GLYPH_STRIDE + line++] = 0;
        glyph++;
    }

    /* Back to normal text-mode addressing. */
    seq_write(0x00, 0x01);
    seq_write(0x02, 0x03);  /* map mask: planes 0 and 1               */
    seq_write(0x04, 0x03);  /* memory mode: odd/even                  */
    seq_write(0x00, 0x03);
    gc_write(0x04, 0x00);   /* read map select: plane 0               */
    gc_write(0x05, 0x10);   /* odd/even mode                          */
    gc_write(0x06, 0x0E);   /* map 0xB8000-0xBFFFF, alphanumeric      */
}

/*
 * The CRTC scans a fixed 400 lines, so shrinking the character cell is what
 * adds rows: 16 scanlines gives 25 rows, 8 gives 50.
 */
static void vga_set_char_height(u8 height)
{
    u8 max_scan_line;

    outb(VGA_CRTC_INDEX, 0x09);
    max_scan_line = inb(VGA_CRTC_DATA);
    max_scan_line = (max_scan_line & 0xE0) | (u8)(height - 1);
    outb(VGA_CRTC_DATA, max_scan_line);
}

void terminal_init(void)
{
    vga_disable_blink();
    if (VGA_FONT_HEIGHT == 8)
    {
        /* The BIOS only left us an 8x16 font, so supply our own. */
        vga_load_font(g_vga_font_8x8, 8);
        vga_set_char_height(8);
    }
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
    outb(VGA_CRTC_DATA, VGA_FONT_HEIGHT - 2);
    outb(VGA_CRTC_INDEX, 0x0B);
    outb(VGA_CRTC_DATA, VGA_FONT_HEIGHT - 1);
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
    g_buffer[y * VGA_WIDTH + x] = vga_cell(c, color);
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
        g_buffer[i] = vga_cell(' ', g_color);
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
        g_buffer[g_row * VGA_WIDTH + g_column] = vga_cell(' ', g_color);
        vga_update_cursor();
        return;
    }
    g_buffer[g_row * VGA_WIDTH + g_column] = vga_cell(c, g_color);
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
