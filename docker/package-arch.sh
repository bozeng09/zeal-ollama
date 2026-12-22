#!/bin/bash
# Copyright (C) Zeal Ollama contributors
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/arch build/evidence dist
docker build --target build -f docker/Dockerfile.arch -t zeal-ollama-arch docker
docker run --rm --pull=never --network none --shm-size=2g \
    -v "$PWD:/project:ro" -v "$PWD/dist:/out" -v "$PWD/build/arch:/work" -w /work \
    -e CMAKE_BUILD_PARALLEL_LEVEL="${JOBS:-3}" -e QTWEBENGINE_CHROMIUM_FLAGS=--disable-gpu \
    zeal-ollama-arch bash -ec '
        cp /project/pkg/arch/PKGBUILD .
        makepkg --noconfirm --force
        pkg=$(makepkg --packagelist)
        pacman -Qip "$pkg"
        cp "$pkg" /out/
        cd /out
        sha256sum "$(basename "$pkg")" > SHA256SUMS
    ' 2>&1 | tee build/evidence/arch-package.log

docker build --target verify --build-context packages=dist -t zeal-ollama-arch-verify \
    -f docker/Dockerfile.arch docker 2>&1 | tee build/evidence/arch-install.log
docker run --rm --pull=never --network none --shm-size=2g \
    -e QTWEBENGINE_CHROMIUM_FLAGS=--disable-gpu zeal-ollama-arch-verify \
    timeout 30s xvfb-run -a bash -ec '
        zeal --version
        zeal >/tmp/zeal.log 2>&1 &
        pid=$!
        sleep 5
        cat /tmp/zeal.log
        kill -0 "$pid"
        xdotool search --onlyvisible --name Zeal getwindowname %@
        xdotool search --onlyvisible --name "New tab - Zeal" windowfocus --sync
        xdotool key ctrl+q
        wait "$pid"
    ' 2>&1 | tee -a build/evidence/arch-install.log
