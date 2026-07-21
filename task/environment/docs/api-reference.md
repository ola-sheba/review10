# Lab Experiment API (v1)

Base URL: `http://127.0.0.1:5000`

## Health

`GET /healthz` → `200` with `{"status": "ok"}`.

## List experiments

`GET /api/v1/experiments`

Response:

```json
{
  "api_version": "v1",
  "seed": 42,
  "runs": [
    {
      "run_id": "run_alpha",
      "label": "thermal_probe_a",
      "sample_rate_hz": 10.0,
      "n_timesteps": 60
    }
  ]
}
```

## Run metadata

`GET /api/v1/experiments/{run_id}/meta`

Returns Kalman tuning fields:

| Field | Type | Meaning |
|-------|------|---------|
| `run_id` | string | Stable identifier |
| `label` | string | Human label |
| `sample_rate_hz` | number | Sampling rate |
| `dt` | number | `1 / sample_rate_hz` |
| `q_process` | number | Process noise scale |
| `r_measurement` | number | Measurement noise variance |
| `x0_position` | number | Initial position |
| `x0_velocity` | number | Initial velocity |
| `p0_position_variance` | number | Initial position variance |
| `p0_velocity_variance` | number | Initial velocity variance |
| `n_timesteps` | integer | Series length |

Unknown `run_id` → `404` with `{"error": "not_found"}`.

## Noisy series

`GET /api/v1/experiments/{run_id}/series`

```json
{
  "t": [0.0, 0.1, ...],
  "y": [0.12, 0.09, ...]
}
```

Arrays are equal length. Timestamps are seconds from run start.
