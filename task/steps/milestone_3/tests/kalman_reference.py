"""Reference Kalman/RTS, fetch, and report helpers for verifier expectations."""

from __future__ import annotations

import json
import math
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

import requests

BASE = "http://127.0.0.1:5000"
RTOL = 1e-4
ATOL = 1e-6
Z_THRESHOLD = 3.0
MIN_CONSECUTIVE = 3


def round6(v: float) -> float:
    return round(float(v), 6)


def utc_now_iso() -> str:
    return datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


def _mat2_mul(a: list[list[float]], b: list[list[float]]) -> list[list[float]]:
    return [
        [a[0][0] * b[0][0] + a[0][1] * b[1][0], a[0][0] * b[0][1] + a[0][1] * b[1][1]],
        [a[1][0] * b[0][0] + a[1][1] * b[1][0], a[1][0] * b[0][1] + a[1][1] * b[1][1]],
    ]


def _mat2_vec(a: list[list[float]], v: list[float]) -> list[float]:
    return [a[0][0] * v[0] + a[0][1] * v[1], a[1][0] * v[0] + a[1][1] * v[1]]


def _mat2_add(a: list[list[float]], b: list[list[float]]) -> list[list[float]]:
    return [[a[0][0] + b[0][0], a[0][1] + b[0][1]], [a[1][0] + b[1][0], a[1][1] + b[1][1]]]


def _mat2_inv(a: list[list[float]]) -> list[list[float]]:
    det = a[0][0] * a[1][1] - a[0][1] * a[1][0]
    return [[a[1][1] / det, -a[0][1] / det], [-a[1][0] / det, a[0][0] / det]]


def rts_smooth(meta: dict[str, Any], t: list[float], y: list[float]) -> list[dict[str, float]]:
    dt = float(meta["dt"])
    q = float(meta["q_process"])
    r = float(meta["r_measurement"])
    f = [[1.0, dt], [0.0, 1.0]]
    h = [1.0, 0.0]
    qm = [[q * dt**4 / 4.0, q * dt**3 / 2.0], [q * dt**3 / 2.0, q * dt**2]]
    n = len(y)
    x = [float(meta["x0_position"]), float(meta["x0_velocity"])]
    p = [
        [float(meta["p0_position_variance"]), 0.0],
        [0.0, float(meta["p0_velocity_variance"])],
    ]
    xs_f: list[list[float]] = []
    ps_f: list[list[list[float]]] = []
    xs_p: list[list[float]] = []
    ps_p: list[list[list[float]]] = []

    for k in range(n):
        x = _mat2_vec(f, x)
        p = _mat2_add(_mat2_mul(_mat2_mul(f, p), [[f[0][0], f[1][0]], [f[0][1], f[1][1]]]), qm)
        xs_p.append(x[:])
        ps_p.append([row[:] for row in p])
        innov = y[k] - (h[0] * x[0] + h[1] * x[1])
        s = (
            h[0] * (p[0][0] * h[0] + p[0][1] * h[1])
            + h[1] * (p[1][0] * h[0] + p[1][1] * h[1])
            + r
        )
        k0 = (p[0][0] * h[0] + p[0][1] * h[1]) / s
        k1 = (p[1][0] * h[0] + p[1][1] * h[1]) / s
        x[0] += k0 * innov
        x[1] += k1 * innov
        p[0][0] -= k0 * (h[0] * p[0][0] + h[1] * p[1][0])
        p[0][1] -= k0 * (h[0] * p[0][1] + h[1] * p[1][1])
        p[1][0] -= k1 * (h[0] * p[0][0] + h[1] * p[1][0])
        p[1][1] -= k1 * (h[0] * p[0][1] + h[1] * p[1][1])
        xs_f.append(x[:])
        ps_f.append([row[:] for row in p])

    out: list[dict[str, float]] = [{} for _ in range(n)]
    x = xs_f[-1][:]
    p = [row[:] for row in ps_f[-1]]
    for k in range(n - 1, -1, -1):
        out[k] = {
            "t": round6(t[k]),
            "y": round6(y[k]),
            "position": round6(x[0]),
            "velocity": round6(x[1]),
            "position_std": round6(math.sqrt(max(p[0][0], 0.0))),
            "velocity_std": round6(math.sqrt(max(p[1][1], 0.0))),
        }
        if k == 0:
            break
        km = k - 1
        xp = _mat2_vec(f, xs_f[km])
        pp = _mat2_add(_mat2_mul(_mat2_mul(f, ps_f[km]), [[f[0][0], f[1][0]], [f[0][1], f[1][1]]]), qm)
        c = _mat2_mul(p, [[f[0][0], f[1][0]], [f[0][1], f[1][1]]])
        g = _mat2_mul(c, _mat2_inv(pp))
        dx = [x[0] - xp[0], x[1] - xp[1]]
        x[0] = xs_f[km][0] + g[0][0] * dx[0] + g[0][1] * dx[1]
        x[1] = xs_f[km][1] + g[1][0] * dx[0] + g[1][1] * dx[1]
        p[0][0] = ps_f[km][0][0] + g[0][0] * (p[0][0] - pp[0][0]) + g[0][1] * (p[1][0] - pp[1][0])
        p[0][1] = ps_f[km][0][1] + g[0][0] * (p[0][1] - pp[0][1]) + g[0][1] * (p[1][1] - pp[1][1])
        p[1][0] = ps_f[km][1][0] + g[1][0] * (p[0][0] - pp[0][0]) + g[1][1] * (p[1][0] - pp[1][0])
        p[1][1] = ps_f[km][1][1] + g[1][0] * (p[0][1] - pp[0][1]) + g[1][1] * (p[1][1] - pp[1][1])
    return out


def fetch_reference(base_url: str, out_dir: Path) -> None:
    out_dir.mkdir(parents=True, exist_ok=True)
    manifest = requests.get(f"{base_url}/api/v1/experiments", timeout=10).json()
    stamp = utc_now_iso()
    run_ids: list[str] = []
    for run in manifest["runs"]:
        rid = run["run_id"]
        run_ids.append(rid)
        meta = requests.get(f"{base_url}/api/v1/experiments/{rid}/meta", timeout=10).json()
        series = requests.get(f"{base_url}/api/v1/experiments/{rid}/series", timeout=10).json()
        payload = {
            "run_id": rid,
            "meta": meta,
            "series": series,
            "fetched_at_utc": stamp,
        }
        (out_dir / f"{rid}.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
    run_ids.sort()
    index = {
        "fetched_at_utc": stamp,
        "api_version": manifest["api_version"],
        "seed": manifest["seed"],
        "run_count": len(run_ids),
        "run_ids": run_ids,
    }
    (out_dir / "manifest.json").write_text(json.dumps(index, indent=2) + "\n", encoding="utf-8")


def smooth_reference(cache_dir: Path, out_dir: Path) -> None:
    out_dir.mkdir(parents=True, exist_ok=True)
    for path in sorted(cache_dir.glob("run_*.json")):
        data = json.loads(path.read_text(encoding="utf-8"))
        meta = data["meta"]
        t = data["series"]["t"]
        y = data["series"]["y"]
        steps = rts_smooth(meta, t, y)
        out = {
            "run_id": meta["run_id"],
            "sample_rate_hz": round6(meta["sample_rate_hz"]),
            "timesteps": steps,
        }
        (out_dir / f"{meta['run_id']}.json").write_text(json.dumps(out, indent=2) + "\n", encoding="utf-8")


def report_reference(cache_dir: Path, smooth_dir: Path) -> dict[str, Any]:
    runs_out = []
    total_anomaly_points = 0
    runs_with = 0
    worst_run_id = ""
    worst_max_abs_z = -1.0
    for cache_path in sorted(cache_dir.glob("run_*.json")):
        cache = json.loads(cache_path.read_text(encoding="utf-8"))
        rid = cache["run_id"]
        smooth = json.loads((smooth_dir / f"{rid}.json").read_text(encoding="utf-8"))
        t = cache["series"]["t"]
        y = cache["series"]["y"]
        positions = [step["position"] for step in smooth["timesteps"]]
        residuals = [y[i] - positions[i] for i in range(len(y))]
        mean = sum(residuals) / len(residuals)
        var = sum((r - mean) ** 2 for r in residuals) / len(residuals)
        std = math.sqrt(var) if var > 0 else 0.0
        z = [0.0 if std == 0 else (r - mean) / std for r in residuals]
        max_abs_z = max(abs(v) for v in z) if z else 0.0
        intervals: list[dict[str, Any]] = []
        start: int | None = None
        for i, zi in enumerate(z):
            if abs(zi) > Z_THRESHOLD:
                if start is None:
                    start = i
            else:
                if start is not None and i - start >= MIN_CONSECUTIVE:
                    intervals.append(
                        {
                            "start_index": start,
                            "end_index": i - 1,
                            "start_t": round6(t[start]),
                            "end_t": round6(t[i - 1]),
                        }
                    )
                    total_anomaly_points += i - start
                start = None
        if start is not None and len(z) - start >= MIN_CONSECUTIVE:
            intervals.append(
                {
                    "start_index": start,
                    "end_index": len(z) - 1,
                    "start_t": round6(t[start]),
                    "end_t": round6(t[-1]),
                }
            )
            total_anomaly_points += len(z) - start
        intervals.sort(key=lambda row: row["start_index"])
        if intervals:
            runs_with += 1
        peak = round6(max_abs_z)
        if peak > worst_max_abs_z or (
            peak == worst_max_abs_z and (not worst_run_id or rid < worst_run_id)
        ):
            worst_max_abs_z = peak
            worst_run_id = rid
        runs_out.append(
            {
                "run_id": rid,
                "residual_mean": round6(mean),
                "residual_std": round6(std),
                "max_abs_z": peak,
                "anomaly_intervals": intervals,
                "anomaly_count": len(intervals),
            }
        )
    runs_out.sort(key=lambda r: r["run_id"])
    return {
        "generated_at_utc": utc_now_iso(),
        "runs": runs_out,
        "summary": {
            "total_runs": len(runs_out),
            "runs_with_anomalies": runs_with,
            "total_anomaly_points": total_anomaly_points,
            "worst_run_id": worst_run_id,
        },
    }


def list_run_ids() -> list[str]:
    manifest = requests.get(f"{BASE}/api/v1/experiments", timeout=10).json()
    return [r["run_id"] for r in manifest["runs"]]
