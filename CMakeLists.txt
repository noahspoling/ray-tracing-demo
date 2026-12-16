cmake_minimum_required(VERSION 3.27)
project(application C)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

# Link-time optimization for Release builds: lets the compiler inline the small
# vector_math / shape functions across .c files, which the per-pixel loop relies on.
include(CheckIPOSupported)
check_ipo_supported(RESULT RT_IPO_SUPPORTED OUTPUT RT_IPO_OUTPUT LANGUAGES C)
if(RT_IPO_SUPPORTED)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
endif()

# gramarye-libcore: use the local copy in lib/ if present,
# otherwise fall back to cloning it from GitHub.
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)

if(EXISTS "${CMAKE_SOURCE_DIR}/lib/gramarye-libcore")
    set(FETCHCONTENT_SOURCE_DIR_GRAMARYE_LIBCORE "${CMAKE_SOURCE_DIR}/lib/gramarye-libcore" CACHE PATH "" FORCE)
endif()
FetchContent_Declare(
    gramarye_libcore
    GIT_REPOSITORY "https://github.com/noahspoling/gramarye-libcore.git"
    GIT_TAG "main"
    GIT_PROGRESS TRUE
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(gramarye_libcore)

# Shared code: every .c in src/ except main.c, linked into main and all examples.
file(GLOB RT_CORE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")
list(REMOVE_ITEM RT_CORE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.c")

add_library(rt_core STATIC ${RT_CORE_SOURCES})
target_include_directories(rt_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(rt_core PUBLIC gramarye-libcore)

# libm for sqrtf/sinf/etc. (part of the C runtime on Windows)
if(NOT WIN32)
    target_link_libraries(rt_core PUBLIC m)
endif()

# fenster (include/fenster.h) is a single-header library. rt_core.h includes it,
# so everyone gets declarations only (FENSTER_HEADER) and src/rt_fenster.c holds
# the single copy of the implementation. It draws through the platform's native
# window API, which every executable linking rt_core then needs.
target_compile_definitions(rt_core PUBLIC FENSTER_HEADER)
if(WIN32)
    target_link_libraries(rt_core PUBLIC gdi32)
elseif(APPLE)
    target_link_libraries(rt_core PUBLIC "-framework Cocoa")
else()
    find_package(X11 REQUIRED)
    target_link_libraries(rt_core PUBLIC X11::X11)
endif()

add_executable(application src/main.c)
target_link_libraries(application PRIVATE rt_core)

# OpenMP renders the image rows on all cores. The loop lives in rt_camera.c, so
# the flag goes on rt_core. Without it the pragma is ignored and the viewer still
# works, just single-threaded.
find_package(OpenMP COMPONENTS C)
if(OpenMP_C_FOUND)
    # Pass the flag to the compiler driver for linking too (rather than linking
    # OpenMP::OpenMP_C) so the MinGW build's -static picks the static libgomp
    # instead of depending on libgomp-1.dll. INTERFACE hands the link flag to
    # every executable that links rt_core.
    target_compile_options(rt_core PRIVATE ${OpenMP_C_FLAGS})
    target_link_options(rt_core INTERFACE ${OpenMP_C_FLAGS})
endif()

# Each examples/<name>.c becomes its own executable named <name>.
file(GLOB EXAMPLE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/examples/*.c")
foreach(example_src IN LISTS EXAMPLE_SOURCES)
    get_filename_component(example_name "${example_src}" NAME_WE)
    add_executable(${example_name} "${example_src}")
    target_link_libraries(${example_name} PRIVATE rt_core)
endforeach()

# WebGPU window backend (include/rt_gpu.h, src/gpu/). It is a separate target so
# rt_core never depends on a GPU library. The implementation is wgpu-native,
# downloaded prebuilt for the current platform; its own webgpu.h is used, since
# the header has to match the library version exactly.
option(RT_WEBGPU "Build the WebGPU window backend (downloads wgpu-native)" ON)
if(RT_WEBGPU AND APPLE)
    message(WARNING "RT_WEBGPU: macOS is not supported yet; skipping the WebGPU backend")
    set(RT_WEBGPU OFF)
endif()
if(RT_WEBGPU)
    set(RT_WGPU_VERSION "v29.0.1.1")
    if(WIN32 AND MSVC)
        set(RT_WGPU_PACKAGE "windows-x86_64-msvc")
        set(RT_WGPU_SHA256 "7e67d7445c42aeb85e30f88930fd8d7d83ee769e3390aeb1ada75ebf3cf78132")
    elseif(WIN32)
        set(RT_WGPU_PACKAGE "windows-x86_64-gnu")
        set(RT_WGPU_SHA256 "d471e3614733c1d4ddd61bfd19868356477d0d37bf531bf8c6cb64a7f579bd2a")
    else()
        set(RT_WGPU_PACKAGE "linux-x86_64")
        set(RT_WGPU_SHA256 "95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a")
    endif()
    FetchContent_Declare(
        wgpu_native
        URL "https://github.com/gfx-rs/wgpu-native/releases/download/${RT_WGPU_VERSION}/wgpu-${RT_WGPU_PACKAGE}-release.zip"
        URL_HASH "SHA256=${RT_WGPU_SHA256}"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(wgpu_native)

    # Windows links the DLL (copied next to the executable below); Linux links
    # the static library, which needs these system libraries.
    if(WIN32)
        add_library(wgpu_native SHARED IMPORTED)
        set_target_properties(wgpu_native PROPERTIES
            IMPORTED_LOCATION "${wgpu_native_SOURCE_DIR}/lib/wgpu_native.dll")
        if(MSVC)
            set_target_properties(wgpu_native PROPERTIES
                IMPORTED_IMPLIB "${wgpu_native_SOURCE_DIR}/lib/wgpu_native.dll.lib")
        else()
            set_target_properties(wgpu_native PROPERTIES
                IMPORTED_IMPLIB "${wgpu_native_SOURCE_DIR}/lib/libwgpu_native.dll.a")
        endif()
    else()
        add_library(wgpu_native STATIC IMPORTED)
        set_target_properties(wgpu_native PROPERTIES
            IMPORTED_LOCATION "${wgpu_native_SOURCE_DIR}/lib/libwgpu_native.a")
        find_package(Threads REQUIRED)
        target_link_libraries(wgpu_native INTERFACE Threads::Threads ${CMAKE_DL_LIBS} m)
    endif()
    target_include_directories(wgpu_native INTERFACE "${wgpu_native_SOURCE_DIR}/include")

    add_library(rt_gpu STATIC src/gpu/rt_gpu.c)
    target_include_directories(rt_gpu PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_compile_definitions(rt_gpu PUBLIC FENSTER_HEADER)
    target_link_libraries(rt_gpu PUBLIC wgpu_native)
    if(WIN32)
        target_link_libraries(rt_gpu PUBLIC gdi32)
    else()
        find_package(X11 REQUIRED)
        target_link_libraries(rt_gpu PUBLIC X11::X11)
    endif()

    # Standalone demo. It compiles fenster's implementation itself rather than
    # linking rt_core, so it builds on its own.
    add_executable(webgpu_demo src/gpu/webgpu_demo.c src/rt_fenster.c)
    target_link_libraries(webgpu_demo PRIVATE rt_gpu)
    if(NOT WIN32)
        target_link_libraries(webgpu_demo PRIVATE m)
    endif()
    if(WIN32)
        add_custom_command(TARGET webgpu_demo POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${wgpu_native_SOURCE_DIR}/lib/wgpu_native.dll" $<TARGET_FILE_DIR:webgpu_demo>)
    endif()

    # The viewer presents through WebGPU when it is built in (see src/main.c),
    # and falls back to fenster's own drawing if no adapter is found at run time.
    target_link_libraries(application PRIVATE rt_gpu)
    target_compile_definitions(application PRIVATE RT_WEBGPU)
    if(WIN32)
        add_custom_command(TARGET application POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${wgpu_native_SOURCE_DIR}/lib/wgpu_native.dll" $<TARGET_FILE_DIR:application>)
    endif()
endif()
