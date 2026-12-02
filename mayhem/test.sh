#!/usr/bin/env bash
# mayhem/test.sh — run upstream's DiligentCoreTest gtest suite (built by mayhem/build.sh with the
# project's normal flags) and report CTRF counts. The suite asserts parsed/converted/reflected
# values (shader preprocessing, HLSL->GLSL, SPIR-V reflection, serializers, math, containers).
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
cd "$SRC"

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

BIN="$SRC/mayhem/build-tests/Tests/DiligentCoreTest/DiligentCoreTest"
if [ ! -x "$BIN" ]; then
  echo "test runner $BIN missing — mayhem/build.sh must build it" >&2
  emit_ctrf gtest 0 1 0; exit 1
fi

# The tests load their fixtures relative to the assets directory.
OUT="$(mktemp -d)/gtest.json"
( cd "$SRC/Tests/DiligentCoreTest/assets" && "$BIN" --gtest_output="json:$OUT" > /tmp/diligent-test.log 2>&1 )
rc=$?
tail -5 /tmp/diligent-test.log
if [ ! -s "$OUT" ]; then
  echo "no gtest report produced (exit $rc)" >&2
  emit_ctrf gtest 0 1 0; exit 1
fi
read -r total failed skipped < <(python3 -I - "$OUT" <<'PY'
import json, sys
r = json.load(open(sys.argv[1]))
t = f = s = 0
for suite in r.get("testsuites", []):
    for c in suite.get("testsuite", []):
        t += 1
        if c.get("failures"): f += 1
        elif c.get("result") == "SKIPPED" or c.get("status") == "NOTRUN": s += 1
print(t, f, s)
PY
)
passed=$(( total - failed - skipped ))
if [ "$total" -eq 0 ] || [ "$passed" -le 0 ]; then failed=$(( failed + 1 )); fi
[ "$rc" -eq 0 ] || [ "$failed" -gt 0 ] || failed=1
emit_ctrf gtest "$passed" "$failed" "$skipped"
