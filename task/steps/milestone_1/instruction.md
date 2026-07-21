# Milestone 1: Fetch Flask Experiment Data

Complete the C++ CLI at `/app` that talks to the local Flask lab API on `http://127.0.0.1:5000`. Build `/app/build/kalman_analyzer` with CMake; API contracts are in `/app/docs/api-reference.md`. This task has later milestones (`smooth`, `report`); implement only the requirements below.

Implement the `fetch` subcommand. It must download every experiment run from the lab API and store reproducible local snapshots plus a manifest index.

## Command

```bash
/app/build/kalman_analyzer fetch --base-url http://127.0.0.1:5000 --out-dir /app/data/cache
```

Exit `0` on success, `1` on operational failure, `2` on invalid usage.

## API usage

Use the endpoints in `/app/docs/api-reference.md`:

1. `GET /api/v1/experiments` to enumerate runs.
2. For each `run_id`, `GET /api/v1/experiments/{run_id}/meta` and `GET /api/v1/experiments/{run_id}/series`.

## Manifest index

After all per-run files are written, create **`/app/data/cache/manifest.json`** with:

| Field | Type | Requirement |
|-------|------|-------------|
| `fetched_at_utc` | string | Same stamp used on every per-run file (`YYYY-MM-DDTHH:MM:SSZ`) |
| `api_version` | string | Copied from the experiments list response |
| `seed` | integer | Copied from the experiments list response |
| `run_count` | integer | Number of runs fetched |
| `run_ids` | array of strings | All `run_id` values, sorted ascending lexicographically |

## Per-run cache file contract

For each run, write **`/app/data/cache/{run_id}.json`** (exactly one file per run, filename equals `run_id`).

Top-level JSON object:

| Field | Type | Requirement |
|-------|------|-------------|
| `run_id` | string | Matches manifest entry |
| `meta` | object | Exact JSON body from the meta endpoint |
| `series` | object | Exact JSON body from the series endpoint (`t` and `y` arrays, equal length) |
| `fetched_at_utc` | string | Same ISO-8601 UTC timestamp as `manifest.json` |

Numeric values copied from the API must be preserved; when writing derived numbers use **6 decimal places** (half-up rounding).

## Output directory hygiene

After a successful fetch, `/app/data/cache/` must contain **only** `manifest.json` and the per-run `{run_id}.json` files (no other entries).

## Build

After editing sources under `/app`:

```bash
cmake -S /app -B /app/build -DCMAKE_BUILD_TYPE=Release
cmake --build /app/build --target kalman_analyzer -j"$(nproc)"
```

## Verifier checks (Milestone 1)

1. `fetch` exits `0` and creates `manifest.json` plus one cache file per manifest run.
2. `manifest.json` fields match the live experiments list (`api_version`, `seed`, sorted `run_ids`, `run_count`).
3. Each cache file contains `run_id`, `meta`, `series`, and `fetched_at_utc`; `meta` and `series` match live API responses.
4. All per-run files share the same `fetched_at_utc` as `manifest.json`.
5. The cache directory contains no files other than `manifest.json` and `{run_id}.json`.
6. Anti-cheat: deleting cache and re-fetching reproduces series arrays matching the API.
