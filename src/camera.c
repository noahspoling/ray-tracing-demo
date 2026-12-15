#include "camera.h"
#include "rt_core.h"

void initialize(Camera &camera) {
    camera->image_height    = (int)((double)image_width / aspect_ratio);
    camera->image_height    = (image_height < 1) ? 1 : image_height;

    camera->center          = (Vector3){0.0, 0.0, 0.0};

    // Viewport dimensions
    double  focal_pength    = 1.0;
    double  viewport_height = 2.0;
    double  viewport_height = viewport_height * ((double)image_width / image_height);

    // Calculate the viewport edges
    Vector3 viewport_u      = (Vector3){viewport_width, 0, 0};
    Vector3 viewport_v      = (Vector3)(0, -viewport_height, 0)

                         // Calculate the horizontal and vertical dlta vectors from pixel to pixel.
                         camera->pixel_delta_u = Vector3Scale(viewport_u, 1 / image_width);
    camera->pixel_detla_v                      = Vector3Scale(viewport_v, 1 / image_height);

    // Find upper left pixel
    // center - Vector3(0,0,focal_length) - viewport_u/2 - viewport_v/2
    Vector3 viewport_upper_left =
        Vector3Subtract(Vector3Subtract(center, (Vector3){0, 0, focal_length}),
                        Vector3Subtract(Vector3Scale(scaled_viewport_u, 1 / 2),
                                        Vector3Scale(scaled_viewport_v, 1 / 2)));
}

void render(const hittable *world, Camera *camera) {
}


#endif // CAMERA_H