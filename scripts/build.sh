#!/usr/bin/env bash
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build="${here}/build"
llvm_dir="${LLVM_DIR:-/usr/lib/llvm-14/lib/cmake/llvm}"

cmake -S "$here" -B "$build" -G Ninja \
  -DCMAKE_BUILD_TYPE="${BUILD_TYPE:-Release}" \
  -DLLVM_DIR="$llvm_dir" \
  -DCMAKE_C_COMPILER="${CC:-clang-14}" \
  -DCMAKE_CXX_COMPILER="${CXX:-clang++-14}" \
  "$@"

cmake --build "$build" -j"$(nproc)"
