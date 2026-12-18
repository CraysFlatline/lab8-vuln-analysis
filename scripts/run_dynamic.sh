#!/usr/bin/env bash
set -euo pipefail

PHASE="${1:-before}"
DIR="reports/$PHASE"
mkdir -p "$DIR"

make all asan

: > "$DIR/valgrind.log"
: > "$DIR/asan.log"

run_case() {
    local log="$1"
    local name="$2"
    local rc=0
    shift 2

    echo "=== $name ===" >> "$log"
    "$@" >> "$log" 2>&1 || rc=$?
    echo "Exit code: $rc" >> "$log"
}

LONG_NOTE=$(printf 'X%.0s' {1..24})

for tool in valgrind asan; do
    if [ "$tool" = "valgrind" ]; then
        cmd=(valgrind
             --leak-check=full
             --show-leak-kinds=all
             --error-exitcode=42
             ./build/session_log)
    else
        cmd=(env ASAN_OPTIONS=detect_leaks=1:halt_on_error=1
             ./build/session_log_asan)
    fi

    log="$DIR/$tool.log"

    run_case "$log" "Show sessions" "${cmd[@]}" show
    run_case "$log" "Add valid note" "${cmd[@]}" note mfa_verified
    run_case "$log" "Find token" "${cmd[@]}" find vpn_audit
    run_case "$log" "Close session" "${cmd[@]}" close 102
    run_case "$log" "Boundary note" "${cmd[@]}" note "$LONG_NOTE"
done

echo "=== Reports saved ==="
ls -lh "$DIR"
