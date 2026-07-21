FROM python:3.13-slim-bookworm

ENV DEBIAN_FRONTEND=noninteractive
ENV TZ=UTC
WORKDIR /app

RUN apt-get update && apt-get install -y --no-install-recommends \
      build-essential \
      cmake \
      g++ \
      libcurl4-openssl-dev \
      curl \
      procps \
      psmisc \
      tmux \
      asciinema \
    && rm -rf /var/lib/apt/lists/*

RUN python3 -m pip install --no-cache-dir \
      flask==3.1.0 \
      requests==2.32.3

# Offline verifier wheel cache — test.sh installs from here (not agent site-packages).
RUN mkdir -p /opt/verifier-wheels \
    && python3 -m pip download --no-cache-dir -d /opt/verifier-wheels \
         pytest==8.4.1 pytest-json-ctrf==0.3.5

COPY data/generate_experiments.py /tmp/generate_experiments.py
COPY lab_api/ /app/lab_api/
RUN python3 /tmp/generate_experiments.py

COPY app/ /app/
COPY docs/ /app/docs/
COPY entrypoint.sh /entrypoint.sh
RUN chmod +x /entrypoint.sh

RUN cmake -S /app -B /app/build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build /app/build --target kalman_analyzer -j"$(nproc)" || true

RUN mkdir -p /app/data/cache /app/data/smooth /app/output /logs/verifier /logs/agent \
    && chmod -R 777 /app /logs/verifier /logs/agent

ENV LAB_API_BASE=http://127.0.0.1:5000
EXPOSE 5000
ENTRYPOINT ["/entrypoint.sh"]
CMD ["sleep", "infinity"]
