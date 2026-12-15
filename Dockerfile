# Build stage: compile the sis binary
FROM ubuntu:24.04 AS build

RUN apt-get update \
    && apt-get install -y --no-install-recommends g++ cmake make pkg-config libpqxx-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt ./
COPY include/ include/
COPY src/ src/

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build

# Test stage: builds and runs the unit tests (docker build --target test .)
FROM build AS test

RUN apt-get update \
    && apt-get install -y --no-install-recommends libgtest-dev \
    && rm -rf /var/lib/apt/lists/*

COPY tests/ tests/

RUN cmake -S . -B build-tests -DBUILD_TESTS=ON \
    && cmake --build build-tests \
    && ctest --test-dir build-tests --output-on-failure

# Runtime stage: the binary and the libraries it needs, no compiler
FROM ubuntu:24.04

RUN apt-get update \
    && apt-get install -y --no-install-recommends libpqxx-7.8t64 \
    && rm -rf /var/lib/apt/lists/*

# sis writes its log to /var/log/sis, start.sh mounts a volume there
RUN useradd --create-home --shell /usr/sbin/nologin sis \
    && mkdir -p /var/log/sis \
    && chown sis:sis /var/log/sis

COPY --from=build /src/build/sis /usr/local/bin/sis

USER sis
ENTRYPOINT ["sis"]
CMD ["--help"]
