#include "rt_output_image.h"
#include "rt_color.h"
#include "vector_math.h"

static int to_byte(float c) {
    return (int)(255.999f * Clamp(c, 0.0f, 1.0f));
}

static bool write_ppm_p3(const RT_Image *image, FILE *out) {
    if (!image || !image->pixels || image->width <= 0 || image->height <= 0)
        return false;
    fprintf(out, "P3\n%d %d\n255\n", image->width, image->height);
    for (int j = 0; j < image->height; j++) {
        for (int i = 0; i < image->width; i++) {
            RT_Color c = image->pixels[(size_t)j * image->width + i];
            fprintf(out, "%d %d %d\n", to_byte(c.x), to_byte(c.y), to_byte(c.z));
        }
    }
    return !ferror(out);
}

bool RT_Image_write(const RT_Image *image, RT_ImageType type, FILE *out) {
    if (!out)
        return false;
    switch (type) {
    case PPM:
        return write_ppm_p3(image, out);
    }
    return false;
}

bool RT_Image_save(const RT_Image *image, RT_ImageType type, const char *path) {
    FILE *out = fopen(path, "w");
    if (!out)
        return false;
    bool written = RT_Image_write(image, type, out);
    return fclose(out) == 0 && written;
}
