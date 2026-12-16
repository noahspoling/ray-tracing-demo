// WebGPU presentation for a fenster window. See include/rt_gpu.h.
//
// Kept out of src/*.c on purpose: it is only built when RT_WEBGPU is ON, as the
// rt_gpu target, so the core library never depends on a GPU library.

#include "fenster.h" // first: it sets _DEFAULT_SOURCE before any system header

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <webgpu/webgpu.h>

#include "rt_gpu.h"

struct RT_Gpu {
    struct fenster    *window;
    WGPUInstance       instance;
    WGPUSurface        surface;
    WGPUAdapter        adapter;
    WGPUDevice         device;
    WGPUQueue          queue;
    WGPURenderPipeline pipeline;
    WGPUSampler        sampler;

    WGPUTextureFormat surface_format;
    WGPUTextureFormat image_format;
    uint32_t          surface_width, surface_height;

    // The uploaded picture; recreated when its size changes.
    WGPUTexture     image;
    WGPUTextureView image_view;
    WGPUBindGroup   image_bindings;
    int             image_width, image_height;

    char adapter_name[128];
};

// A triangle that covers the whole window, textured with the uploaded picture.
static const char SHADER[] =
    "struct VsOut {\n"
    "    @builtin(position) pos : vec4f,\n"
    "    @location(0) uv : vec2f,\n"
    "};\n"
    "@vertex fn vs(@builtin(vertex_index) i : u32) -> VsOut {\n"
    "    let p = vec2f(f32((i << 1u) & 2u), f32(i & 2u));\n"
    "    var out : VsOut;\n"
    "    out.pos = vec4f(p * 2.0 - 1.0, 0.0, 1.0);\n"
    "    out.uv  = vec2f(p.x, 1.0 - p.y);\n"
    "    return out;\n"
    "}\n"
    "@group(0) @binding(0) var image : texture_2d<f32>;\n"
    "@group(0) @binding(1) var image_sampler : sampler;\n"
    "@fragment fn fs(in : VsOut) -> @location(0) vec4f {\n"
    "    return vec4f(textureSample(image, image_sampler, in.uv).rgb, 1.0);\n"
    "}\n";

static WGPUStringView str(const char *s) {
    return (WGPUStringView){s, WGPU_STRLEN};
}

static void copy_string_view(char *dst, size_t dst_size, WGPUStringView src) {
    size_t n = 0;
    if (src.data)
        n = src.length == WGPU_STRLEN ? strlen(src.data) : src.length;
    if (n >= dst_size)
        n = dst_size - 1;
    if (n)
        memcpy(dst, src.data, n);
    dst[n] = '\0';
}

static void on_adapter(WGPURequestAdapterStatus status,
                       WGPUAdapter              adapter,
                       WGPUStringView           message,
                       void                    *userdata1,
                       void                    *userdata2) {
    (void)userdata2;
    if (status == WGPURequestAdapterStatus_Success) {
        *(WGPUAdapter *)userdata1 = adapter;
    } else {
        char text[256];
        copy_string_view(text, sizeof text, message);
        fprintf(stderr, "rt_gpu: no graphics adapter: %s\n", text);
    }
}

static void on_device(WGPURequestDeviceStatus status,
                      WGPUDevice              device,
                      WGPUStringView          message,
                      void                   *userdata1,
                      void                   *userdata2) {
    (void)userdata2;
    if (status == WGPURequestDeviceStatus_Success) {
        *(WGPUDevice *)userdata1 = device;
    } else {
        char text[256];
        copy_string_view(text, sizeof text, message);
        fprintf(stderr, "rt_gpu: could not create a device: %s\n", text);
    }
}

static void on_device_error(WGPUDevice const *device,
                            WGPUErrorType     type,
                            WGPUStringView    message,
                            void             *userdata1,
                            void             *userdata2) {
    (void)device;
    (void)userdata1;
    (void)userdata2;
    char text[1024];
    copy_string_view(text, sizeof text, message);
    fprintf(stderr, "rt_gpu: WebGPU error %d: %s\n", (int)type, text);
}

static WGPUSurface create_surface(WGPUInstance instance, struct fenster *window) {
#if defined(_WIN32)
    WGPUSurfaceSourceWindowsHWND source = {
        .chain     = {.sType = WGPUSType_SurfaceSourceWindowsHWND},
        .hinstance = GetModuleHandle(NULL),
        .hwnd      = window->hwnd,
    };
#elif defined(__APPLE__)
    (void)instance;
    (void)window;
    fprintf(stderr, "rt_gpu: macOS windows are not supported yet\n");
    return NULL;
#else
    WGPUSurfaceSourceXlibWindow source = {
        .chain   = {.sType = WGPUSType_SurfaceSourceXlibWindow},
        .display = window->dpy,
        .window  = window->w,
    };
#endif
#if !defined(__APPLE__)
    WGPUSurfaceDescriptor descriptor = {.nextInChain = &source.chain};
    return wgpuInstanceCreateSurface(instance, &descriptor);
#endif
}

// Size of the drawable part of the window, which is what the surface must match.
static void window_size(struct fenster *window, uint32_t *width, uint32_t *height) {
    *width  = (uint32_t)window->width;
    *height = (uint32_t)window->height;
#if defined(_WIN32)
    RECT rect;
    if (GetClientRect(window->hwnd, &rect)) {
        *width  = (uint32_t)(rect.right - rect.left);
        *height = (uint32_t)(rect.bottom - rect.top);
    }
#elif !defined(__APPLE__)
    XWindowAttributes attributes;
    if (XGetWindowAttributes(window->dpy, window->w, &attributes)) {
        *width  = (uint32_t)attributes.width;
        *height = (uint32_t)attributes.height;
    }
#endif
}

static void configure_surface(RT_Gpu *gpu, uint32_t width, uint32_t height) {
    WGPUSurfaceConfiguration config = {
        .device      = gpu->device,
        .format      = gpu->surface_format,
        .usage       = WGPUTextureUsage_RenderAttachment,
        .width       = width,
        .height      = height,
        .alphaMode   = WGPUCompositeAlphaMode_Auto,
        .presentMode = WGPUPresentMode_Fifo, // vsync; supported everywhere
    };
    wgpuSurfaceConfigure(gpu->surface, &config);
    gpu->surface_width  = width;
    gpu->surface_height = height;
}

// Picks the surface format. fenster shows pixel values as they are, so a plain
// (non-sRGB) format gives the same picture. If the surface only offers sRGB
// formats, the image is uploaded as sRGB too, which cancels out.
static bool choose_formats(RT_Gpu *gpu) {
    WGPUSurfaceCapabilities caps = {0};
    if (wgpuSurfaceGetCapabilities(gpu->surface, gpu->adapter, &caps) != WGPUStatus_Success ||
        caps.formatCount == 0) {
        fprintf(stderr, "rt_gpu: the adapter cannot draw to this window\n");
        return false;
    }

    gpu->surface_format = caps.formats[0];
    for (size_t i = 0; i < caps.formatCount; i++) {
        if (caps.formats[i] == WGPUTextureFormat_BGRA8Unorm ||
            caps.formats[i] == WGPUTextureFormat_RGBA8Unorm) {
            gpu->surface_format = caps.formats[i];
            break;
        }
    }
    wgpuSurfaceCapabilitiesFreeMembers(caps);

    bool srgb = gpu->surface_format == WGPUTextureFormat_BGRA8UnormSrgb ||
                gpu->surface_format == WGPUTextureFormat_RGBA8UnormSrgb;
    // 0x00RRGGBB on a little-endian machine is the byte order B, G, R, unused.
    gpu->image_format = srgb ? WGPUTextureFormat_BGRA8UnormSrgb : WGPUTextureFormat_BGRA8Unorm;
    return true;
}

static bool create_pipeline(RT_Gpu *gpu) {
    WGPUShaderSourceWGSL source = {
        .chain = {.sType = WGPUSType_ShaderSourceWGSL},
        .code  = str(SHADER),
    };
    WGPUShaderModuleDescriptor shader_descriptor = {.nextInChain = &source.chain};
    WGPUShaderModule shader = wgpuDeviceCreateShaderModule(gpu->device, &shader_descriptor);
    if (!shader)
        return false;

    WGPUColorTargetState target = {
        .format    = gpu->surface_format,
        .writeMask = WGPUColorWriteMask_All,
    };
    WGPUFragmentState fragment = {
        .module      = shader,
        .entryPoint  = str("fs"),
        .targetCount = 1,
        .targets     = &target,
    };
    WGPURenderPipelineDescriptor descriptor = {
        .vertex      = {.module = shader, .entryPoint = str("vs")},
        .primitive   = {.topology  = WGPUPrimitiveTopology_TriangleList,
                        .frontFace = WGPUFrontFace_CCW,
                        .cullMode  = WGPUCullMode_None},
        .multisample = {.count = 1, .mask = 0xFFFFFFFFu},
        .fragment    = &fragment,
    };
    gpu->pipeline = wgpuDeviceCreateRenderPipeline(gpu->device, &descriptor);
    wgpuShaderModuleRelease(shader);
    if (!gpu->pipeline)
        return false;

    WGPUSamplerDescriptor sampler = {
        .addressModeU  = WGPUAddressMode_ClampToEdge,
        .addressModeV  = WGPUAddressMode_ClampToEdge,
        .addressModeW  = WGPUAddressMode_ClampToEdge,
        .magFilter     = WGPUFilterMode_Linear,
        .minFilter     = WGPUFilterMode_Linear,
        .mipmapFilter  = WGPUMipmapFilterMode_Nearest,
        .lodMaxClamp   = 32.0f,
        .maxAnisotropy = 1,
    };
    gpu->sampler = wgpuDeviceCreateSampler(gpu->device, &sampler);
    return gpu->sampler != NULL;
}

static void release_image(RT_Gpu *gpu) {
    if (gpu->image_bindings)
        wgpuBindGroupRelease(gpu->image_bindings);
    if (gpu->image_view)
        wgpuTextureViewRelease(gpu->image_view);
    if (gpu->image)
        wgpuTextureRelease(gpu->image);
    gpu->image_bindings = NULL;
    gpu->image_view     = NULL;
    gpu->image          = NULL;
    gpu->image_width = gpu->image_height = 0;
}

static bool ensure_image(RT_Gpu *gpu, int width, int height) {
    if (gpu->image && gpu->image_width == width && gpu->image_height == height)
        return true;
    release_image(gpu);

    WGPUTextureDescriptor descriptor = {
        .usage         = WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopyDst,
        .dimension     = WGPUTextureDimension_2D,
        .size          = {(uint32_t)width, (uint32_t)height, 1},
        .format        = gpu->image_format,
        .mipLevelCount = 1,
        .sampleCount   = 1,
    };
    gpu->image = wgpuDeviceCreateTexture(gpu->device, &descriptor);
    if (!gpu->image)
        return false;
    gpu->image_view = wgpuTextureCreateView(gpu->image, NULL);
    if (!gpu->image_view)
        return false;

    WGPUBindGroupLayout layout    = wgpuRenderPipelineGetBindGroupLayout(gpu->pipeline, 0);
    WGPUBindGroupEntry  entries[] = {
        {.binding = 0, .textureView = gpu->image_view},
        {.binding = 1, .sampler = gpu->sampler},
    };
    WGPUBindGroupDescriptor bindings = {
        .layout     = layout,
        .entryCount = 2,
        .entries    = entries,
    };
    gpu->image_bindings = wgpuDeviceCreateBindGroup(gpu->device, &bindings);
    wgpuBindGroupLayoutRelease(layout);
    if (!gpu->image_bindings)
        return false;

    gpu->image_width  = width;
    gpu->image_height = height;
    return true;
}

RT_Gpu *RT_Gpu_open(struct fenster *window) {
    if (!window)
        return NULL;
    RT_Gpu *gpu = calloc(1, sizeof *gpu);
    if (!gpu)
        return NULL;
    gpu->window = window;

    gpu->instance = wgpuCreateInstance(NULL);
    if (!gpu->instance) {
        fprintf(stderr, "rt_gpu: could not start WebGPU\n");
        goto fail;
    }

    gpu->surface = create_surface(gpu->instance, window);
    if (!gpu->surface) {
        fprintf(stderr, "rt_gpu: could not attach to the window\n");
        goto fail;
    }

    WGPURequestAdapterOptions adapter_options = {
        .powerPreference   = WGPUPowerPreference_HighPerformance,
        .compatibleSurface = gpu->surface,
    };
    wgpuInstanceRequestAdapter(gpu->instance, &adapter_options,
                               (WGPURequestAdapterCallbackInfo){
                                   .mode      = WGPUCallbackMode_AllowSpontaneous,
                                   .callback  = on_adapter,
                                   .userdata1 = &gpu->adapter,
                               });
    for (int i = 0; i < 100 && !gpu->adapter; i++)
        wgpuInstanceProcessEvents(gpu->instance);
    if (!gpu->adapter)
        goto fail;

    WGPUAdapterInfo info = {0};
    if (wgpuAdapterGetInfo(gpu->adapter, &info) == WGPUStatus_Success) {
        copy_string_view(gpu->adapter_name, sizeof gpu->adapter_name, info.device);
        wgpuAdapterInfoFreeMembers(info);
    }

    WGPUDeviceDescriptor device_descriptor = {
        .uncapturedErrorCallbackInfo = {.callback = on_device_error},
    };
    wgpuAdapterRequestDevice(gpu->adapter, &device_descriptor,
                             (WGPURequestDeviceCallbackInfo){
                                 .mode      = WGPUCallbackMode_AllowSpontaneous,
                                 .callback  = on_device,
                                 .userdata1 = &gpu->device,
                             });
    for (int i = 0; i < 100 && !gpu->device; i++)
        wgpuInstanceProcessEvents(gpu->instance);
    if (!gpu->device)
        goto fail;
    gpu->queue = wgpuDeviceGetQueue(gpu->device);

    if (!choose_formats(gpu))
        goto fail;

    uint32_t width, height;
    window_size(window, &width, &height);
    configure_surface(gpu, width, height);

    if (!create_pipeline(gpu)) {
        fprintf(stderr, "rt_gpu: could not build the drawing pipeline\n");
        goto fail;
    }
    return gpu;

fail:
    RT_Gpu_close(gpu);
    return NULL;
}

bool RT_Gpu_present(RT_Gpu *gpu, const uint32_t *pixels, int width, int height) {
    if (!gpu || !pixels || width <= 0 || height <= 0)
        return false;

    // Follow the window if it was resized. A minimised window has no area to draw.
    uint32_t window_width, window_height;
    window_size(gpu->window, &window_width, &window_height);
    if (window_width == 0 || window_height == 0)
        return false;
    if (window_width != gpu->surface_width || window_height != gpu->surface_height)
        configure_surface(gpu, window_width, window_height);

    if (!ensure_image(gpu, width, height))
        return false;

    WGPUTexelCopyTextureInfo destination = {
        .texture = gpu->image,
        .aspect  = WGPUTextureAspect_All,
    };
    WGPUTexelCopyBufferLayout layout = {
        .bytesPerRow  = (uint32_t)width * 4,
        .rowsPerImage = (uint32_t)height,
    };
    WGPUExtent3D extent = {(uint32_t)width, (uint32_t)height, 1};
    wgpuQueueWriteTexture(gpu->queue, &destination, pixels, (size_t)width * (size_t)height * 4,
                          &layout, &extent);

    WGPUSurfaceTexture frame = {0};
    wgpuSurfaceGetCurrentTexture(gpu->surface, &frame);
    if (frame.status != WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal &&
        frame.status != WGPUSurfaceGetCurrentTextureStatus_SuccessSuboptimal) {
        if (frame.texture)
            wgpuTextureRelease(frame.texture);
        // The surface went stale (resize, display change): set it up again and
        // let the next call draw.
        if (frame.status == WGPUSurfaceGetCurrentTextureStatus_Outdated ||
            frame.status == WGPUSurfaceGetCurrentTextureStatus_Lost)
            configure_surface(gpu, window_width, window_height);
        return false;
    }

    WGPUTextureView               target     = wgpuTextureCreateView(frame.texture, NULL);
    WGPURenderPassColorAttachment attachment = {
        .view       = target,
        .depthSlice = WGPU_DEPTH_SLICE_UNDEFINED,
        .loadOp     = WGPULoadOp_Clear,
        .storeOp    = WGPUStoreOp_Store,
        .clearValue = {0.0, 0.0, 0.0, 1.0},
    };
    WGPURenderPassDescriptor pass_descriptor = {
        .colorAttachmentCount = 1,
        .colorAttachments     = &attachment,
    };

    WGPUCommandEncoder    encoder = wgpuDeviceCreateCommandEncoder(gpu->device, NULL);
    WGPURenderPassEncoder pass    = wgpuCommandEncoderBeginRenderPass(encoder, &pass_descriptor);
    wgpuRenderPassEncoderSetPipeline(pass, gpu->pipeline);
    wgpuRenderPassEncoderSetBindGroup(pass, 0, gpu->image_bindings, 0, NULL);
    wgpuRenderPassEncoderDraw(pass, 3, 1, 0, 0);
    wgpuRenderPassEncoderEnd(pass);
    wgpuRenderPassEncoderRelease(pass);

    WGPUCommandBuffer commands = wgpuCommandEncoderFinish(encoder, NULL);
    wgpuQueueSubmit(gpu->queue, 1, &commands);
    wgpuCommandBufferRelease(commands);
    wgpuCommandEncoderRelease(encoder);

    bool shown = wgpuSurfacePresent(gpu->surface) == WGPUStatus_Success;
    wgpuTextureViewRelease(target);
    wgpuTextureRelease(frame.texture);
    return shown;
}

const char *RT_Gpu_adapter_name(const RT_Gpu *gpu) {
    return gpu ? gpu->adapter_name : "";
}

void RT_Gpu_close(RT_Gpu *gpu) {
    if (!gpu)
        return;
    release_image(gpu);
    if (gpu->sampler)
        wgpuSamplerRelease(gpu->sampler);
    if (gpu->pipeline)
        wgpuRenderPipelineRelease(gpu->pipeline);
    if (gpu->surface && gpu->device)
        wgpuSurfaceUnconfigure(gpu->surface);
    if (gpu->queue)
        wgpuQueueRelease(gpu->queue);
    if (gpu->device)
        wgpuDeviceRelease(gpu->device);
    if (gpu->adapter)
        wgpuAdapterRelease(gpu->adapter);
    if (gpu->surface)
        wgpuSurfaceRelease(gpu->surface);
    if (gpu->instance)
        wgpuInstanceRelease(gpu->instance);
    free(gpu);
}
