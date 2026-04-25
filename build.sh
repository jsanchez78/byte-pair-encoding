#!/usr/bin/env bash
set -euo pipefail

cmake -G Ninja -S . -B build-ninja
cmake --build build-ninja
