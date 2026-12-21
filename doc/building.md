# Building

Needs CMake 3.16+, Ninja and a C++20 compiler; on Linux the X11 development
packages FLTK needs (and the OpenGL ones for OpenGL rendering support). The dependencies are source trees in `deps/`
(git-ignored) and are built statically with the project:

```sh
git clone --branch release-1.4.5 --depth 1 https://github.com/fltk/fltk.git deps/fltk

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
ninja -C build
ctest --test-dir build
./build/demo/retro_demo
```

| Option | Default | |
|---|---|---|
| `RETRO_WITH_GL` | ON if OpenGL is found, else OFF | OpenGL rendering support (FLTK's `fltk_gl`, `Fl_Gl_Window`) for applications and the framework. Enabled by default when OpenGL (and GLU) is found on the system, disabled otherwise; `-DRETRO_WITH_GL=ON` or `OFF` overrides the default. When disabled, or when FLTK has no OpenGL, `make_logo` draws the About box logo in software |
| `RETRO_BUILD_DEMO` | ON (off as a subproject) | build `retro_demo` and `examples/hello` |
| `RETRO_BUILD_TESTS` | ON (off as a subproject) | build `retro_tests` and the CTest suite |
| `RETRO_INSTALL_DEMO` | ON (off as a subproject) | install `retro_demo` with `cmake --install` |
| `RETRO_INSTALL` | ON (off as a subproject) | install the library, headers, fonts, license, CMake package, and the bundled FLTK |
| `RETRO_FLTK_DIR` | `deps/fltk` | the FLTK 1.4 source tree to build (also for a parent project that has one elsewhere) |
| `RETRO_SYSTEM_FLTK` | OFF | use an installed FLTK 1.4 instead of `deps/fltk` |

## Installing

`cmake --install` writes the static library and headers, the CMake package
(`lib/cmake/FLTKRetro`, with a version file), the fonts in
`share/FLTKRetro/fonts`, and the license in `share/doc/FLTKRetro`. Library,
include and data directories follow `GNUInstallDirs`.

With the bundled `deps/fltk` (the default), FLTK's own headers, libraries,
`fltk-config`, and CMake package are installed too, because the static
library links them. Install that build into a prefix of its own so it does
not replace a system FLTK:

```sh
cmake --install build --prefix "$HOME/opt/fltk-retro"
```

To install into a system prefix such as `/usr/local`, build against the
system's FLTK 1.4 instead; then only FLTK Retro is installed:

```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DRETRO_SYSTEM_FLTK=ON
ninja -C build
sudo cmake --install build --prefix /usr/local
```

When this tree is added with `add_subdirectory`, `RETRO_INSTALL` is OFF:
installing the parent project installs only what it installs itself, such
as a program and its fonts with `retro_install()`.

Our own code builds with `-Wall -Wextra` and no warnings.

How a consumer finds the installed package, or adds this tree with
`add_subdirectory`, is in the [root README](../README.md#using-from-another-project).
Tests are in [Testing](testing.md). API docs are in
[Generating API docs](../README.md#generating-api-docs).
