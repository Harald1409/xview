#!/bin/bash
# Install what is needed to build and test XView (as root), on Debian 13,
# openSUSE Leap 16 and Rocky Linux 9.
set -e
. /etc/os-release
case $ID in
    debian)
        export DEBIAN_FRONTEND=noninteractive
        apt-get update -q
        apt-get install -qy --no-install-recommends \
            build-essential bison flex libfl-dev ed file libncurses-dev \
            libx11-dev libxt-dev libxext-dev libxpm-dev libxfixes-dev \
            libxrandr-dev libtirpc-dev xutils-dev \
            procps python3 x11-utils xdotool xvfb xfonts-base xfonts-75dpi
        ;;
    opensuse-leap)
        zypper --non-interactive install --no-recommends \
            gcc make bison flex libfl-devel ed file findutils gawk perl which ncurses-devel \
            libX11-devel libXt-devel libXext-devel libXpm-devel \
            libXfixes-devel libXrandr-devel libtirpc-devel \
            imake makedepend gccmakedep xorg-cf-files \
            procps python3 xdpyinfo xprop xwininfo xdotool \
            xorg-x11-server-Xvfb xorg-x11-fonts xorg-x11-fonts-legacy \
            mkfontscale mkfontdir
        # the packages leave the index of the fonts out of date in a container
        for d in misc 75dpi 100dpi; do mkfontdir /usr/share/fonts/$d; done
        ;;
    rocky)
        dnf install -qy dnf-plugins-core epel-release
        dnf config-manager --set-enabled crb
        dnf install -qy --setopt=install_weak_deps=False \
            gcc make bison flex libfl-static ed file findutils \
            perl-interpreter which ncurses-devel libX11-devel libXt-devel \
            libXext-devel libXpm-devel libXfixes-devel libXrandr-devel \
            libtirpc-devel imake \
            procps-ng python3 xorg-x11-utils xdotool xorg-x11-server-Xvfb \
            xorg-x11-fonts-misc xorg-x11-fonts-75dpi \
            xorg-x11-fonts-ISO8859-1-75dpi
        ;;
    *)  echo "$PRETTY_NAME is not known here"; exit 1;;
esac
