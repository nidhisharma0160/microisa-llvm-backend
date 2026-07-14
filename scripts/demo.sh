#!/usr/bin/env bash
# Compiles every example kernel to MicroISA assembly and prints the
# instruction-count reduction from the optimization passes.
set -u

here="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
llc="${here}/build/tools/microisa-llc/microisa-llc"

for f in "${here}"/examples/*.ll; do
  echo "==================== $(basename "$f") ===================="
  "$llc" --verify "$f"
  echo
done

echo "==================== instruction reduction ===================="
bash "${here}/scripts/measure.sh"
