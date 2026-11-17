#!/usr/bin/env bash
# Build the STM32F4 bootloader, firmware, and their merged flash image.
# Usage: ./build.sh [configure/build preset]   (default: f4-gcc15, needs Arm GCC 15.x on PATH)
set -euo pipefail

preset="${1:-f4-gcc15}"
repo_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"

cd "$repo_dir"

cmake --preset "$preset"
cmake --build --preset "$preset"

build_dir="$(cmake --preset "$preset" -N -LAH 2>/dev/null | sed -n 's/^CMAKE_BINARY_DIR:INTERNAL=//p' | head -n 1)"
# The checked-in preset deliberately uses <repo>/build.  Keep this fallback so
# the script also works with CMake versions that do not report CMAKE_BINARY_DIR.
build_dir="${build_dir:-$repo_dir/build}"

for image in bl-mchf.bin fw-mchf.bin mchf-bl-fw.bin; do
    if [[ ! -f "$build_dir/$image" ]]; then
        printf 'error: expected output was not created: %s\n' "$build_dir/$image" >&2
        exit 1
    fi
done

printf '\nBuild completed successfully.\n'
printf '  Bootloader: %s\n' "$build_dir/bl-mchf.bin"
printf '  Firmware:   %s\n' "$build_dir/fw-mchf.bin"
printf '  Combined:   %s\n' "$build_dir/mchf-bl-fw.bin"
ls -lh "$build_dir/bl-mchf.bin" "$build_dir/fw-mchf.bin" "$build_dir/mchf-bl-fw.bin"
