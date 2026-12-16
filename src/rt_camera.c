#include "rt_camera.h"
#include "rt_core.h"

// Pack a [0, 1] color into fenster's 0xRRGGBB pixel format.
static uint32_t pack_color(RT_Color c) {
    uint32_t r = (uint32_t)(255.999f * Clamp(c.x, 0.0f, 1.0f));
    uint32_t g = (uint32_t)(255.999f * Clamp(c.y, 0.0f, 1.0f));
    uint32_t b = (uint32_t)(255.999f * Clamp(c.z, 0.0f, 1.0f));
    return (r << 16) | (g << 8) | b;
}

void Camera_initialize(RT_Camera *camera) {
    // The book's defaults, applied to anything the caller left at zero.
    if (camera->aspect_ratio <= 0.0)
        camera->aspect_ratio = 1.0;
    if (camera->image_width <= 0)
        camera->image_width = 100;

    camera->image_height        = (int)((double)camera->image_width / camera->aspect_ratio);
    camera->image_height        = (camera->image_height < 1) ? 1 : camera->image_height;

    // Viewport dimensions
    const float focal_length    = 1.0f;
    const float viewport_height = 2.0f;
    const float viewport_width =
        viewport_height * ((float)camera->image_width / camera->image_height);

    // Camera basis from yaw and pitch. With both at zero this is the book's fixed
    // camera: looking down -Z with +X to the right and +Y up.
    Vector3 forward       = Camera_forward(camera);
    Vector3 right         = Vector3Normalize(Vector3CrossProduct(forward, (Vector3){0, 1, 0}));
    Vector3 up            = Vector3CrossProduct(right, forward);

    // Calculate the viewport edges
    Vector3 viewport_u    = Vector3Scale(right, viewport_width);
    Vector3 viewport_v    = Vector3Scale(up, -viewport_height);

    // Calculate the horizontal and vertical delta vectors from pixel to pixel.
    camera->pixel_delta_u = Vector3Scale(viewport_u, 1.0f / camera->image_width);
    camera->pixel_delta_v = Vector3Scale(viewport_v, 1.0f / camera->image_height);

    // Find upper left pixel
    // center + forward * focal_length - viewport_u/2 - viewport_v/2
    Vector3 viewport_upper_left =
        Vector3Subtract(Vector3Add(camera->center, Vector3Scale(forward, focal_length)),
                        Vector3Add(Vector3Scale(viewport_u, 0.5f), Vector3Scale(viewport_v, 0.5f)));

    // Pixel 0,0 sits half a pixel in from the viewport's upper left corner
    camera->pixel00_loc =
        Vector3Add(viewport_upper_left,
                   Vector3Scale(Vector3Add(camera->pixel_delta_u, camera->pixel_delta_v), 0.5f));
}

Vector3 Camera_forward(const RT_Camera *camera) {
    return (Vector3){sinf(camera->yaw) * cosf(camera->pitch),
                     sinf(camera->pitch),
                     -cosf(camera->yaw) * cosf(camera->pitch)};
}

void Camera_update(RT_Camera            *camera,
                   const struct fenster *fenster,
                   float                 dt,
                   int                  *last_x,
                   int                  *last_y,
                   bool                 *dragging) {
    // Mouse look: only while the left button is held, using movement since last frame.
    if (fenster->mouse) {
        if (*dragging) {
            camera->yaw += (float)(fenster->x - *last_x) * LOOK_SENSITIVITY;
            camera->pitch -= (float)(fenster->y - *last_y) * LOOK_SENSITIVITY;
            camera->pitch = Clamp(camera->pitch, -PITCH_LIMIT, PITCH_LIMIT);
        }
        *dragging = true;
    } else {
        *dragging = false;
    }
    *last_x         = fenster->x;
    *last_y         = fenster->y;

    // WASD: move along the view direction and its horizontal right vector.
    Vector3 forward = Camera_forward(camera);
    Vector3 right   = Vector3Normalize(Vector3CrossProduct(forward, (Vector3){0, 1, 0}));

    Vector3 move    = {0};
    if (fenster->keys['W'])
        move = Vector3Add(move, forward);
    if (fenster->keys['S'])
        move = Vector3Subtract(move, forward);
    if (fenster->keys['D'])
        move = Vector3Add(move, right);
    if (fenster->keys['A'])
        move = Vector3Subtract(move, right);

    if (Vector3LengthSqr(move) > 0.0f) {
        move           = Vector3Scale(Vector3Normalize(move), MOVE_SPEED * dt);
        camera->center = Vector3Add(camera->center, move);
    }
}

// The ray through the centre of pixel (i, j).
static RT_Ray pixel_ray(const RT_Camera *camera, int i, int j) {
    Vector3 pixel_center = Vector3Add(camera->pixel00_loc,
                                      Vector3Add(Vector3Scale(camera->pixel_delta_u, (float)i),
                                                 Vector3Scale(camera->pixel_delta_v, (float)j)));
    RT_Ray  r;
    r.origin    = camera->center;
    r.direction = Vector3Subtract(pixel_center, camera->center);
    return r;
}

void Camera_render_ppm(const RT_HittableList *world, RT_Camera *camera, FILE *out, FILE *log) {
    Camera_initialize(camera);

    fprintf(out, "P3\n%d %d\n255\n", camera->image_width, camera->image_height);

    for (int j = 0; j < camera->image_height; j++) {
        if (log) {
            fprintf(log, "\rScanlines remaining: %d ", camera->image_height - j);
            fflush(log);
        }
        for (int i = 0; i < camera->image_width; i++)
            write_color(out, Camera_ray_color(pixel_ray(camera, i, j), world));
    }

    if (log)
        fprintf(log, "\rDone.                 \n");
}

void Camera_render_framebuffer(RT_Camera             *camera,
                               const struct fenster  *fenster,
                               const RT_HittableList *world) {
    Camera_initialize(camera);

    // The camera's image and the window's buffer are normally the same size; if
    // they are not, draw the part that fits in both.
    const int width = camera->image_width < fenster->width ? camera->image_width : fenster->width;
    const int height =
        camera->image_height < fenster->height ? camera->image_height : fenster->height;

// Rows are independent (each writes its own slice of the framebuffer and only
// reads the world), so they can be rendered in parallel.
#pragma omp parallel for schedule(dynamic, 16)
    for (int j = 0; j < height; j++) {
        for (int i = 0; i < width; i++) {
            RT_Color color                       = Camera_ray_color(pixel_ray(camera, i, j), world);
            fenster->buf[j * fenster->width + i] = pack_color(color);
        }
    }
}

RT_Color Camera_ray_color(RT_Ray r, const RT_HittableList *world) {
    RT_HitRecord rec;
    if (RT_HittableList_hit(world, r, 0.0, RT_INFINITY, &rec)) {
        // 0.5 * (normal + 1): map the normal's [-1, 1] components into [0, 1]
        return Vector3Scale(Vector3Add(rec.normal, (RT_Color){1.0f, 1.0f, 1.0f}), 0.5f);
    }
    Vector3 unit_direction = Vector3Normalize(r.direction);
    float   a              = 0.5f * (unit_direction.y + 1.0f);
    return Vector3Lerp((RT_Color){1.0f, 1.0f, 1.0f}, (RT_Color){0.5f, 0.7f, 1.0f}, a);
}
