#!/usr/bin/env bash
# 烧写 build-ui/fw-mchf.bin 到 0x08010000（WSL 内运行,调用 Windows 的 openocd）
set -e
OCD="/mnt/c/Users/77492/Tools/openocd-0.12.0/bin/openocd.exe"
cd /mnt/c/work/6699-Cmake
"$OCD" -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg \
  -c "adapter speed 1000" \
  -c "program build-ui/fw-mchf.bin 0x08010000 verify reset exit" 2>&1 | tail -25
