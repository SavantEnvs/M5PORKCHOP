#!/usr/bin/env bash
#
# mayhem/test.sh — RUN this repo's OWN functional test suite (already built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

# Upstream's native Unity suites (test/test_*/, `pio test -e native`), built by build.sh into
# mayhem/out/<suite>. Each runner prints Unity's summary line "<N> Tests <F> Failures <I> Ignored";
# a suite that prints no summary (crashed, or neutered) counts as one failure.
OUT="$SRC/mayhem/out"
# Upstream tests that fail at upstream HEAD itself: their fixture sentences carry wrong NMEA checksums
# (e.g. "...,47.0,M,,*47" — the real GPGGA example is "...,46.9,M,,*47"), so the checksum check the
# test exercises correctly rejects them. Counted as skipped; any OTHER failure fails the suite.
KNOWN_FAIL=" test_gps_nmea:test_checksum_valid_gpgga test_gps_nmea:test_checksum_minimal_valid \
 test_gps_nmea:test_sentence_extraction_basic test_gps_nmea:test_sentence_extraction_multiple_in_stream "
passed=0; failed=0; skipped=0; suites=0
for d in "$SRC"/test/test_*/; do
  t=$(basename "$d")
  suites=$((suites + 1))
  if [ ! -x "$OUT/$t" ]; then
    echo "MISSING test runner $OUT/$t (mayhem/build.sh should have built it)" >&2
    failed=$((failed + 1)); continue
  fi
  log=$("$OUT/$t" 2>&1); rc=$?
  printf '%s\n' "$log" | grep -E ':(FAIL|IGNORE)' || true
  summary=$(printf '%s\n' "$log" | grep -E '^[0-9]+ Tests [0-9]+ Failures [0-9]+ Ignored' | tail -1)
  if [ -z "$summary" ]; then
    echo "$t: no Unity summary (exit $rc)" >&2
    failed=$((failed + 1)); continue
  fi
  read -r n _ f _ i _ <<<"$summary"
  echo "$t: $summary (exit $rc)"
  known=0
  for name in $(printf '%s\n' "$log" | sed -n 's/^[^:]*:[0-9]*:\([A-Za-z0-9_]*\):FAIL.*/\1/p'); do
    case "$KNOWN_FAIL" in *" $t:$name "*) known=$((known + 1)); echo "  known upstream failure: $t:$name" ;; esac
  done
  passed=$((passed + n - f - i)); failed=$((failed + f - known)); skipped=$((skipped + i + known))
  if [ "$f" -eq "$known" ] && [ "$rc" -ne "$f" ]; then failed=$((failed + 1)); fi
done
[ "$suites" -gt 0 ] || { echo "no test suites found" >&2; failed=1; }
emit_ctrf "unity" "$passed" "$failed" "$skipped"
