/* include/demo.h -- screen colour tests. */

#ifndef DEMO_H
# define DEMO_H

# include "types.h"

/* Paint every one of the 16 VGA colours as a labelled block. */
void    demo_color_bar(size_t row);

/* Animate a colour-cycling pyramid bouncing across the screen. Never returns. */
void    demo_pyramid(size_t top_row);

#endif
