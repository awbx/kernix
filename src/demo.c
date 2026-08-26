/* src/demo.c -- colour tests for the screen interface. */

#include "demo.h"
#include "vga.h"

/* Scale with the screen: 8 rows tall at 80x25, 16 at 80x50. */
#define PYRAMID_HEIGHT  (VGA_HEIGHT / 3)
#define PYRAMID_WIDTH   (PYRAMID_HEIGHT * 2 - 1)

_Static_assert(PYRAMID_WIDTH <= VGA_WIDTH, "pyramid is wider than the screen");
#define DEMO_DELAY      2000000

/* Every colour except black, so each block is visible against the screen. */
static const u8 g_palette[] = {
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

#define PALETTE_SIZE (sizeof(g_palette) / sizeof(g_palette[0]))

/* No timer yet, so pace the animation with a busy loop. */
static void demo_sleep(void)
{
    volatile u32 i;

    i = 0;
    while (i < DEMO_DELAY)
        i++;
}

/* Pick a foreground that stays readable on top of `bg`. */
static u8 readable_on(enum e_vga_color bg)
{
    if (bg == VGA_COLOR_LIGHT_GREY || bg == VGA_COLOR_CYAN || bg >= VGA_COLOR_DARK_GREY)
        return terminal_make_color(VGA_COLOR_BLACK, bg);
    return terminal_make_color(VGA_COLOR_WHITE, bg);
}

void demo_color_bar(size_t row)
{
    static const char   digits[] = "0123456789ABCDEF";
    size_t              i;
    size_t              x;
    u8                  color;

    i = 0;
    while (i < 16)
    {
        color = readable_on((enum e_vga_color)i);
        x = 0;
        while (x < 5)
        {
            terminal_putentryat(x == 2 ? digits[i] : ' ', color, i * 5 + x, row);
            x++;
        }
        i++;
    }
}

/*
 * Paint the whole band in one pass: every cell is written exactly once per
 * frame, so there is no blank gap between erasing and redrawing.
 */
static void pyramid_paint(size_t left, size_t top_row, size_t frame)
{
    size_t  row;
    size_t  half;
    size_t  x;
    u8      color;
    u8      background;

    background = terminal_make_color(VGA_COLOR_BLACK, VGA_COLOR_BLACK);
    row = 0;
    while (row < PYRAMID_HEIGHT)
    {
        /* Row `row` is 2*row+1 wide and centred under the apex. */
        half = PYRAMID_HEIGHT - 1 - row;
        color = terminal_make_color(VGA_COLOR_BLACK,
            (enum e_vga_color)g_palette[(row + frame) % PALETTE_SIZE]);
        x = 0;
        while (x < VGA_WIDTH)
        {
            if (x >= left + half && x < left + half + 2 * row + 1)
                terminal_putentryat(' ', color, x, top_row + row);
            else
                terminal_putentryat(' ', background, x, top_row + row);
            x++;
        }
        row++;
    }
}

void demo_pyramid(size_t top_row)
{
    size_t  left;
    size_t  frame;
    bool    going_right;

    terminal_hide_cursor();
    left = 0;
    frame = 0;
    going_right = true;
    while (true)
    {
        pyramid_paint(left, top_row, frame);
        demo_sleep();

        /* Bounce off both edges of the screen. */
        if (going_right)
        {
            if (left + PYRAMID_WIDTH < VGA_WIDTH)
                left++;
            else
                going_right = false;
        }
        else
        {
            if (left > 0)
                left--;
            else
                going_right = true;
        }
        frame++;
    }
}
