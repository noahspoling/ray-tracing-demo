#ifndef RT_COLOR_H
#define RT_COLOR_H

#include <stdio.h>

#include "vector_math.h"
#include "assert.h"
#include "except.h"


// typedef enum ColorFormatType {
//     COLOR_FOR_PACKED,
//     COLOR_FORMAT_PLANNAR
// }


typedef Vector3 RT_Color;

// Write one pixel as a "R G B" line (0-255 each) in PPM P3 text format.
// Components are x = red, y = green, z = blue, each in [0, 1].
void write_color(FILE *out, RT_Color pixel_color);

#endif // RT_COLOR_H