#!/usr/bin/env bash
# 读性能与界面状态（WSL 内运行）
OCD="/mnt/c/Users/77492/Tools/openocd-0.12.0/bin/openocd.exe"
TC="$HOME/.local/opt/gcc-arm-none-eabi-10.3-2021.10/bin"
cd /mnt/c/work/6699-Cmake
addr() { "$TC/arm-none-eabi-nm" build-ui/fw-mchf.elf | awk -v n="$1" '$3==n {print "0x"$1}'; }

A_WATCHPTR=$(addr DbgPerf_WatchPtr)
A_MENUPTR=$(addr DbgPerf_MenuModePtr)
A_WTOBJ=$(addr wt_obj.lto_priv.0)
A_HZ=$(addr DbgPerf_LoopHz); A_MAX=$(addr DbgPerf_LoopMaxMs); A_LMAX=$(addr DbgPerf_LvglMaxUs)
A_LAVG=$(addr DbgPerf_LvglAvgUs); A_CNT=$(addr DbgPerf_LoopCount)
A_FLUSH=$(addr UiLvgl_MaxFlushCycles)

sleep 8

"$OCD" -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "adapter speed 1000" \
  -c "init" -c "halt" \
  -c "echo {== pointers ==}" -c "mdw $A_WATCHPTR 1" -c "mdw $A_MENUPTR 1" \
  -c "echo {== perf ==}" \
  -c "mdw $A_HZ 1" -c "mdw $A_MAX 1" -c "mdw $A_LMAX 1" -c "mdw $A_LAVG 1" -c "mdw $A_CNT 1" \
  -c "mdw $A_FLUSH 1" -c "mdw $A_WTOBJ 1" \
  -c "resume" -c "shutdown" 2>&1 | grep -E "==|0x[0-9a-f]{8}:"
