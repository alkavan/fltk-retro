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
