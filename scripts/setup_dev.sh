#!/usr/bin/env bash
#
# Install the toolchain for building and testing cicada (the C++ module).
# Run inside Ubuntu (native or WSL2):  make deps
#
# GoogleTest and nlohmann/json are downloaded by CMake at configure time,
# so they are not installed here.
#
set -euo pipefail

if [ "$(uname -s)" != "Linux" ]; then
    echo "cicada builds on Linux. On Windows, run this inside WSL2:  wsl make deps" >&2
    exit 1
fi

PACKAGES=(
    build-essential   # g++, make
    cmake
    pkg-config
    libzmq3-dev       # ZeroMQ (cppzmq is header-only on top of it)
    valgrind
    gdb
    git
)

missing=()
for pkg in "${PACKAGES[@]}"; do
    dpkg -s "$pkg" >/dev/null 2>&1 || missing+=("$pkg")
done

if [ ${#missing[@]} -eq 0 ]; then
    echo "[OK] All build dependencies already installed."
else
    echo ">>> Installing: ${missing[*]}"
    sudo apt-get update -qq
    sudo apt-get install -y -qq "${missing[@]}"
    echo "[OK] Build dependencies installed."
fi
