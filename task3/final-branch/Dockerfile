# syntax=docker/dockerfile:1

# ==============================================================================
# Stage 1: Clean-room builder and headless test gate
# ==============================================================================
FROM docker.io/library/debian:trixie-slim AS builder

ARG CMAKE_VERSION=4.4.5
ARG BUILD_JOBS=""

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
      ca-certificates \
      g++ \
      libarchive-dev \
      libfreetype6-dev \
      libgif-dev \
      libgtest-dev \
      libjpeg-dev \
      libnode-dev \
      libpixman-1-dev \
      libpng-dev \
      libsdl2-dev \
      libsdl2-image-dev \
      libssl-dev \
      libtinyxml2-dev \
      libwebp-dev \
      libxi-dev \
      ninja-build \
      pkg-config \
      wget \
      zlib1g-dev && \
    rm -rf /var/lib/apt/lists/*

# Install Kitware CMake matching the container architecture (aarch64 or x86_64)
RUN ARCH="$(uname -m)" && \
    CMAKE_SH="/tmp/cmake-${CMAKE_VERSION}-linux-${ARCH}.sh" && \
    wget -qO "${CMAKE_SH}" \
      "https://github.com/Kitware/CMake/releases/download/v${CMAKE_VERSION}/cmake-${CMAKE_VERSION}-linux-${ARCH}.sh" && \
    chmod +x "${CMAKE_SH}" && \
    "${CMAKE_SH}" --skip-license --prefix=/usr/local --exclude-subdir && \
    rm -f "${CMAKE_SH}"

WORKDIR /src
COPY . .

# Configure and compile out-of-tree in /build
RUN cmake -S /src -B /build -G Ninja \
      -DCMAKE_BUILD_TYPE=Release \
      -DENABLE_TESTS=ON \
      -DCMAKE_CXX_SCAN_FOR_MODULES=OFF && \
    ninja -C /build ${BUILD_JOBS:+-j "${BUILD_JOBS}"}

# Gate the release build on 100% passing headless unit tests (25/25)
RUN set -e; \
    if ! DISPLAY="" ctest --test-dir /build --no-tests=error --output-on-failure > /tmp/ctest-output.txt 2>&1; then \
      cat /tmp/ctest-output.txt; \
      exit 1; \
    fi; \
    cat /tmp/ctest-output.txt; \
    grep -qE '100% tests passed(, 0 tests failed)? out of [1-9][0-9]*' /tmp/ctest-output.txt; \
    rm -f /tmp/ctest-output.txt

# Stage stripped binary and bundled runtime assets
RUN mkdir -p /opt/libresprite/bin && \
    cp /build/bin/libresprite /opt/libresprite/bin/libresprite && \
    strip /opt/libresprite/bin/libresprite && \
    cp -r /build/bin/data /opt/libresprite/bin/data

# ==============================================================================
# Stage 2: Minimal Debian 13 (trixie) runtime release image
# ==============================================================================
FROM docker.io/library/debian:trixie-slim AS runtime

ENV DEBIAN_FRONTEND=noninteractive \
    PATH="/opt/libresprite/bin:${PATH}"

RUN apt-get update && apt-get install -y --no-install-recommends \
      libarchive13t64 \
      libfreetype6 \
      libgif7 \
      libice6 \
      libjpeg62-turbo \
      libnode115 \
      libpixman-1-0 \
      libpng16-16t64 \
      libsdl2-2.0-0 \
      libsdl2-image-2.0-0 \
      libsm6 \
      libssl3t64 \
      libtinyxml2-11 \
      libwebp7 \
      libwebpdemux2 \
      libwebpmux3 \
      libx11-6 \
      libxcursor1 \
      libxext6 \
      libxi6 \
      libxxf86vm1 \
      zlib1g && \
    rm -rf /var/lib/apt/lists/*

COPY --from=builder /opt/libresprite /opt/libresprite

# Verify all shared libraries resolve and headless batch export works in the slim image
RUN ! ldd /opt/libresprite/bin/libresprite | grep -q "not found" && \
    SDL_VIDEODRIVER=dummy /opt/libresprite/bin/libresprite --version && \
    /opt/libresprite/bin/libresprite --batch \
      /opt/libresprite/bin/data/skins/default/sheet.png \
      --save-as /tmp/smoke.png && \
    test -s /tmp/smoke.png && \
    rm -f /tmp/smoke.png

ENTRYPOINT ["/opt/libresprite/bin/libresprite"]

