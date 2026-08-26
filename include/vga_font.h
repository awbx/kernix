/* include/vga_font.h -- built-in 8x8 text-mode font. */

#ifndef VGA_FONT_H
# define VGA_FONT_H

# include "types.h"

# define VGA_FONT_GLYPHS 256

extern const u8 g_vga_font_8x8[VGA_FONT_GLYPHS * 8];

#endif
