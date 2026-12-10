# Cross-compile a native Windows x86_64 .exe from Linux / WSL with MinGW-w64.
#
#   Install:  sudo apt install mingw-w64
#   Use:      cmake -S . -B build_windows -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/mingw-w64-x86_64.cmake
#
# Set MINGW_ROOT (environment or -D) to a toolchain prefix whose bin/ holds the
# x86_64-w64-mingw32-* tools when they are not on PATH (e.g. an llvm-mingw tarball).

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(GRAMARYE_MINGW_TRIPLE x86_64-w64-mingw32)

if(NOT MINGW_ROOT AND DEFINED ENV{MINGW_ROOT})
    set(MINGW_ROOT "$ENV{MINGW_ROOT}")
endif()
set(MINGW_ROOT "${MINGW_ROOT}" CACHE PATH "Optional MinGW-w64 toolchain prefix (the directory containing bin/)")

set(_mingw_hints "")
if(MINGW_ROOT)
    list(APPEND _mingw_hints "${MINGW_ROOT}/bin")
endif()

# Debian/Ubuntu install -posix and -win32 variants (plus an unsuffixed alternative).
# Prefer -posix: winpthreads gives C11/pthread support. clang covers llvm-mingw.
find_program(GRAMARYE_MINGW_CC
    NAMES ${GRAMARYE_MINGW_TRIPLE}-gcc-posix ${GRAMARYE_MINGW_TRIPLE}-gcc ${GRAMARYE_MINGW_TRIPLE}-clang
    HINTS ${_mingw_hints})
if(NOT GRAMARYE_MINGW_CC)
    message(FATAL_ERROR
        "MinGW-w64 compiler (${GRAMARYE_MINGW_TRIPLE}-gcc) not found.\n"
        "Install it in WSL with:  sudo apt install mingw-w64\n"
        "or point MINGW_ROOT at a toolchain prefix that has bin/${GRAMARYE_MINGW_TRIPLE}-gcc.")
endif()

get_filename_component(_mingw_bin "${GRAMARYE_MINGW_CC}" DIRECTORY)
get_filename_component(_mingw_cc_name "${GRAMARYE_MINGW_CC}" NAME)
if(_mingw_cc_name MATCHES "clang$")
    string(REGEX REPLACE "clang$" "clang++" _mingw_cxx_name "${_mingw_cc_name}")
else()
    string(REPLACE "-gcc" "-g++" _mingw_cxx_name "${_mingw_cc_name}")
endif()

set(CMAKE_C_COMPILER   "${GRAMARYE_MINGW_CC}")
set(CMAKE_CXX_COMPILER "${_mingw_bin}/${_mingw_cxx_name}")
find_program(GRAMARYE_MINGW_WINDRES NAMES ${GRAMARYE_MINGW_TRIPLE}-windres llvm-windres HINTS "${_mingw_bin}")
if(GRAMARYE_MINGW_WINDRES)
    set(CMAKE_RC_COMPILER "${GRAMARYE_MINGW_WINDRES}")
endif()

# Look for target headers/libs only in the MinGW sysroot, and host tools on the host.
get_filename_component(_mingw_prefix "${_mingw_bin}" DIRECTORY)
set(CMAKE_FIND_ROOT_PATH "${_mingw_prefix}/${GRAMARYE_MINGW_TRIPLE}" "/usr/${GRAMARYE_MINGW_TRIPLE}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# Link libgcc / libstdc++ / winpthread statically so the .exe runs on a plain
# Windows install without shipping MinGW DLLs next to it.
set(CMAKE_EXE_LINKER_FLAGS_INIT    "-static")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-static-libgcc -static-libstdc++")
