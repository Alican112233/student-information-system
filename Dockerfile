# Dockerfile - C++ Student Information System (multi-stage build)
#
# Stage 1 (build)   compiles the CLI with CMake + libpqxx.
# Stage 2 (test)    builds and runs the GoogleTest suite. Only used by
#                   scripts/test.sh (docker build --target test); a normal
#                   "docker build" skips it.
# Stage 3 (runtime) contains only the runtime libraries and the binary, so the
#                   image is small. This is the image pushed to Docker Hub.

# ---------- Stage 1: build ----------
FROM ubuntu:24.04 AS build

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
 && apt-get install -y --no-install-recommends \
        build-essential cmake pkg-config libpqxx-dev \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt ./
COPY include/ include/
COPY src/ src/

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSIS_BUILD_TESTS=OFF \
 && cmake --build build -j"$(nproc)"

# ---------- Stage 2: tests ----------
FROM build AS test

RUN apt-get update \
 && apt-get install -y --no-install-recommends libgtest-dev \
 && rm -rf /var/lib/apt/lists/*

COPY tests/ tests/
RUN cmake -S . -B build-test -DCMAKE_BUILD_TYPE=Debug -DSIS_BUILD_TESTS=ON \
 && cmake --build build-test -j"$(nproc)"

# DB_* variables are passed by scripts/test.sh; without them the
# integration tests are skipped and only the unit tests run.
CMD ["ctest", "--test-dir", "build-test", "--output-on-failure"]

# ---------- Stage 3: runtime ----------
FROM ubuntu:24.04 AS runtime

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
 && apt-get install -y --no-install-recommends libpqxx-7.8t64 \
 && rm -rf /var/lib/apt/lists/*

# Run as an unprivileged user
RUN useradd --system --create-home --shell /usr/sbin/nologin sis
COPY --from=build /src/build/sis /usr/local/bin/sis
RUN mkdir -p /home/sis/logs && chown sis:sis /home/sis/logs

USER sis
WORKDIR /home/sis
# Log file of the application (sis log shows its last lines)
ENV SIS_LOG_FILE=/home/sis/logs/sis.log

LABEL org.opencontainers.image.title="sis-project-app" \
      org.opencontainers.image.description="C++ CLI Student Information System (PostgreSQL / libpqxx)"

ENTRYPOINT ["sis"]
CMD ["--help"]
