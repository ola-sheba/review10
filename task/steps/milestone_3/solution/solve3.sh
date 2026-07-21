#!/bin/bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
cp "$ROOT/files/fetch.cpp" /app/src/fetch.cpp
cp "$ROOT/files/smooth.cpp" /app/src/smooth.cpp
cp "$ROOT/files/report.cpp" /app/src/report.cpp
cmake -S /app -B /app/build -DCMAKE_BUILD_TYPE=Release
cmake --build /app/build --target kalman_analyzer -j"$(nproc)"
/app/build/kalman_analyzer fetch --base-url http://127.0.0.1:5000 --out-dir /app/data/cache
/app/build/kalman_analyzer smooth --cache-dir /app/data/cache --out-dir /app/data/smooth
/app/build/kalman_analyzer report \
  --cache-dir /app/data/cache \
  --smooth-dir /app/data/smooth \
  --out /app/output/analysis_report.json
