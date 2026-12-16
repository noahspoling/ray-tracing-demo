#ifndef RT_OUTPUT_IMAGE
#define RT_OUTPUT_IMAGE

#include <stdbool.h>
#include <stdio.h>

#include "rt_color.h"

typedef enum RT_ImageType {
    PPM,
} RT_ImageType;

typedef struct RT_Image {
    int       width;
    int       height;
    RT_Color *pixels;
} RT_Image;

// Write to a stream that is already open (stdout, a file, a pipe)
bool RT_Image_write(const RT_Image *image, RT_ImageType type, FILE *out);

// Open path, write, close. This is the one most callers want.
bool RT_Image_save (const RT_Image *image, RT_ImageType type, const char *path);

#endif // RT_OUTPUT_IMAGE
