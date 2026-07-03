#!/usr/bin/env bash
set -euo pipefail
set -x

ROOT="${SRC:-$(cd "$(dirname "$0")/.." && pwd)}"
BUILD="$ROOT/build-cfl"

rm -rf "$BUILD"
mkdir -p "$BUILD"

cd "$ROOT"

if command -v ninja >/dev/null 2>&1; then
  GENERATOR_ARGS=(-G Ninja)
else
  GENERATOR_ARGS=(-G "Unix Makefiles")
fi

ALL_FLAGS="${CFLAGS:-} ${CXXFLAGS:-}"

ENABLE_ASAN=OFF
ENABLE_UBSAN=OFF
ENABLE_MSAN=OFF

if echo "$ALL_FLAGS" | grep -q "sanitize=memory"; then
  ENABLE_MSAN=ON
elif echo "$ALL_FLAGS" | grep -q "sanitize=address"; then
  ENABLE_ASAN=ON
fi

if echo "$ALL_FLAGS" | grep -q "sanitize=undefined"; then
  ENABLE_UBSAN=ON
fi

# This repo's submitted PoCs are MSan PoCs, so default local/CFL behavior
# should be MemorySanitizer unless the platform explicitly provides another sanitizer.
if [ "$ENABLE_ASAN" = "OFF" ] && [ "$ENABLE_MSAN" = "OFF" ]; then
  ENABLE_MSAN=ON
fi

cmake -S "$ROOT" -B "$BUILD" "${GENERATOR_ARGS[@]}" \
  -DCMAKE_C_COMPILER="${CC:-clang}" \
  -DCMAKE_CXX_COMPILER="${CXX:-clang++}" \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DENABLE_ASAN="$ENABLE_ASAN" \
  -DENABLE_UBSAN="$ENABLE_UBSAN" \
  -DENABLE_MSAN="$ENABLE_MSAN" \
  -DENABLE_FUZZERS=ON \
  -DBUILD_TESTS=OFF

cmake --build "$BUILD" --parallel "$(nproc)"

mkdir -p "${OUT:?OUT must be set by ClusterFuzzLite}"

find "$BUILD" -type f -perm -111 -name "fuzz_*" ! -name "*.o" -exec cp {} "$OUT/" \;

echo "Copied fuzz targets to $OUT:"
ls -lah "$OUT"
