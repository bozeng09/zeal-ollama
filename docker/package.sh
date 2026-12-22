#!/bin/bash
# Copyright (C) Zeal Ollama contributors
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cmake --preset release
cmake --build --preset release
cd build/release
cpack -G DEB \
    -D CPACK_PACKAGE_FILE_NAME=zeal-ollama-amd64 \
    -D CPACK_DEBIAN_PACKAGE_NAME=zeal-ollama \
    -D CPACK_DEBIAN_PACKAGE_VERSION="$(cat zeal_version)-1" \
    -D CPACK_DEBIAN_PACKAGE_MAINTAINER="Zeal Ollama contributors" \
    -D CPACK_DEBIAN_PACKAGE_SHLIBDEPS=ON \
    -D CPACK_DEBIAN_PACKAGE_DEPENDS="qt6-qpa-plugins, libqt6svg6, fonts-noto-cjk" \
    -D CPACK_DEBIAN_PACKAGE_CONFLICTS=zeal \
    -D CPACK_STRIP_FILES=ON
dpkg-deb -I zeal-ollama-amd64.deb
