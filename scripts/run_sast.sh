#!/usr/bin/env bash
set -euo pipefail

PHASE="${1:-before}"
mkdir -p "reports/$PHASE" build

echo "=== Cppcheck ==="
cppcheck --enable=warning,style,performance,portability \
  --inconclusive --std=c11 src/ \
  2>&1 | tee "reports/$PHASE/cppcheck.log"

echo "=== GCC Static Analyzer ==="
gcc -std=c11 -O0 -g -Wall -Wextra -fanalyzer \
  -fdiagnostics-color=never -c src/session_log.c \
  -o build/session_log-analysis.o \
  2>&1 | tee "reports/$PHASE/gcc-analyzer.log"

echo "=== Reports saved ==="
ls -lh "reports/$PHASE/"
