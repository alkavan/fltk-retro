# Testing

The CTest suite and the unit tests live in one binary, `retro_tests`, built
when `RETRO_BUILD_TESTS` is ON (the default for a top-level build).

```sh
ctest --test-dir build
./build/tests/retro_tests            # all unit tests in one binary
# ./build/tests/retro_tests --list
# ./build/tests/retro_tests --filter args
# ./build/tests/retro_tests --filter 'theme.*'
```

`ctest` also runs a few `retro_demo` checks (`--help`, `--version`, and
rejected option values).

## Display

The tests need an X display, because FLTK opens the display when it starts,
even for tests that never show a window. On CI and on headless machines, run
them under Xvfb:

```sh
xvfb-run -a ctest --test-dir build --output-on-failure
```

A test may open a window or a dialog. Such a test must close it on its own,
without user input and without relying on a window manager: it drives the
dialog from a timer, for example, and ends the modal loop itself.
