# SokoMoja Native C++ Marketplace Engine

This repository is now a C++-first native marketplace processing engine derived from the original SokoMoja JavaScript/Next.js application. The active implementation is the root-level C++ project under `include/`, `src/`, `tests/`, `fuzz/`, `data/`, and `docs/`.

The original JavaScript application is preserved under `legacy-js/` as a behavioral reference only. The native project does not depend on Node.js and can be built independently with CMake.

## What the C++ engine models

The engine implements realistic marketplace backend behavior:

- API-style route dispatch with static and dynamic route priority
- Listing creation/update/archive/delete validation
- Seller and buyer records
- Upload metadata processing
- MIME, extension, size, and path reconciliation
- Search query parsing and listing filtering
- Verification document metadata processing
- Report parsing and admin analytics aggregation
- Review parsing
- Message thread parsing
- JSON-backed persistence helpers
- Legacy social-field migration
- Audit-log model for admin mutations
- Second-pass marketplace repository workflows, listing lifecycle policy, route workflow engine, data-quality auditor, scenario catalog, and composite workflow fuzzer

## Build normally

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## Build with ASan/UBSan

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

## Build with MSan

MSan requires Clang and MSan-compatible runtime libraries. See `docs/sanitizer-builds.md` for details.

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

## Native source footprint

The second pass expands the native side to more than 8,000 meaningful C++/header lines across `include/`, `src/`, `tests/`, and `fuzz/`, with 90+ C++/header files. The scenario catalog and scenario runner are native C++ test/fuzz fixtures, not generated build output.

## Build fuzzers

```bash
cmake -S . -B build-fuzz \
  -DCMAKE_C_COMPILER=clang \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DENABLE_FUZZERS=ON \
  -DENABLE_ASAN=ON \
  -DENABLE_UBSAN=ON
cmake --build build-fuzz
```

Example:

```bash
./build-fuzz/fuzz_route_dispatch fuzz/corpus/route -max_total_time=30
./build-fuzz/fuzz_upload_metadata fuzz/corpus/upload -max_total_time=30
```

## CLI examples

```bash
./build/sokomoja_native route GET /api/listings/all
./build/sokomoja_native route GET /api/admin/listings
./build/sokomoja_native route GET /api/listings/seller-info
./build/sokomoja_native route POST /api/listings/create data/seed_listings.json
./build/sokomoja_native validate-upload photo.jpg image/jpeg 204800
./build/sokomoja_native validate-upload video.mp4 video/mp4 10485760
./build/sokomoja_native search "category=maize&county=Baringo&minPrice=100&maxPrice=5000"
./build/sokomoja_native analytics data/seed_reports.json
./build/sokomoja_native verify-doc front.jpg back.jpg national_id
./build/sokomoja_native migrate-social data/seed_users.json
```

## Modeled route set

The C++ router models admin, listing, seller, verification, auth, message, review, and migration routes from the original API surface. See `docs/route-parity.md` for the full list and priority notes.

## Sanitizer/crash-hunting policy

This project is sanitizer-ready but does not intentionally plant memory bugs or artificial crash triggers. The native code deliberately keeps realistic parsing, routing, validation, migration, and upload-processing paths so tests and fuzzers can explore meaningful C++ execution paths and discover real issues if they exist.
