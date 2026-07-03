# Local verification performed

The source tree was checked in this environment with the following workflows:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Result: 13/13 CTest tests passed.

```bash
cmake -S . -B build-asan-gcc -DCMAKE_BUILD_TYPE=RelWithDebInfo -DENABLE_ASAN=ON -DENABLE_UBSAN=ON -DBUILD_TESTS=ON
cmake --build build-asan-gcc
ctest --test-dir build-asan-gcc --output-on-failure
```

Result: 13/13 CTest tests passed under GCC ASan/UBSan.

```bash
cmake -S . -B build-fuzz -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=RelWithDebInfo -DENABLE_FUZZERS=ON -DBUILD_TESTS=OFF
cmake --build build-fuzz
./build-fuzz/fuzz_search_query fuzz/corpus/search -runs=1
./build-fuzz/fuzz_verification_metadata fuzz/corpus/verification -runs=1
```

Result: fuzzer targets compiled and smoke-ran with the available Clang/libFuzzer runtime.
