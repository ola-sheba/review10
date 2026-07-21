"""Deterministic experiment API for the Kalman analyzer task."""

from __future__ import annotations

import json
from pathlib import Path

from flask import Flask, jsonify

DATA_DIR = Path(__file__).resolve().parent / "data"

app = Flask(__name__)


def _load(name: str) -> dict:
    return json.loads((DATA_DIR / name).read_text(encoding="utf-8"))


@app.get("/healthz")
def healthz():
    return jsonify({"status": "ok"}), 200


@app.get("/api/v1/experiments")
def list_experiments():
    return jsonify(_load("manifest.json")), 200


@app.get("/api/v1/experiments/<run_id>/meta")
def experiment_meta(run_id: str):
    path = DATA_DIR / f"{run_id}_meta.json"
    if not path.is_file():
        return jsonify({"error": "not_found"}), 404
    return jsonify(json.loads(path.read_text(encoding="utf-8"))), 200


@app.get("/api/v1/experiments/<run_id>/series")
def experiment_series(run_id: str):
    path = DATA_DIR / f"{run_id}_series.json"
    if not path.is_file():
        return jsonify({"error": "not_found"}), 404
    return jsonify(json.loads(path.read_text(encoding="utf-8"))), 200


if __name__ == "__main__":
    app.run(host="127.0.0.1", port=5000, threaded=True)
