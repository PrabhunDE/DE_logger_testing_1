FROM ubuntu:20.04

# Avoid prompts from apt
ENV DEBIAN_FRONTEND=noninteractive

# Install required packages
RUN apt-get update && apt-get install -y \
    build-essential \
    make \
    wget \
    tar \
    xz-utils \
    git \
    python3 \
    file \
    unzip \
    libncurses5-dev \
    gawk \
    gettext \
    libssl-dev \
    zlib1g-dev \
    cmake \
    autoconf \
    automake \
    libtool \
    && rm -rf /var/lib/apt/lists/*

# Create working directory
WORKDIR /toolchain

# Download and setup OpenWRT SDK
RUN wget https://downloads.openwrt.org/releases/19.07.7/targets/ramips/mt76x8/openwrt-sdk-19.07.7-ramips-mt76x8_gcc-7.5.0_musl.Linux-x86_64.tar.xz && \
    tar xf openwrt-sdk-19.07.7-ramips-mt76x8_gcc-7.5.0_musl.Linux-x86_64.tar.xz && \
    mv openwrt-sdk-19.07.7-ramips-mt76x8_gcc-7.5.0_musl.Linux-x86_64 openwrt-sdk && \
    rm openwrt-sdk-19.07.7-ramips-mt76x8_gcc-7.5.0_musl.Linux-x86_64.tar.xz

# Set environment variables
ENV TOOLCHAIN_ROOT=/toolchain/openwrt-sdk
ENV STAGING_DIR=/toolchain/openwrt-sdk/staging_dir
ENV PATH=/toolchain/openwrt-sdk/staging_dir/toolchain-mipsel_24kc_gcc-7.5.0_musl/bin:$PATH
ENV TC=/toolchain/openwrt-sdk/staging_dir/toolchain-mipsel_24kc_gcc-7.5.0_musl
ENV TGT=/toolchain/openwrt-sdk/staging_dir/target-mipsel_24kc_musl/usr

# Create target dir for cross-built libs (Makefile looks for target-mipsel_24kc*)
RUN mkdir -p $TGT/lib $TGT/include

# Build OpenSSL for mipsel
RUN cd /tmp && wget -q https://www.openssl.org/source/openssl-1.1.1w.tar.gz && \
    tar xzf openssl-1.1.1w.tar.gz && cd openssl-1.1.1w && \
    ./Configure linux-generic32 shared --prefix=$TGT --openssldir=$TGT/ssl \
      --cross-compile-prefix=mipsel-openwrt-linux- -no-async -no-engine -no-tests && \
    make -j2 && make install_sw && \
    rm -rf /tmp/openssl-1.1.1w.tar.gz /tmp/openssl-1.1.1w

# Build libmodbus 3.1.12 for mipsel (disable tests)
RUN cd /tmp && wget -q https://github.com/stephane/libmodbus/archive/refs/tags/v3.1.12.tar.gz -O lb.tar.gz
RUN cd /tmp && tar xzf lb.tar.gz
RUN cd /tmp/libmodbus-3.1.12 && autoreconf -fi
RUN cd /tmp/libmodbus-3.1.12 && ./configure --host=mipsel-openwrt-linux --prefix=$TGT --enable-static --disable-shared --disable-tests CC=mipsel-openwrt-linux-gcc CFLAGS="-O2 -fPIC"
RUN cd /tmp/libmodbus-3.1.12 && make -j2
RUN cd /tmp/libmodbus-3.1.12 && make install && rm -rf /tmp/lb.tar.gz /tmp/libmodbus-3.1.12

# Build paho.mqtt.c static with SSL
RUN cd /tmp && wget https://github.com/eclipse/paho.mqtt.c/archive/refs/tags/v1.3.13.tar.gz -O paho.tar.gz
RUN cd /tmp && tar xzf paho.tar.gz
RUN mkdir -p /tmp/paho.mqtt.c-1.3.13/b
RUN cd /tmp/paho.mqtt.c-1.3.13/b && \
    cmake .. -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_C_COMPILER=mipsel-openwrt-linux-gcc \
      -DCMAKE_INSTALL_PREFIX=$TGT -DCMAKE_FIND_ROOT_PATH=$TC \
      -DOPENSSL_ROOT_DIR=$TGT -DOPENSSL_USE_STATIC_LIBS=TRUE \
      -DPAHO_WITH_SSL=ON -DPAHO_BUILD_STATIC=ON -DPAHO_BUILD_SHARED=OFF
RUN cd /tmp/paho.mqtt.c-1.3.13/b && make -j2
RUN cd /tmp/paho.mqtt.c-1.3.13/b && make install && rm -rf /tmp/paho.tar.gz /tmp/paho.mqtt.c-1.3.13

# Set working directory for project
WORKDIR /project

# Default command
CMD ["/bin/bash"]
