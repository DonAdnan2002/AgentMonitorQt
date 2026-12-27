#!/usr/bin/env bash
set -euo pipefail

echo "[1/3] Cleaning previous build directory..."
rm -rf build

echo "[2/3] Configuring and compiling AgentMonitorQt v1.0.0 (Release)..."
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build

echo "[3/3] Packaging .deb into dist/..."
mkdir -p dist
rm -f dist/*.deb
cpack --config build/CPackConfig.cmake -B dist

echo "Build complete:"
ls -lh dist/*.deb
