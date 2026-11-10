#!/usr/bin/env bash
# 读主屏状态(main_* 是 LTO 私有符号）(WSL 内运行)
OCD="/mnt/c/Users/77492/Tools/openocd-0.12.0/bin/openocd.exe"
TC="$HOME/.local/opt/gcc-arm-none-eabi-10.3-2021.10/bin"
cd /mnt/c/work/6699-Cmake
addr() { "$TC/arm-none-eabi-nm" build-ui/fw-mchf.elf | awk -v n="$1" '$3==n {print "0x"$1}'; }

A_STARTED=$(addr main_started.lto_priv.0)
A_WATCH=$(addr main_watch.lto_priv.0)
A_SCR=$(addr main_scr.lto_priv.0)
A_WTOBJ=$(addr wt_obj.lto_priv.0)
A_FORCE=$(addr DbgPerf_ForceWatch)

echo "started=$A_STARTED watch=$A_WATCH scr=$A_SCR wt_obj=$A_WTOBJ force=$A_FORCE"

"$OCD" -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "adapter speed 1000" \
  -c "init" -c "halt" \
  -c "mdb $A_STARTED 1" -c "mdb $A_WATCH 1" -c "mdb $A_FORCE 1" \
  -c "mdw $A_SCR 1" -c "mdw $A_WTOBJ 1" \
  -c "resume" -c "shutdown" 2>&1 | grep -E "0x[0-9a-f]{8}:"
