#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
CXX=${CXX:-g++}
FLAGS=(-std=c++17 -O3 -march=native)
"$CXX" "${FLAGS[@]}" vendor/alf/app.cpp -o build/alf-reference
build/alf-reference | tee build/alf-reference.log
[[ $(grep -c 'TestVec check is...OK' build/alf-reference.log) == 233 ]]
! grep -q 'FAILED' build/alf-reference.log
"$CXX" "${FLAGS[@]}" -fPIC -shared redp.cpp -lcrypto -o build/libredp.so
python3 tests/smoke.py
"$CXX" "${FLAGS[@]}" tests/benchmark.cpp -lcrypto -pthread -o build/benchmark
build/benchmark "${1:-500}" "${2:-4}" | tee build/benchmark.log
