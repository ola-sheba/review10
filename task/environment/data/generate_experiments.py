#!/usr/bin/env python3
"""Build deterministic experiment fixtures for the lab API (seed=42)."""

from __future__ import annotations

import json
import math
import random
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "lab_api" / "data"
SEED = 42
N_STEPS = 60

RUNS = [
    {
        "run_id": "run_alpha",
        "label": "thermal_probe_a",
        "sample_rate_hz": 10.0,
        "q_process": 0.02,
        "r_measurement": 0.35,
        "x0_position": 0.0,
        "x0_velocity": 0.15,
        "p0_position_variance": 1.0,
        "p0_velocity_variance": 0.25,
        "anomaly_spike": (40, 42, 4.5),
    },
    {
        "run_id": "run_beta",
        "label": "pressure_trace_b",
        "sample_rate_hz": 5.0,
        "q_process": 0.05,
        "r_measurement": 0.8,
        "x0_position": 2.0,
        "x0_velocity": -0.05,
        "p0_position_variance": 0.5,
        "p0_velocity_variance": 0.1,
        "anomaly_spike": None,
    },
    {
        "run_id": "run_gamma",
        "label": "vibration_gamma",
        "sample_rate_hz": 20.0,
        "q_process": 0.01,
        "r_measurement": 0.2,
        "x0_position": -1.0,
        "x0_velocity": 0.08,
        "p0_position_variance": 0.8,
        "p0_velocity_variance": 0.2,
        "anomaly_spike": (25, 27, -3.8),
    },
    {
        "run_id": "run_delta",
        "label": "control_baseline",
        "sample_rate_hz": 10.0,
        "q_process": 0.03,
        "r_measurement": 0.5,
        "x0_position": 1.5,
        "x0_velocity": 0.0,
        "p0_position_variance": 0.6,
        "p0_velocity_variance": 0.15,
        "anomaly_spike": None,
    },
]


def simulate_run(spec: dict, rng: random.Random) -> dict:
    dt = 1.0 / float(spec["sample_rate_hz"])
    pos = float(spec["x0_position"])
    vel = float(spec["x0_velocity"])
    t_vals: list[float] = []
    y_vals: list[float] = []
    for i in range(N_STEPS):
        t = round(i * dt, 6)
        noise = rng.gauss(0.0, math.sqrt(float(spec["r_measurement"])))
        y = pos + noise
        spike = spec.get("anomaly_spike")
        if spike is not None:
            s, e, mag = spike
            if s <= i <= e:
                y += mag
        t_vals.append(t)
        y_vals.append(round(y, 6))
        pos += vel * dt
    meta = {
        "run_id": spec["run_id"],
        "label": spec["label"],
        "sample_rate_hz": spec["sample_rate_hz"],
        "dt": round(dt, 6),
        "q_process": spec["q_process"],
        "r_measurement": spec["r_measurement"],
        "x0_position": spec["x0_position"],
        "x0_velocity": spec["x0_velocity"],
        "p0_position_variance": spec["p0_position_variance"],
        "p0_velocity_variance": spec["p0_velocity_variance"],
        "n_timesteps": N_STEPS,
    }
    series = {"t": t_vals, "y": y_vals}
    return {"meta": meta, "series": series}


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    rng = random.Random(SEED)
    manifest_runs = []
    for spec in RUNS:
        payload = simulate_run(spec, rng)
        rid = spec["run_id"]
        manifest_runs.append(
            {
                "run_id": rid,
                "label": spec["label"],
                "sample_rate_hz": spec["sample_rate_hz"],
                "n_timesteps": N_STEPS,
            }
        )
        (OUT / f"{rid}_meta.json").write_text(
            json.dumps(payload["meta"], indent=2) + "\n", encoding="utf-8"
        )
        (OUT / f"{rid}_series.json").write_text(
            json.dumps(payload["series"], indent=2) + "\n", encoding="utf-8"
        )
    manifest = {"runs": manifest_runs, "api_version": "v1", "seed": SEED}
    (OUT / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"wrote {len(manifest_runs)} runs under {OUT}")


if __name__ == "__main__":
    main()
