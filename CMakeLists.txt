cmake_minimum_required(VERSION 3.27)
project(hello_world C)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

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

add_executable(hello_world src/main.c)
target_link_libraries(hello_world PRIVATE rt_core)

# Each examples/<name>.c becomes its own executable named <name>.
file(GLOB EXAMPLE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/examples/*.c")
foreach(example_src IN LISTS EXAMPLE_SOURCES)
    get_filename_component(example_name "${example_src}" NAME_WE)
    add_executable(${example_name} "${example_src}")
    target_link_libraries(${example_name} PRIVATE rt_core)
endforeach()
