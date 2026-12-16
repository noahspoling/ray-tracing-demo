#ifdef RENDER_H
#define RENDER_H

#include "rt_color.h"
#include "rt_hittable_list.h"
#include "rt_camera.h"

typedef enum RT_ImageType {
    PPM,
}   RT_ImageType;

typedef struct RT_Image {
    int       width;
    int       height;
    RT_Color *pixels;
} RT_Image;

RT_Color ray_color(RT_Ray r, const RT_HittableList *world);
void     render_image() {

}
void     render   (const RT_Camera *camera, const RT_HittableList *world, Image *out);

#endif // RENDER_H