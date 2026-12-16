# docker build -f docker/romano-room/Dockerfile -t romano-room .
FROM opensauce04/azahar-build-environment:latest AS builder

COPY ./ /var/romano-src/
WORKDIR /var/romano-build
RUN cmake /var/romano-src -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DENABLE_QT=OFF \
        -DENABLE_BARISTA=OFF \
        -DENABLE_GDBSTUB=OFF \
        -DENABLE_TESTS=OFF \
        -DENABLE_ROOM=ON \
        -DENABLE_ROOM_STANDALONE=ON && \
    cmake --build . --target citra_room_standalone

FROM debian:trixie
RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates iputils-ping net-tools && \
    rm -rf /var/lib/apt/lists/*

COPY --from=builder /var/romano-build/bin/Release/romano-room /usr/local/bin/
COPY LICENSE.txt misc/licenses/gplv2.txt /usr/share/doc/romano-room/
ENTRYPOINT ["/usr/local/bin/romano-room"]
