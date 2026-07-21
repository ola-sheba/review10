# Milestone 2: Kalman Smoothing

Implement the `smooth` subcommand in `/app/src/smooth.cpp`. Milestone 1 `fetch` behavior must still pass.

## Command

```bash
/app/build/kalman_analyzer smooth --cache-dir /app/data/cache --out-dir /app/data/smooth
```

## Parsing helper

Use `meta_from_json(const nlohmann::json &meta)` from `/app/include/kalman_analyzer/kalman.hpp` to populate a `Meta` struct. **Do not** add RTS code to `kalman.cpp`; implement the smoother in `smooth.cpp`.

## State model (constant velocity, 1D position observed)

For each cached run, use `meta` fields:

- `dt` — time step
- `q_process` — process noise scale
- `r_measurement` — measurement noise variance
- `x0_position`, `x0_velocity` — initial state mean
- `p0_position_variance`, `p0_velocity_variance` — initial diagonal covariance

State vector \(x = [\text{position}, \text{velocity}]^T\).

\[
F = \begin{bmatrix}1 & dt \\ 0 & 1\end{bmatrix},\quad
H = \begin{bmatrix}1 & 0\end{bmatrix},\quad
Q = q\_process \begin{bmatrix}dt^4/4 & dt^3/2 \\ dt^3/2 & dt^2\end{bmatrix},\quad
R = r\_measurement
\]

Run a forward Kalman filter on measurements `series.y`, then a **Rauch–Tung–Striebel (RTS)** backward smoother. Use timestamps `series.t` only as output labels (uniform `dt` from meta).

Read only cache files named `run_*.json` (skip `manifest.json`).

## Output contract

Write **`/app/data/smooth/{run_id}.json`** per cached run:

| Field | Type | Requirement |
|-------|------|-------------|
| `run_id` | string | From meta |
| `sample_rate_hz` | number | From meta, 6 decimal places |
| `timesteps` | array | Length equals `meta.n_timesteps` |

Each `timesteps[i]` object:

| Field | Meaning |
|-------|---------|
| `t` | Timestamp from cache |
| `y` | Observed measurement |
| `position` | Smoothed position |
| `velocity` | Smoothed velocity |
| `position_std` | \(\sqrt{P_{00}}\) from smoothed covariance |
| `velocity_std` | \(\sqrt{P_{11}}\) from smoothed covariance |

All floating-point fields rounded to **6 decimal places**.

## Verifier checks (Milestone 2)

1. `smooth` exits `0` and creates one smooth file per cached `run_*.json` file.
2. Smoothed `position`, `velocity`, `position_std`, and `velocity_std` match the reference RTS implementation within absolute tolerance **`1e-4`** (values \(\geq 1e-4\)) or **`1e-6`** (values \(< 1e-4\)).
3. Each smooth file includes `sample_rate_hz` copied from cache `meta` (6 decimal places) and each `timesteps[i]` copies `t` and `y` from the cached series (6 decimal places).
4. Milestone 1 `fetch` requirements still hold when re-run.
