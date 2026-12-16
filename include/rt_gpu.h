#ifndef RT_GPU_H
#define RT_GPU_H

/*
    WebGPU presentation for a fenster window (built on wgpu-native).

    This draws a CPU pixel buffer to the window through the GPU. It takes the
    same 0x00RRGGBB pixels that fenster's own `buf` uses, so an existing
    framebuffer can be handed over unchanged.

    Set `no_blit = 1` on the fenster struct before fenster_open, otherwise
    fenster keeps copying its own buffer over whatever is presented here.

    Only built when the RT_WEBGPU CMake option is ON (target: rt_gpu).
*/

#include <stdbool.h>
#include <stdint.h>

struct fenster;

typedef struct RT_Gpu RT_Gpu;

// Connects WebGPU to an already-open fenster window. Returns NULL on failure,
// after printing the reason to stderr.
RT_Gpu     *RT_Gpu_open        (struct fenster *window);

// Uploads `pixels` (width * height, row-major, 0x00RRGGBB) and shows them,
// scaled to fill the window. Returns false if the frame could not be shown.
bool        RT_Gpu_present     (RT_Gpu *gpu, const uint32_t *pixels, int width, int height);

// Name of the graphics adapter in use, e.g. to confirm it is not a software one.
const char *RT_Gpu_adapter_name(const RT_Gpu *gpu);

void        RT_Gpu_close       (RT_Gpu *gpu);

#endif // RT_GPU_H
