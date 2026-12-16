#include "rt_color.h"

void write_color(FILE *out, RT_Color pixel_color) {
    float r     = pixel_color.x;
    float g     = pixel_color.y;
    float b     = pixel_color.z;

    int   rbyte = (int)(255.999 * r);
    int   gbyte = (int)(255.999 * g);
    int   bbyte = (int)(255.999 * b);

    fprintf(out, "%d %d %d\n", rbyte, gbyte, bbyte);
}