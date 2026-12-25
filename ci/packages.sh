#!/bin/bash
# Install what is needed to build and test XView on Debian 13 (as root).
set -e
export DEBIAN_FRONTEND=noninteractive
apt-get update -q
apt-get install -qy --no-install-recommends \
    build-essential bison flex libfl-dev ed file libncurses-dev libx11-dev \
    libxt-dev libxext-dev libxpm-dev libxfixes-dev libxrandr-dev \
    libtirpc-dev xutils-dev \
    procps python3 x11-utils xdotool xvfb xfonts-base xfonts-75dpi
