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

# OpenMP renders the image rows on all cores. Without it the pragma in main.c is
# ignored and the viewer still works, just single-threaded.
find_package(OpenMP COMPONENTS C)
if(OpenMP_C_FOUND)
    # Pass the flag to the compiler driver for linking too (rather than linking
    # OpenMP::OpenMP_C) so the MinGW build's -static picks the static libgomp
    # instead of depending on libgomp-1.dll.
    target_compile_options(application PRIVATE ${OpenMP_C_FLAGS})
    target_link_options(application PRIVATE ${OpenMP_C_FLAGS})
endif()

# Each examples/<name>.c becomes its own executable named <name>.
file(GLOB EXAMPLE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/examples/*.c")
foreach(example_src IN LISTS EXAMPLE_SOURCES)
    get_filename_component(example_name "${example_src}" NAME_WE)
    add_executable(${example_name} "${example_src}")
    target_link_libraries(${example_name} PRIVATE rt_core)
endforeach()
