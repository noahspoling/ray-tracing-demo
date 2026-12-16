// A fenster window drawn through WebGPU.
//
// The picture is ray traced on the CPU into a plain pixel buffer (one sphere,
// shaded by its surface normal, with the light orbiting), then handed to
// RT_Gpu_present. Swap the `trace` call for the real renderer once it writes
// into a buffer like this one.
//
//   webgpu_demo            run until the window is closed or Esc is pressed
//   webgpu_demo <frames>   show that many frames, then exit (for testing)

#include "fenster.h" // first: it sets _DEFAULT_SOURCE before any system header

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "rt_gpu.h"

enum { IMAGE_WIDTH = 800, IMAGE_HEIGHT = 450 };

static uint32_t framebuffer[IMAGE_WIDTH * IMAGE_HEIGHT];

static uint32_t pack(float r, float g, float b) {
    r = r < 0 ? 0 : r > 1 ? 1 : r;
    g = g < 0 ? 0 : g > 1 ? 1 : g;
    b = b < 0 ? 0 : b > 1 ? 1 : b;
    return ((uint32_t)(255.999f * r) << 16) | ((uint32_t)(255.999f * g) << 8) |
           (uint32_t)(255.999f * b);
}

// Camera at the origin looking down -Z at a sphere of radius 0.5 centred on (0, 0, -1).
static void trace(float time) {
    const float aspect  = (float)IMAGE_WIDTH / IMAGE_HEIGHT;
    const float light_x = cosf(time), light_z = sinf(time);

    for (int j = 0; j < IMAGE_HEIGHT; j++) {
        for (int i = 0; i < IMAGE_WIDTH; i++) {
            float dx = (2.0f * (i + 0.5f) / IMAGE_WIDTH - 1.0f) * aspect;
            float dy = 1.0f - 2.0f * (j + 0.5f) / IMAGE_HEIGHT;
            float dz = -1.0f;

            // Ray-sphere intersection with origin o = (0,0,0), centre c = (0,0,-1).
            float a    = dx * dx + dy * dy + dz * dz;
            float h    = -dz; // dot(direction, c - o)
            float disc = h * h - a * (1.0f - 0.25f);

            if (disc >= 0.0f) {
                float t  = (h - sqrtf(disc)) / a;
                float nx = (t * dx) / 0.5f, ny = (t * dy) / 0.5f, nz = (t * dz + 1.0f) / 0.5f;
                float lit = 0.25f + 0.75f * fmaxf(0.0f, nx * light_x * 0.7f + ny * 0.5f + nz * light_z * 0.7f);
                framebuffer[j * IMAGE_WIDTH + i] =
                    pack(0.5f * (nx + 1.0f) * lit, 0.5f * (ny + 1.0f) * lit, 0.5f * (nz + 1.0f) * lit);
            } else {
                float blend = 0.5f * (dy / sqrtf(a) + 1.0f);
                framebuffer[j * IMAGE_WIDTH + i] =
                    pack(1.0f - 0.5f * blend, 1.0f - 0.3f * blend, 1.0f);
            }
        }
    }
}

int main(int argc, char **argv) {
    long frame_limit = argc > 1 ? strtol(argv[1], NULL, 10) : 0;

    struct fenster window = {
        .title   = "ray tracer (WebGPU)",
        .width   = IMAGE_WIDTH,
        .height  = IMAGE_HEIGHT,
        .buf     = framebuffer,
        .no_blit = 1, // WebGPU draws the window, not fenster
    };
    if (fenster_open(&window) != 0) {
        fprintf(stderr, "could not open a window\n");
        return 1;
    }

    RT_Gpu *gpu = RT_Gpu_open(&window);
    if (!gpu) {
        fenster_close(&window);
        return 1;
    }
    printf("adapter: %s\n", RT_Gpu_adapter_name(gpu));

    int64_t start = fenster_time();
    long    shown = 0, attempted = 0;
    while (fenster_loop(&window) == 0 && !window.keys[27]) {
        trace((float)(fenster_time() - start) / 1000.0f);
        if (RT_Gpu_present(gpu, framebuffer, IMAGE_WIDTH, IMAGE_HEIGHT))
            shown++;
        attempted++;
        if (frame_limit > 0 && attempted >= frame_limit)
            break;
    }
    printf("frames shown: %ld of %ld\n", shown, attempted);

    RT_Gpu_close(gpu);
    fenster_close(&window);
    return shown > 0 ? 0 : 1;
}
