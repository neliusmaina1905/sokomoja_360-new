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

cmake -S "$ROOT" -B "$BUILD" "${GENERATOR_ARGS[@]}" \
  -DCMAKE_C_COMPILER="${CC:-clang}" \
  -DCMAKE_CXX_COMPILER="${CXX:-clang++}" \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DENABLE_ASAN=ON \
  -DENABLE_UBSAN=ON \
  -DENABLE_FUZZERS=ON \
  -DBUILD_TESTS=OFF

cmake --build "$BUILD" --parallel "$(nproc)"

mkdir -p "${OUT:?OUT must be set by ClusterFuzzLite}"

find "$BUILD" -type f -perm -111 -name "fuzz_*" -exec cp {} "$OUT/" \;

echo "Copied fuzz targets to $OUT:"
ls -lah "$OUT"
