# NeRvOuX: amuled, amuleapi and amulecmd of this fork, on top of the ngosang/amule image, which
# brings the users, the configuration and the supervisor. From the root of the repository:
#
#   docker build -t amule-nervoux -f packaging/docker/Dockerfile .

# Debian's release has to be the one of the base image: the programs use its libraries.
ARG BASE=ngosang/amule:latest

FROM debian:trixie-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
	build-essential cmake ninja-build pkg-config git ca-certificates python3 bison flex gettext \
	libwxgtk3.2-dev libglib2.0-dev libboost-dev libboost-system-dev libcrypto++-dev zlib1g-dev \
	libcurl4-openssl-dev libngtcp2-dev libngtcp2-crypto-gnutls-dev libgnutls28-dev binutils-dev \
	libreadline-dev
COPY . /src
WORKDIR /src
RUN cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr \
	-DBUILD_MONOLITHIC=OFF -DBUILD_ED2K=OFF -DBUILD_TESTING=OFF \
	-DBUILD_DAEMON=ON -DBUILD_AMULECMD=ON -DBUILD_AMULEAPI=ON \
	-DENABLE_UPNP=OFF -DENABLE_PCP=OFF -DENABLE_MEDIA_PROBE=OFF -DENABLE_VERSION_CHECK=OFF
# How many files to compile at once: about 1 GB of memory each.
ARG JOBS=4
RUN cmake --build build -j"$JOBS"
RUN DESTDIR=/out cmake --install build

FROM $BASE
USER root
RUN apt-get update && apt-get install -y --no-install-recommends \
	libwxbase3.2-1t64 libngtcp2-16 libngtcp2-crypto-gnutls8 libcrypto++8t64 libreadline8t64 \
	libcurl4t64 libglib2.0-0t64 && rm -rf /var/lib/apt/lists/*
COPY --from=build /out/usr/ /usr/
# Stop here, not at the first start, when a library is missing.
RUN ! ldd /usr/bin/amuled /usr/bin/amuleapi /usr/bin/amulecmd | grep 'not found'
COPY packaging/docker/fix-entrypoint.sh /tmp/fix-entrypoint.sh
# sed: a checkout on Windows may have CRLF.
RUN sed -i 's/\r$//' /tmp/fix-entrypoint.sh && sh /tmp/fix-entrypoint.sh && rm /tmp/fix-entrypoint.sh
