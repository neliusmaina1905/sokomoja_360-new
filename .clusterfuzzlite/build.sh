#!/usr/bin/env bash
set -euo pipefail
set -x

ROOT="${SRC:-$(cd "$(dirname "$0")/.." && pwd)}"
BUILD="$ROOT/build-cfl"

echo "SOKOMOJA_BUILD_FINGERPRINT=forced-msan-validation-ldflags-safe"
echo "SRC=$ROOT"
echo "OUT=${OUT:-unset}"

rm -rf "$BUILD"
mkdir -p "$BUILD"

cd "$ROOT"

if command -v ninja >/dev/null 2>&1; then
  GENERATOR_ARGS=(-G Ninja)
else
  GENERATOR_ARGS=(-G "Unix Makefiles")
fi

strip_conflicting_sanitizers() {
  echo "$1" \
    | sed 's/-fsanitize=address//g' \
    | sed 's/-fsanitize-address-use-after-scope//g' \
    | sed 's/-fsanitize=undefined//g' \
    | sed 's/-fsanitize=memory//g' \
    | sed 's/-fsanitize-memory-track-origins=[0-9]*//g'
}

BASE_CFLAGS="$(strip_conflicting_sanitizers "${CFLAGS:-}")"
BASE_CXXFLAGS="$(strip_conflicting_sanitizers "${CXXFLAGS:-}")"
BASE_LDFLAGS="$(strip_conflicting_sanitizers "${LDFLAGS:-}")"

export CFLAGS="$BASE_CFLAGS -fsanitize=memory -fsanitize-memory-track-origins=2 -fno-omit-frame-pointer -O1 -g"
export CXXFLAGS="$BASE_CXXFLAGS -fsanitize=memory -fsanitize-memory-track-origins=2 -fno-omit-frame-pointer -O1 -g"
export LDFLAGS="$BASE_LDFLAGS -fsanitize=memory -fsanitize-memory-track-origins=2"

echo "FORCED_CFLAGS=$CFLAGS"
echo "FORCED_CXXFLAGS=$CXXFLAGS"
echo "FORCED_LDFLAGS=$LDFLAGS"

cmake -S "$ROOT" -B "$BUILD" "${GENERATOR_ARGS[@]}" \
  -DCMAKE_C_COMPILER="${CC:-clang}" \
  -DCMAKE_CXX_COMPILER="${CXX:-clang++}" \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DENABLE_ASAN=OFF \
  -DENABLE_UBSAN=OFF \
  -DENABLE_MSAN=ON \
  -DENABLE_FUZZERS=ON \
  -DBUILD_TESTS=OFF

cmake --build "$BUILD" --parallel "$(nproc)"

mkdir -p "${OUT:?OUT must be set by ClusterFuzzLite}"

find "$BUILD" -type f -perm -111 -name "fuzz_*" ! -name "*.o" -exec cp {} "$OUT/" \;

echo "Copied fuzz targets to $OUT:"
find "$OUT" -maxdepth 1 -type f -perm -111 -name "fuzz_*" -printf "%f\n" | sort

TARGET_COUNT="$(find "$OUT" -maxdepth 1 -type f -perm -111 -name "fuzz_*" | wc -l)"
echo "SOKOMOJA_FUZZ_TARGET_COUNT=$TARGET_COUNT"

if [ "$TARGET_COUNT" -ne 9 ]; then
  echo "ERROR: expected exactly 9 fuzz targets, got $TARGET_COUNT" >&2
  exit 1
fi

if [ ! -x "$OUT/fuzz_verification_metadata" ]; then
  echo "ERROR: fuzz_verification_metadata is missing from ClusterFuzzLite output" >&2
  exit 1
fi
