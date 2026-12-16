#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <math.h> // Plan to remove this dependency in a practical example for published libraries


#include "mem.h"
#include "str.h"

#include "vector_math.h"
#include "rt_color.h"
#include "rt_ray.h"

float hit_sphere_normal(Vector3 center, float radius, RT_Ray r) {
    Vector3 oc = Vector3Subtract(center, r.origin);
    float a = Vector3LengthSqr(r.direction);
    float h = Vector3DotProduct(r.direction, oc);
    float c = Vector3LengthSqr(oc) - radius * radius;
    float discriminant = h*h - a*c;
    if (discriminant < 0) {
        return -1.0f;
    } else {
        return ( h - sqrt(discriminant)) / a;
    }
}

RT_Color ray_color(RT_Ray r) {
    float t = hit_sphere_normal((Vector3){0,0,-1}, 0.5, r);
    if (t > 0.0f) {
        Vector3 n = Vector3Normalize(Vector3Subtract(Ray_at(r, t), (Vector3){0,0,-1}));
        return (RT_Color){ 0.5f * (n.x + 1.0f), 0.5f * (n.y + 1.0f), 0.5f * (n.z + 1.0f) };
    }
    Vector3 unit_direction = Vector3Normalize(r.direction);
    float a = 0.5f * (unit_direction.y + 1.0f);
    return Vector3Lerp((RT_Color){ 1.0f, 1.0f, 1.0f }, (RT_Color){ 0.5f, 0.7f, 1.0f }, a);
}

int main(void) {
    //Image
    float aspect_ratio = 16.0f / 9.0f;
    int image_width = 400;

    //Get image height
    int image_height = (int)(image_width / aspect_ratio);
    image_height = (image_height < 1) ? 1: image_height;

    // RT_Camera

    float focal_length = 1.0f;
    float viewport_height = 2.0f;
    float viewport_width = viewport_height * ((double)image_width/image_height);
    Vector3 camera_center = { 0.0f, 0.0f, 0.0f };

    //Viewport edges
    Vector3 viewport_u = { viewport_width, 0, 0 };
    Vector3 viewport_v = { 0, -viewport_height, 0 };

    // Pixel delta vectors
    Vector3 pixel_delta_u = Vector3Scale(viewport_u, 1.0f / image_width);
    Vector3 pixel_delta_v = Vector3Scale(viewport_v, 1.0f / image_height);

    //Location of upper left pixel
    //viewport_upper_left = camera_center - vec3(0, 0, focal_length) - viewport_u/2 - viewport_v/2;
    Vector3 viewport_upper_left = Vector3Subtract(camera_center, (Vector3){ 0, 0, focal_length });
    viewport_upper_left = Vector3Subtract(viewport_upper_left, Vector3Scale(viewport_u, 0.5f));
    viewport_upper_left = Vector3Subtract(viewport_upper_left, Vector3Scale(viewport_v, 0.5f));
    //pixel00_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);
    Vector3 pixel00_loc = Vector3Add(viewport_upper_left,
                                     Vector3Scale(Vector3Add(pixel_delta_u, pixel_delta_v), 0.5f));

    //Render
    FILE *out = stdout;
    fprintf(out, "P3\n%d %d\n255\n", image_width, image_height);

    for (int j = 0; j < image_height; j++) {
        fprintf(stderr, "\rScanlines remaining: %d ", image_height - j);
        fflush(stderr);
        for (int i = 0; i < image_width; i++) {
            Vector3 pixel_center = Vector3Add(pixel00_loc, Vector3Scale(pixel_delta_u, (float)i));
            pixel_center = Vector3Add(pixel_center, Vector3Scale(pixel_delta_v, (float)j));
            Vector3 ray_direction = Vector3Subtract(pixel_center, camera_center);

            RT_Ray r;
            r.origin = camera_center;
            r.direction = ray_direction;

            RT_Color color = ray_color(r);
            write_color(out, color);
        }
    }

    fprintf(stderr, "\rDone.                 \n");
}