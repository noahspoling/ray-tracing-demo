// Interactive viewer: the normal-shaded sphere demo in a fenster window.
//   W/A/S/D          move forward / left / back / right
//   hold left mouse  drag to look around
//   Esc              quit
//
// The camera owns the viewport maths and the render loop (rt_camera.c); main
// only builds the world, configures the camera and runs the window.

#include "fenster.h" // first: it sets _DEFAULT_SOURCE before any system header
#include "rt_core.h"

#ifdef RT_WEBGPU
#include "rt_gpu.h"
#endif

enum { IMAGE_WIDTH = 1600, IMAGE_HEIGHT = 900 };

static uint32_t framebuffer[IMAGE_WIDTH * IMAGE_HEIGHT];

int             main(void) {
    struct fenster f = {
                    .title  = "ray tracer",
                    .width  = IMAGE_WIDTH,
                    .height = IMAGE_HEIGHT,
                    .buf    = framebuffer,
#ifdef RT_WEBGPU
        .no_blit = 1, // WebGPU draws the window; cleared below if it is unavailable
#endif
    };

    RT_HittableList world = RT_HittableList_new(8);
    RT_HittableList_add(&world, RT_Shape_sphere((Vector3){0, 0, -1}, 0.5f));
    RT_HittableList_add(&world, RT_Shape_sphere((Vector3){0, -1000.5f, -1}, 1000));

    RT_Camera cam = {
        .aspect_ratio = (double)IMAGE_WIDTH / IMAGE_HEIGHT,
        .image_width  = IMAGE_WIDTH,
    };

    if (fenster_open(&f) != 0)
        return 1;

#ifdef RT_WEBGPU
    RT_Gpu *gpu = RT_Gpu_open(&f);
    if (gpu) {
        printf("presenting with WebGPU on: %s\n", RT_Gpu_adapter_name(gpu));
    } else {
        printf("WebGPU unavailable, presenting with fenster\n");
        f.no_blit = 0;
    }
#endif

    int     last_x = 0, last_y = 0;
    bool    dragging  = false;
    int64_t last_time = fenster_time();

    while (fenster_loop(&f) == 0 && !f.keys[27]) {
        int64_t now = fenster_time();
        float   dt  = (float)(now - last_time) / 1000.0f;
        last_time   = now;

        Camera_update(&cam, &f, dt, &last_x, &last_y, &dragging);
        Camera_render_framebuffer(&cam, &f, &world);

#ifdef RT_WEBGPU
        if (gpu)
            RT_Gpu_present(gpu, framebuffer, IMAGE_WIDTH, IMAGE_HEIGHT);
#endif

        int64_t frame_ms = fenster_time() - now;
        if (frame_ms < FRAME_MS)
            fenster_sleep(FRAME_MS - frame_ms);
    }

#ifdef RT_WEBGPU
    RT_Gpu_close(gpu);
#endif
    RT_HittableList_free(&world);
    fenster_close(&f);
    return 0;
}
