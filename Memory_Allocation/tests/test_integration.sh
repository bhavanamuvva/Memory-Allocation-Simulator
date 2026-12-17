#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

check_success() {
    local log="$1" jobs="$2" timer="$3"
    grep -qx "Completed Jobs: $jobs" "$log"
    grep -qx "Timer: $timer" "$log"
    test "$(grep -c '^Queue is empty\.$' "$log")" -eq 5
    grep -Eq '^0[[:space:]]+1024[[:space:]]+FALSE[[:space:]]*$' "$log"
    grep -qx 'Simulation completed successfully.' "$log"
    test "$(grep -c 'completed execution\.$' "$log")" -eq "$jobs"
    # Every started job must eventually be terminated.
    test "$(grep -c 'started with PID' "$log")" -eq "$jobs"
    test "$(grep -c 'terminated. PID' "$log")" -eq "$jobs"
}

for policy in first best next worst; do
    timeout 10 ./memory_simulator --policy "$policy" --fast > "$tmp/$policy.log"
    check_success "$tmp/$policy.log" 9 18
    echo "PASS: $policy fit, nine jobs, full memory recovery"
done

# Unsorted input: a low-priority job is alone at time 0; a higher-priority
# job arrives after its first quantum. It must stop before the new job runs.
printf '1,1,1,50\n0,3,3,100\n' > "$tmp/arrival.txt"
timeout 10 ./memory_simulator --policy first --input "$tmp/arrival.txt" --fast > "$tmp/arrival.log"
check_success "$tmp/arrival.log" 2 4
python3 - "$tmp/arrival.log" <<'PYTEST'
import sys
lines = open(sys.argv[1]).read().splitlines()
selected = [line for line in lines if line.startswith("Selected Job:")]
assert selected == ["Selected Job: 1", "Selected Job: 0", "Selected Job: 1", "Selected Job: 1"], selected
stop = next(i for i, line in enumerate(lines) if line.startswith("Job 1 suspended."))
new = next(i for i, line in enumerate(lines) if line.startswith("Job 0 started"))
assert stop < new, "previous worker must stop before the next worker starts"
PYTEST
echo "PASS: sorted arrivals and preemption when a higher-priority job arrives"

# Next Fit cursor must recover when a free block is coalesced with its neighbor.
printf '0,1,1,500\n0,1,2,200\n2,1,1,600\n' > "$tmp/merge.txt"
timeout 10 ./memory_simulator --policy next --input "$tmp/merge.txt" --fast > "$tmp/merge.log"
check_success "$tmp/merge.log" 3 4
echo "PASS: Next Fit after memory coalescing"

for invalid in '0,1,1,1025' '0,1,0,10' '0,4,1,10' 'bad data' '0,1,1,10,junk' '0,1,1,10,1,0,0,0' '0,1,1,10,0' '9999999999999,1,1,10'; do
    printf '%s\n' "$invalid" > "$tmp/invalid.txt"
    if timeout 10 ./memory_simulator --policy first --input "$tmp/invalid.txt" --fast > "$tmp/invalid.log" 2>&1; then
        echo "FAIL: accepted invalid input: $invalid" >&2
        exit 1
    else
        test "$?" -eq 1
    fi
    grep -q 'Invalid job' "$tmp/invalid.log"
done
echo "PASS: invalid job entries rejected"

# Run from a directory without the worker executable.
if (cd "$tmp" && timeout 10 "$root/memory_simulator" --policy first --input "$root/input/jobs.txt" --fast) > "$tmp/missing.log" 2>&1; then
    echo 'FAIL: missing worker reported success' >&2
    exit 1
else
    test "$?" -eq 1
fi
grep -q 'Worker exited before starting' "$tmp/missing.log"
! grep -q 'Simulation completed successfully' "$tmp/missing.log"
echo "PASS: missing worker is reported as failure"

printf '1\n' | timeout 10 ./memory_simulator --fast > "$tmp/menu.log"
check_success "$tmp/menu.log" 9 18
echo 'PASS: interactive menu'
