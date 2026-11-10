#!/usr/bin/env bash
# 读 flush 耗时峰值（WSL 内运行）
OCD="/mnt/c/Users/77492/Tools/openocd-0.12.0/bin/openocd.exe"
TC="$HOME/.local/opt/gcc-arm-none-eabi-10.3-2021.10/bin"
cd /mnt/c/work/6699-Cmake

addr() { "$TC/arm-none-eabi-nm" build-ui/fw-mchf.elf | awk -v n="$1" '$3==n {print "0x"$1}'; }

a_last=$(addr UiLvgl_LastFlushCycles)
a_max=$(addr UiLvgl_MaxFlushCycles)
echo "LastFlushCycles=$a_last MaxFlushCycles=$a_max"

"$OCD" -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "adapter speed 1000" \
  -c "init" -c "halt" -c "mdw $a_last 1" -c "mdw $a_max 1" \
  -c "resume" -c "shutdown" 2>&1 | grep -E "0x[0-9a-f]{8}:"
