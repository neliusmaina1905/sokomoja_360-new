# Fuzzing

Fuzzers live in `fuzz/` and call the same C++ parser, router, validation, migration, analytics, review, and message code used by the CLI and tests. They are libFuzzer-compatible and can be combined with ASan/UBSan when Clang is available.

## Build fuzzers

```bash
cmake -S . -B build-fuzz \
  -DCMAKE_C_COMPILER=clang \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DENABLE_FUZZERS=ON \
  -DENABLE_ASAN=ON \
  -DENABLE_UBSAN=ON \
  -DBUILD_TESTS=ON
cmake --build build-fuzz
```

## Targets

- `fuzz_route_dispatch`
- `fuzz_upload_metadata`
- `fuzz_search_query`
- `fuzz_listing_json`
- `fuzz_verification_metadata`
- `fuzz_report_parser`
- `fuzz_legacy_migration`
- `fuzz_message_review`
- `fuzz_composite_workflow`

## Instrumentation note

When `ENABLE_FUZZERS=ON` and Clang is used, CMake builds a separate `sokomoja_core_fuzz` library with `-fsanitize=fuzzer-no-link`. The individual fuzzer executables link that instrumented core library with `-fsanitize=fuzzer`, so fuzzing reaches the same implementation used by CLI/tests rather than only instrumenting a thin wrapper. ASan/UBSan/MSan options still apply through the shared sanitizer helper.

## Example runs

```bash
./build-fuzz/fuzz_route_dispatch fuzz/corpus/route -max_total_time=30
./build-fuzz/fuzz_upload_metadata fuzz/corpus/upload -max_total_time=30
./build-fuzz/fuzz_listing_json fuzz/corpus/listing -max_total_time=30
./build-fuzz/fuzz_composite_workflow fuzz/corpus/composite -max_total_time=30
```

If a sanitizer finding appears, copy the generated `crash-*` file into a reproduction directory and run the same fuzzer with that file as input. Do not minimize away domain context too aggressively; route ordering, legacy migration fields, and MIME/extension conflicts are intentionally realistic execution paths.
