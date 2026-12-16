#include <stdio.h>
#include <stdint.h>

#include "mem.h"
#include "str.h"

#include "vector_math.h"
#include "rt_color.h"

int main(void) {
    //Image
    uint16_t image_width = 265;
    uint16_t image_height = 265;
    FILE *out = stdout;
    FILE *err = stderr;

    //Render
    fprintf(out, "P3\n%d %d\n255\n", image_width, image_height);

    for (int j = 0; j < image_height; j++) {
        fprintf(stderr, "\rScanlines remaining: %d ", image_height - j);
        fflush(stderr);
        for (int i = 0; i < image_width; i++) {
            float r = (float)i / (image_width - 1);
            float g = (float)j / (image_height - 1);
            float b = 0.0;
            RT_Color color = { r, g, b };
            write_color(out, color);


            // int ir = (int)(255.999 * r);
            // int ig = (int)(255.999 * g);
            // int ib = (int)(255.999 * b);

            // printf("%d %d %d\n", ir, ig, ib);
        }
    }

    fprintf(stderr, "\rDone.                 \n");
}