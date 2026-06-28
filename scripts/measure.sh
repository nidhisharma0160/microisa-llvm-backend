#!/usr/bin/env bash
# Emitted-instruction reduction from the optimization passes (register
# coalescing + peephole + dead-code elimination) versus naive lowering.

here="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
llc="${here}/build/tools/microisa-llc/microisa-llc"

count() { "$llc" "$@" 2>/dev/null | grep -cE '^	[a-z]'; }
pct() { awk -v b="$1" -v c="$2" 'BEGIN{ if (b>0) printf "%.1f%%", (b-c)*100.0/b; else printf "-" }'; }

printf '%-16s %10s %8s %10s\n' kernel optimized naive reduction
total_o=0
total_n=0
for f in "${here}"/examples/*.ll "${here}"/test/codegen/*.ll; do
  [ -e "$f" ] || continue
  name=$(basename "$f" .ll)
  o=$(count "$f"); o=${o:-0}
  n=$(count -disable-coalescing -disable-cleanup "$f"); n=${n:-0}
  total_o=$((total_o + o))
  total_n=$((total_n + n))
  printf '%-16s %10d %8d %10s\n' "$name" "$o" "$n" "$(pct "$n" "$o")"
done
printf '%-16s %10d %8d %10s\n' TOTAL "$total_o" "$total_n" "$(pct "$total_n" "$total_o")"
