### Build steps

Use a Release build for anything you want to run at speed: it enables `-O3` and
link-time optimization, which the per-pixel loop depends on.

```bash
#Release (recommended)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

#Debug (unoptimized, for stepping through in a debugger)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

The interactive viewer (`application`) renders rows on all cores when OpenMP is
available. GCC ships it; if CMake does not find it, the viewer still builds and
runs single-threaded.

### Run

```bash
#Interactive viewer: W/A/S/D to move, hold left mouse to look, Esc to quit
./build/application

#Examples write a PPM image to stdout
./build/viewport_2_sphere_raycast > image.ppm
```

### Windows build (cross-compiled from WSL / Linux)

Needs the MinGW-w64 cross compiler: `sudo apt install mingw-w64`

```bash
#Release (recommended)
cmake -S . -B build_windows -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/mingw-w64-x86_64.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build_windows

#Debug
cmake -S . -B build_windows -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/mingw-w64-x86_64.cmake -DCMAKE_BUILD_TYPE=Debug
cmake --build build_windows
```

This produces `build_windows/application.exe`, a native Windows program that runs without WSL.
OpenMP and the MinGW runtime are linked statically, so no extra DLLs need to ship with it.

Uses clang formatter for style choices read the .clang-format file for more info
```bash
clang-format -i src/*.c include/*.h
```
