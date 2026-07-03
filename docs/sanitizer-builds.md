# Sanitizer builds

The native SokoMoja engine is intended to be built and tested under sanitizers so real implementation issues can be discovered through normal tests and fuzzing. The project does not contain intentional hidden crash triggers. The second pass keeps parser, upload, route, verification, report, message/review, migration, and scenario-runner paths reachable under tests and fuzzers.

## ASan + UBSan

```bash
cmake -S . -B build-asan \
  -DCMAKE_C_COMPILER=clang \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DENABLE_ASAN=ON \
  -DENABLE_UBSAN=ON \
  -DBUILD_TESTS=ON
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

## MSan

MemorySanitizer requires Clang and instrumented C/C++ runtime libraries. If your distribution does not provide an MSan-instrumented standard library, use a Clang toolchain/container prepared for MSan.

```bash
cmake -S . -B build-msan \
  -DCMAKE_C_COMPILER=clang \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DENABLE_MSAN=ON \
  -DBUILD_TESTS=ON
cmake --build build-msan
ctest --test-dir build-msan --output-on-failure
```

## Normal debug build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Sanitizer reports should be reproduced by saving the input, rebuilding with the same sanitizer options, and re-running the CLI, unit test, or fuzzer target that consumed the input.
