#!/usr/bin/env bash
# 按段统计符号占用（WSL 内运行）
set -e
cd /mnt/c/work/6699-Cmake
TC="$HOME/.local/opt/gcc-arm-none-eabi-10.3-2021.10/bin"
"$TC/arm-none-eabi-objdump" -t build-ui/fw-mchf.elf \
  | grep -E 'O|o' \
  | grep -iE ' sp_|sp_' \
  | sort -k4
echo "--- 段汇总(bss/ccm) ---"
"$TC/arm-none-eabi-nm" --size-sort -S build-ui/fw-mchf.elf | awk '$2 ~ /^[0-9a-f]{8}$/ && $3 ~ /^[bB]$/ {print}' | tail -25
