FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    build-essential \
    g++-13 \
    gcc-13 \
    cmake \
    git \
    python3-pip \
    python3-venv \
    curl \
    valgrind \
    clang-tidy \
    && rm -rf /var/lib/apt/lists/*

# Set GCC 13 as default
RUN update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-13 100 \
    && update-alternatives --install /usr/bin/g++ g++ /usr/bin/g++-13 100

# Install Conan
RUN pip3 install conan --break-system-packages
RUN conan profile detect --force

WORKDIR /workspace