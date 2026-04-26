#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
project_root="$(cd "${script_dir}/.." && pwd)"

cmake -G Ninja -S "${project_root}" -B "${project_root}/build-ninja"
cmake --build "${project_root}/build-ninja"
