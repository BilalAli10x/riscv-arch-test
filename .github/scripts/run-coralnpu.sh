#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Run one ACT ELF on the Coral NPU highmem Verilator testbench.
#
# Usage: run-coralnpu.sh [--sim <path>] [--cycles <n>] [--trace <fst>] --elf <elf>
# The simulator is found with --sim, $CORALNPU_SIM, or coralnpu_rvv_highmem_sim on PATH.
#
# The testbench exits 0 when the core halts (mpause) and 1 when it faults (ebreak). It also exits 0
# when the cycle limit is reached, so that case is reported here as a failure.

set -uo pipefail

SIM="${CORALNPU_SIM:-coralnpu_rvv_highmem_sim}"
CYCLES=5000000
TRACE=""
ELF=""
while [ $# -gt 0 ]; do
  case "$1" in
  --sim)
    SIM="$2"
    shift 2
    ;;
  --cycles)
    CYCLES="$2"
    shift 2
    ;;
  --trace)
    TRACE="$2"
    shift 2
    ;;
  --elf) shift ;; # run_tests.py appends the ELF path after --elf
  *)
    ELF="$1"
    shift
    ;;
  esac
done

[ -n "$ELF" ] || {
  echo "run-coralnpu.sh: no ELF given" >&2
  exit 2
}
[ -f "$ELF" ] || {
  echo "run-coralnpu.sh: no such ELF: $ELF" >&2
  exit 2
}
command -v "$SIM" >/dev/null || {
  echo "run-coralnpu.sh: no simulator '$SIM' (run install-coralnpu.sh)" >&2
  exit 2
}

args=(--binary "$ELF" --backdoor_load --cycles "$CYCLES")
[ -n "$TRACE" ] && args+=(--trace_file "$TRACE")

TEST_FILE="$(basename "$ELF" .elf).S"
out=$("$SIM" "${args[@]}" 2>&1)
simrc=$?
printf '%s\n' "$out"

# The tests have no console, so the summary line comes from the simulator result.
if [ "$simrc" -eq 0 ] && grep -q 'loop limit' <<<"$out"; then
  echo "run-coralnpu.sh: cycle limit ($CYCLES) reached before the core halted" >&2
  exit 1
elif [ "$simrc" -eq 0 ]; then
  printf 'RVCP-SUMMARY: TEST PASSED - Test File "%s"\n' "$TEST_FILE"
else
  printf 'RVCP-SUMMARY: TEST FAILED - Test File "%s"\n' "$TEST_FILE"
fi
exit "$simrc"
