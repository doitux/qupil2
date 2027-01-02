#!/bin/bash
# Runs a command where Qt 6.8 is – the version of CI and the devices.
#
#   tools/dev/qt68.sh <command> [arguments …]       in the current folder
#   tools/dev/qt68.sh --setup                       makes the environment, once (about ten minutes, root)
#   tools/dev/qt68.sh --remove                      deletes it. Never with rm: the work folder is mounted in it
#
# A computer with Qt 6.5 or later (qmake6 in the PATH) runs the command as it is. Else it runs in an Ubuntu
# 25.04 of its own with Qt 6.8.3 under $QUPIL_WORK/qt68/root (debootstrap, chroot), made for the throw-away
# Linux environment of the agents: its Ubuntu 24.04 has only Qt 6.4. Everything under $QUPIL_WORK has the same
# path in there, so builds and results lie where they always do; the repository itself is not seen.
set -u
S=${QUPIL_WORK:-/home/claude/work}
R=$S/qt68/root

fits() { [ "$(printf '%s\n' 6.5 "$1" | sort -V | head -1)" = 6.5 ]; }
if [ -z "${QUPIL_QT68_ROOT:-}" ] && own=$(qmake6 -query QT_VERSION 2>/dev/null) && fits "$own"; then
    [ "${1:-}" = "--setup" ] && { echo "Qt $own is here, nothing to set up"; exit 0; }
    exec "$@"
fi

mounts() {     # gone after every restart of the environment
    mkdir -p "$R/proc" "$R/dev" "$R$S"
    mountpoint -q "$R/proc" || mount --bind /proc "$R/proc" || return 1
    mountpoint -q "$R/dev" || mount --bind /dev "$R/dev" || return 1
    mountpoint -q "$R$S" || mount --bind "$S" "$R$S"
}

if [ "${1:-}" = "--remove" ]; then
    exec 8> "$S/qt68/lock"; flock -n 8 || { echo "a build or test run is going on, nothing deleted" >&2; exit 1; }
    for m in "$R$S" "$R/dev" "$R/proc"; do     # (a folder can be mounted more than once)
        while mountpoint -q "$m"; do umount "$m" || { echo "$m is in use, nothing deleted" >&2; exit 1; }; done
    done
    ! grep -qF " $(readlink -f "$R")/" /proc/self/mounts || { echo "something is still mounted in $R, nothing deleted" >&2; exit 1; }
    exec rm -rf --one-file-system "$R"
fi

if [ "${1:-}" = "--setup" ]; then
    set -e
    [ -x "$R/usr/bin/apt-get" ] || { apt-get install -y -q debootstrap
        mkdir -p "$R"; debootstrap --arch=amd64 --variant=minbase --components=main,universe plucky "$R" http://archive.ubuntu.com/ubuntu/; }
    cp /etc/apt/apt.conf.d/*proxy* "$R/etc/apt/apt.conf.d/" 2>/dev/null || true
    mounts
    chroot "$R" apt-get update -q
    DEBIAN_FRONTEND=noninteractive chroot "$R" apt-get install -y -q --no-install-recommends \
        g++ cmake ninja-build git python3 pkg-config libssl-dev libsecret-1-dev libgl-dev libvulkan-dev \
        fontconfig fonts-dejavu-core gdb ffmpeg \
        qt6-base-dev qt6-base-dev-tools qt6-declarative-dev qt6-declarative-dev-tools qt6-multimedia-dev \
        qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools libqt6svg6 qt6-svg-dev \
        qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts qml6-module-qtquick-shapes \
        qml6-module-qtquick-templates qml6-module-qtquick-window qml6-module-qtquick-dialogs qml6-module-qtqml \
        qml6-module-qtqml-models qml6-module-qtqml-workerscript qml6-module-qtcore qml6-module-qtmultimedia
    echo "Qt $(chroot "$R" qmake6 -query QT_VERSION) is ready"
    exit 0
fi

[ -x "$R/usr/bin/qmake6" ] || { echo "no Qt 6.8 here: tools/dev/qt68.sh --setup (once)" >&2; exit 127; }
mounts || { echo "the folders of $R could not be mounted (root?)" >&2; exit 126; }
here=$(pwd -P)
case "$here/" in "$(readlink -f "$S")"/*) ;; *) here=/ ;; esac
# (the locale: Qt wants UTF-8; the variables of the caller, e.g. QT_QPA_PLATFORM, come along)
exec env -u LC_ALL LANG=C.UTF-8 HOME=/root chroot "$R" /bin/sh -c 'cd "$1" && shift && exec "$@"' sh "$here" "$@"
