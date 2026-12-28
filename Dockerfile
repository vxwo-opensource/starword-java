# syntax=docker/dockerfile:1.4

FROM crazymax/osxcross:14.5-ubuntu AS osxcross

FROM dockcross/manylinux_2_28-x64 AS build-linux
WORKDIR /work
COPY . /work
RUN cmake -B build -DCMAKE_BUILD_TYPE=Release . && \
    cmake --build build --config Release

FROM dockcross/manylinux_2_28-aarch64 AS build-linux-arm64
WORKDIR /work
COPY . /work
RUN cmake -B build -DCMAKE_BUILD_TYPE=Release . && \
    cmake --build build --config Release

FROM ubuntu:22.04 as build-drawin
WORKDIR /work
COPY . /work
ENV PATH="/osxcross/bin:$PATH"
ENV LD_LIBRARY_PATH="/osxcross/lib:$LD_LIBRARY_PATH"
RUN sed -i_bak 's/archive.ubuntu.com/mirrors.tuna.tsinghua.edu.cn/g' /etc/apt/sources.list
RUN sed -i_bak 's/security.ubuntu.com/mirrors.tuna.tsinghua.edu.cn/g' /etc/apt/sources.list
RUN apt-get update && apt-get install -y cmake clang lld
RUN --mount=type=bind,from=osxcross,source=/osxcross,target=/osxcross \
    <<EOF
    cd /work
    x86_64-apple-darwin23.6-cmake -B build-x86 -DCMAKE_BUILD_TYPE=Release .
    x86_64-apple-darwin23.6-cmake --build build-x86 --config Release
    aarch64-apple-darwin23.6-cmake -B build-arm -DCMAKE_BUILD_TYPE=Release .
    aarch64-apple-darwin23.6-cmake --build build-arm --config Release
EOF

FROM dockcross/windows-static-x64 AS build-windows
WORKDIR /work
COPY . /work
RUN cmake -B build -DCMAKE_BUILD_TYPE=Release . && \
    cmake --build build --config Release

FROM dockcross/windows-arm64 AS build-windows-arm64
WORKDIR /work
COPY . /work
RUN cmake -B build -DCMAKE_BUILD_TYPE=Release . && \
    cmake --build build --config Release

FROM ubuntu:20.04
WORKDIR /native
COPY --from=build-drawin /work/src/main/resources/native/ /native/
COPY --from=build-windows /work/src/main/resources/native/ /native/
COPY --from=build-windows-arm64 /work/src/main/resources/native/ /native/
COPY --from=build-linux /work/src/main/resources/native/ /native/
COPY --from=build-linux-arm64 /work/src/main/resources/native/ /native/
