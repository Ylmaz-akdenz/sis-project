# Build stage: compile the sis binary
FROM ubuntu:24.04 AS build

RUN apt-get update \
    && apt-get install -y --no-install-recommends g++ cmake make \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt ./
COPY include/ include/
COPY src/ src/

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build

# Runtime stage: only the binary, no compiler
FROM ubuntu:24.04

RUN useradd --create-home --shell /usr/sbin/nologin sis

COPY --from=build /src/build/sis /usr/local/bin/sis

USER sis
ENTRYPOINT ["sis"]
CMD ["--help"]
