# Dockerfile - C++ Student Information System (multi-stage build)
#
# Stage 1 compiles the CLI with CMake + libpqxx.
# Stage 2 contains only the runtime libraries and the binary, so the image is small.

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

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
 && cmake --build build -j"$(nproc)"

# ---------- Stage 2: runtime ----------
FROM ubuntu:24.04 AS runtime

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
 && apt-get install -y --no-install-recommends libpqxx-7.8t64 \
 && rm -rf /var/lib/apt/lists/*

# Run as an unprivileged user
RUN useradd --system --create-home --shell /usr/sbin/nologin sis
COPY --from=build /src/build/sis /usr/local/bin/sis

USER sis
WORKDIR /home/sis

LABEL org.opencontainers.image.title="sis-project-app" \
      org.opencontainers.image.description="C++ CLI Student Information System (PostgreSQL / libpqxx)"

ENTRYPOINT ["sis"]
CMD ["--help"]
