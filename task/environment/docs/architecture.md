# Kalman Experiment Analyzer — Architecture

The workspace under `/app` contains:

- `lab_api/` — Flask service exposing deterministic experiment runs on loopback port 5000.
- C++ sources and CMake project for `kalman_analyzer`.
- `data/cache/` — local snapshots written by the analyzer `fetch` command.
- `data/smooth/` — per-run smoother outputs from `smooth`.
- `output/` — final JSON reports from `report`.

The analyzer is a single binary with subcommands. Build with CMake into `/app/build/kalman_analyzer`.

`kalman.cpp` only parses experiment metadata (`meta_from_json`). Agents implement the RTS smoother in `smooth.cpp` and anomaly reporting in `report.cpp`.
