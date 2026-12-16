// Interactive viewer: the normal-shaded sphere demo in a fenster window.
//   W/A/S/D          move forward / left / back / right
//   hold left mouse  drag to look around
//   Esc              quit

#include "fenster.h" // first: it sets _DEFAULT_SOURCE before any system header

#include "rt_core.h"

enum { IMAGE_WIDTH = 1600, IMAGE_HEIGHT = 900 };

#define MOVE_SPEED       2.0f   // world units per second
#define LOOK_SENSITIVITY 0.005f // radians per pixel of mouse drag
#define PITCH_LIMIT      1.55f  // just short of straight up/down
#define FRAME_MS         16     // ~30 fps cap

static uint32_t framebuffer[IMAGE_WIDTH * IMAGE_HEIGHT];

typedef struct FlyCamera {
    Vector3 position;
    float   yaw;   // radians, 0 looks down -Z, positive turns right
    float   pitch; // radians, positive looks up
} FlyCamera;

static Vector3 camera_forward(const FlyCamera *cam) {
    return (Vector3){sinf(cam->yaw) * cosf(cam->pitch),
                     sinf(cam->pitch),
                     -cosf(cam->yaw) * cosf(cam->pitch)};
}

// Pack a [0, 1] color into fenster's 0xRRGGBB pixel format.
static uint32_t pack_color(RT_Color c) {
    uint32_t r = (uint32_t)(255.999f * Clamp(c.x, 0.0f, 1.0f));
    uint32_t g = (uint32_t)(255.999f * Clamp(c.y, 0.0f, 1.0f));
    uint32_t b = (uint32_t)(255.999f * Clamp(c.z, 0.0f, 1.0f));
    return (r << 16) | (g << 8) | b;
}

static RT_Color ray_color(RT_Ray r, const RT_HittableList *world) {
    RT_HitRecord rec;
    if (RT_HittableList_hit(world, r, 0.0, RT_INFINITY, &rec)) {
        // 0.5 * (normal + 1): map the normal's [-1, 1] components into [0, 1]
        return Vector3Scale(Vector3Add(rec.normal, (RT_Color){1.0f, 1.0f, 1.0f}), 0.5f);
    }
    Vector3 unit_direction = Vector3Normalize(r.direction);
    float   a              = 0.5f * (unit_direction.y + 1.0f);
    return Vector3Lerp((RT_Color){1.0f, 1.0f, 1.0f}, (RT_Color){0.5f, 0.7f, 1.0f}, a);
}

static void render(const FlyCamera *cam, const RT_HittableList *world) {
    const float focal_length    = 1.0f;
    const float viewport_height = 2.0f;
    const float viewport_width  = viewport_height * ((float)IMAGE_WIDTH / IMAGE_HEIGHT);

    // RT_Camera basis: the viewport is built from these instead of the fixed world axes.
    Vector3     forward         = camera_forward(cam);
    Vector3     right         = Vector3Normalize(Vector3CrossProduct(forward, (Vector3){0, 1, 0}));
    Vector3     up            = Vector3CrossProduct(right, forward);

    // Viewport edges
    Vector3     viewport_u    = Vector3Scale(right, viewport_width);
    Vector3     viewport_v    = Vector3Scale(up, -viewport_height);

    // Pixel delta vectors
    Vector3     pixel_delta_u = Vector3Scale(viewport_u, 1.0f / IMAGE_WIDTH);
    Vector3     pixel_delta_v = Vector3Scale(viewport_v, 1.0f / IMAGE_HEIGHT);

    // Location of upper left pixel
    Vector3 viewport_upper_left = Vector3Add(cam->position, Vector3Scale(forward, focal_length));
    viewport_upper_left = Vector3Subtract(viewport_upper_left, Vector3Scale(viewport_u, 0.5f));
    viewport_upper_left = Vector3Subtract(viewport_upper_left, Vector3Scale(viewport_v, 0.5f));
    Vector3 pixel00_loc = Vector3Add(viewport_upper_left,
                                     Vector3Scale(Vector3Add(pixel_delta_u, pixel_delta_v), 0.5f));

// Rows are independent (each writes its own slice of the framebuffer and only
// reads the world), so they can be rendered in parallel.
#pragma omp parallel for schedule(                                                                 \
        dynamic,                                                                                   \
            16) // might replace with threads since this is compiler driven
    for (int j = 0; j < IMAGE_HEIGHT; j++) {
        Vector3 row_start = Vector3Add(pixel00_loc, Vector3Scale(pixel_delta_v, (float)j));
        for (int i = 0; i < IMAGE_WIDTH; i++) {
            Vector3 pixel_center = Vector3Add(row_start, Vector3Scale(pixel_delta_u, (float)i));

            RT_Ray     r;
            r.origin                         = cam->position;
            r.direction                      = Vector3Subtract(pixel_center, cam->position);

            framebuffer[j * IMAGE_WIDTH + i] = pack_color(ray_color(r, world));
        }
    }
}

static void update_camera(FlyCamera            *cam,
                          const struct fenster *f,
                          float                 dt,
                          int                  *last_x,
                          int                  *last_y,
                          bool                 *dragging) {
    // Mouse look: only while the left button is held, using movement since last frame.
    if (f->mouse) {
        if (*dragging) {
            cam->yaw += (float)(f->x - *last_x) * LOOK_SENSITIVITY;
            cam->pitch -= (float)(f->y - *last_y) * LOOK_SENSITIVITY;
            cam->pitch = Clamp(cam->pitch, -PITCH_LIMIT, PITCH_LIMIT);
        }
        *dragging = true;
    } else {
        *dragging = false;
    }
    *last_x         = f->x;
    *last_y         = f->y;

    // WASD: move along the view direction and its horizontal right vector.
    Vector3 forward = camera_forward(cam);
    Vector3 right   = Vector3Normalize(Vector3CrossProduct(forward, (Vector3){0, 1, 0}));

    Vector3 move    = {0};
    if (f->keys['W'])
        move = Vector3Add(move, forward);
    if (f->keys['S'])
        move = Vector3Subtract(move, forward);
    if (f->keys['D'])
        move = Vector3Add(move, right);
    if (f->keys['A'])
        move = Vector3Subtract(move, right);

    if (Vector3LengthSqr(move) > 0.0f) {
        move          = Vector3Scale(Vector3Normalize(move), MOVE_SPEED * dt);
        cam->position = Vector3Add(cam->position, move);
    }
}

int main(void) {
    struct fenster f = {
        .title  = "ray tracer",
        .width  = IMAGE_WIDTH,
        .height = IMAGE_HEIGHT,
        .buf    = framebuffer,
    };

    RT_HittableList world = RT_HittableList_new(8);
    RT_HittableList_add(&world, RT_Shape_sphere((Vector3){0, 0, -1}, 0.5f));
    RT_HittableList_add(&world, RT_Shape_sphere((Vector3){0, -1000.5f, -1}, 1000));
    FlyCamera cam = {.position = {0, 0, 0}, .yaw = 0.0f, .pitch = 0.0f};

    if (fenster_open(&f) != 0)
        return 1;

    int     last_x = 0, last_y = 0;
    bool    dragging  = false;
    int64_t last_time = fenster_time();

    while (fenster_loop(&f) == 0 && !f.keys[27]) {
        int64_t now = fenster_time();
        float   dt  = (float)(now - last_time) / 1000.0f;
        last_time   = now;

        update_camera(&cam, &f, dt, &last_x, &last_y, &dragging);
        render(&cam, &world);

        int64_t frame_ms = fenster_time() - now;
        if (frame_ms < FRAME_MS)
            fenster_sleep(FRAME_MS - frame_ms);
    }

    fenster_close(&f);
    return 0;
}
