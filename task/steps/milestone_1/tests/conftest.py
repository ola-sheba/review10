import os
import time

import pytest
import requests

BASE = os.environ.get("LAB_API_BASE", "http://127.0.0.1:5000")


def _wait_for_health(timeout: float = 45.0) -> None:
    deadline = time.time() + timeout
    while time.time() < deadline:
        try:
            r = requests.get(f"{BASE}/healthz", timeout=2)
            if r.status_code == 200:
                return
        except requests.RequestException:
            pass
        time.sleep(0.5)
    raise RuntimeError("lab API did not become healthy")


@pytest.fixture(autouse=True)
def _api_ready():
    _wait_for_health()
    yield
