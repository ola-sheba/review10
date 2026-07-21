#!/bin/bash

# Verifier-only deps — installed from offline wheels (see environment/Dockerfile).
python3 -m pip install --no-cache-dir --break-system-packages --no-index \
    --find-links=/opt/verifier-wheels \
    pytest==8.4.1 \
    pytest-json-ctrf==0.3.5

mkdir -p /logs/verifier /logs/agent

if [ "$PWD" = "/" ]; then
    echo "Error: No working directory set." >&2
    exit 1
fi

pkill -9 -f 'python3 app.py' >/dev/null 2>&1 || true
fuser -k 5000/tcp >/dev/null 2>&1 || true
sleep 1
if ! curl -fs --max-time 2 http://127.0.0.1:5000/healthz >/dev/null 2>&1; then
    cd /app/lab_api && python3 app.py >>/tmp/flask.log 2>&1 &
fi

for _ in $(seq 1 90); do
    if curl -fs --max-time 2 http://127.0.0.1:5000/healthz >/dev/null 2>&1; then
        break
    fi
    sleep 0.5
done

python3 -m pytest \
    -o cache_dir=/tmp/pytest_cache \
    --ctrf /logs/verifier/ctrf.json \
    /tests/test_m3.py -rA

if [ $? -eq 0 ]; then
    echo 1 > /logs/verifier/reward.txt
else
    echo 0 > /logs/verifier/reward.txt
fi
