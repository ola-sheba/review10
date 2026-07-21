#!/bin/bash
set -uo pipefail

LOG=/tmp/entrypoint.log
exec >>"$LOG" 2>&1
echo "===== kalman lab entrypoint $(date) ====="

PIDFILE=/tmp/flask.pid
mkdir -p /app/data/cache /app/data/smooth /app/output

(
    cd /app/lab_api
    while true; do
        if ! curl -fs --max-time 2 http://127.0.0.1:5000/healthz >/dev/null 2>&1; then
            python3 app.py >>/tmp/flask.log 2>&1 &
            echo "$!" >"$PIDFILE"
        fi
        sleep 1
    done
) &

exec "$@"
