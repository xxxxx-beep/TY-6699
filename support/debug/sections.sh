#!/usr/bin/env bash
# 各段大小与 RAM 占用（WSL 内运行）
set -e
cd /mnt/c/work/6699-Cmake
TC="$HOME/.local/opt/gcc-arm-none-eabi-10.3-2021.10/bin"
"$TC/arm-none-eabi-objdump" -h build-ui/fw-mchf.elf | awk '
  /^ *[0-9]+ / { printf "%-24s size=%-8s vma=%s lma=%s\n", $2, strtonum("0x"$3), $4, $5 }
'
