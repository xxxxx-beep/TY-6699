#!/usr/bin/env bash
# 查看 fw-mchf.elf 的关键符号与段大小（WSL 内运行）
set -e
cd /mnt/c/work/6699-Cmake
TC="$HOME/.local/opt/gcc-arm-none-eabi-10.3-2021.10/bin"
NM="$TC/arm-none-eabi-nm"
SZ="$TC/arm-none-eabi-size"

"$SZ" build-ui/fw-mchf.elf
echo "--- spectrum / waterfall symbols ---"
"$NM" -S build-ui/fw-mchf.elf | grep -iE 'sp_wf|sp_ring|sp_fft|sp_bins|sp_avg' | sort -k2
