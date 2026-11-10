#!/usr/bin/env bash
# 调试开关读写验证（WSL 内运行）
OCD="/mnt/c/Users/77492/Tools/openocd-0.12.0/bin/openocd.exe"
TC="$HOME/.local/opt/gcc-arm-none-eabi-10.3-2021.10/bin"
cd /mnt/c/work/6699-Cmake
A_FORCE=$("$TC/arm-none-eabi-nm" build-ui/fw-mchf.elf | awk '$3=="DbgPerf_ForceWatch" {print "0x"$1}')

"$OCD" -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "adapter speed 1000" \
  -c "init" -c "halt" \
  -c "mdw $A_FORCE 1" \
  -c "mwb $A_FORCE 0x5a" \
  -c "mdw $A_FORCE 1" \
  -c "resume" -c "shutdown" 2>&1 | grep -E "0x[0-9a-f]{8}:"
