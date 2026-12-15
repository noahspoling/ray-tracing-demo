#ifndef CAMERA_H
#define CAMERA_H

#include "rt_core.h"

typedef struct {
    double  aspect_ratio = 1.0; // Ratio of image width to height
    int     image_width  = 100; // Render image width in pixels
    int     image_height = 100; // Render image height in pixels
    Vector3 center;             // Center of the camera
    Vector3 pixel00_loc;        // Location of pixel 0, 0
    Vector3 pixel_delta_u;      // Offset to pixel to the right
    Vector3 pixel_delta_v;      // Offset to pixel below
} Camera;

void  initialize(Camera *camera);
void  render    (const hittable *world);
Color ray_color (Ray r, const HittableList *world);


#endif // CAMERA_H