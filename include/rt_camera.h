#ifndef RT_CAMERA_H
#define RT_CAMERA_H

#include "rt_core.h"

#define MOVE_SPEED       2.0f   // world units per second
#define LOOK_SENSITIVITY 0.005f // radians per pixel of mouse drag
#define PITCH_LIMIT      1.55f  // just short of straight up/down

typedef struct RT_Camera {
    double  aspect_ratio;  // Ratio of image width to height
    int     image_width;   // Render image width in pixels
    int     image_height;  // Render image height in pixels
    float   yaw;           // radians, 0 looks down -Z, positive turns right
    float   pitch;         // radians, positive looks up
    Vector3 center;        // Center of the camera
    Vector3 pixel00_loc;   // Location of pixel 0, 0
    Vector3 pixel_delta_u; // Offset to pixel to the right
    Vector3 pixel_delta_v; // Offset to pixel below
} RT_Camera;

void     Camera_initialize        (RT_Camera *camera);
Vector3  Camera_forward           (const RT_Camera *camera);
void     Camera_update            (RT_Camera            *camera,
                                   const struct fenster *fenster,
                                   float                 dt,
                                   int                  *last_x,
                                   int                  *last_y,
                                   bool                 *dragging);
void     Camera_render_ppm        (const RT_HittableList *world, RT_Camera *camera, FILE *out, FILE *log);
void     Camera_render_framebuffer(RT_Camera             *camera,
                                   const struct fenster  *fenster,
                                   const RT_HittableList *world);
RT_Color Camera_ray_color         (RT_Ray r, const RT_HittableList *world);

#endif // RT_CAMERA_H