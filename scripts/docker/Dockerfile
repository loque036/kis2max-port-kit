# Build environment for LineageOS 14.1 (Android 7.1) on the ZTE Kis II Max (kis2max), 2026-12-09.
# cm-14.1 needs OpenJDK 8 and an old host toolchain: Ubuntu 16.04.
FROM ubuntu:16.04

ENV DEBIAN_FRONTEND=noninteractive
RUN dpkg --add-architecture i386 && apt-get update && apt-get install -y --no-install-recommends \
      bc bison build-essential ca-certificates ccache curl flex g++-multilib gcc-multilib git-core \
      gnupg gperf imagemagick lib32ncurses5-dev lib32readline6-dev lib32z1-dev libc6-dev-i386 \
      libesd0-dev liblz4-tool libncurses5-dev libsdl1.2-dev libssl-dev libwxgtk3.0-dev libxml2 \
      libxml2-utils lzop maven openjdk-8-jdk pngcrush python python3 rsync schedtool squashfs-tools \
      xsltproc zip unzip zlib1g-dev sudo less nano procps file cpio xz-utils pigz \
    && rm -rf /var/lib/apt/lists/*

RUN groupadd -g 1000 builder && useradd -m -u 1000 -g 1000 -s /bin/bash builder \
    && echo "builder ALL=(ALL) NOPASSWD:ALL" > /etc/sudoers.d/builder

# Jack (the 7.x Java compiler) runs as a server; keep its heap bounded
ENV USE_CCACHE=1 CCACHE_DIR=/ccache LC_ALL=C \
    ANDROID_JACK_VM_ARGS="-Dfile.encoding=UTF-8 -XX:+TieredCompilation -Xmx4g"
# Jack (cm-14.1) talks TLSv1/1.1 to its local server; newer openjdk-8 disables them.
RUN sed -i "s/^jdk.tls.disabledAlgorithms=SSLv3, TLSv1, TLSv1.1, /jdk.tls.disabledAlgorithms=SSLv3, /" /etc/java-8-openjdk/security/java.security

USER builder
ENV USER=builder HOME=/home/builder
WORKDIR /src
