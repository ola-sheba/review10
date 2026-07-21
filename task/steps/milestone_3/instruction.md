# Milestone 3: Report Statistical Anomalies

Implement the `report` subcommand. Milestones 1 and 2 behavior must still pass.

## Command

```bash
/app/build/kalman_analyzer report \
  --cache-dir /app/data/cache \
  --smooth-dir /app/data/smooth \
  --out /app/output/analysis_report.json
```

## Residuals and standardized scores

For each run (iterate cache files named `run_*.json` only), using cached `series.y` and smoothed `timesteps[i].position`:

- Residual \(r_i = y_i - \text{position}_i\)
- Residual mean and sample standard deviation over the run (population variance divisor \(N\))
- Standardized score \(z_i = (r_i - \text{mean}) / \text{std}\); if \(\text{std} = 0\), use \(z_i = 0\)

## Anomaly intervals

Flag a **maximal contiguous index interval** where \(|z_i| > 3\) for at least **3 consecutive** indices. Emit one object per interval, sorted by `start_index` ascending within each run:

| Field | Type |
|-------|------|
| `start_index` | integer (0-based) |
| `end_index` | integer inclusive |
| `start_t` | `series.t[start_index]` |
| `end_t` | `series.t[end_index]` |

## Report schema (`/app/output/analysis_report.json`)

| Field | Type |
|-------|------|
| `generated_at_utc` | ISO-8601 UTC `YYYY-MM-DDTHH:MM:SSZ` (set when the report is written) |
| `runs` | array of per-run objects (sorted by `run_id` ascending) |
| `summary` | object |

Per-run object:

| Field | Type |
|-------|------|
| `run_id` | string |
| `residual_mean` | number, 6 decimals |
| `residual_std` | number, 6 decimals |
| `max_abs_z` | number, 6 decimals |
| `anomaly_intervals` | array (may be empty), sorted by `start_index` |
| `anomaly_count` | integer, equals `len(anomaly_intervals)` |

`summary` object:

| Field | Meaning |
|-------|---------|
| `total_runs` | count of runs processed |
| `runs_with_anomalies` | runs with at least one interval |
| `total_anomaly_points` | sum over intervals of `(end_index - start_index + 1)` (inclusive point count per interval) |
| `worst_run_id` | `run_id` with the largest `max_abs_z`; if tied, choose the lexicographically smallest `run_id` |

All report floats use **6 decimal places**.

## Verifier checks (Milestone 3)

1. `report` exits `0` and writes `/app/output/analysis_report.json` matching the schema.
2. Per-run statistics and anomaly intervals match the reference rules within **`1e-4`** absolute tolerance on floats.
3. `summary` fields are consistent with `runs`, including `worst_run_id`.
4. The `runs` array is sorted by `run_id` ascending; each `anomaly_intervals` array is sorted by `start_index`.
5. `generated_at_utc` matches `YYYY-MM-DDTHH:MM:SSZ`.
6. Milestones 1 and 2 commands still pass when re-run.
