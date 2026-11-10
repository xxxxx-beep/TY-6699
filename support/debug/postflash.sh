#!/usr/bin/env bash
# 烧写后体检:等着板子跑几秒,读 PC/CFSR 与瀑布相关变量（WSL 内运行）
set -e
OCD="/mnt/c/Users/77492/Tools/openocd-0.12.0/bin/openocd.exe"
TC="$HOME/.local/opt/gcc-arm-none-eabi-10.3-2021.10/bin"
cd /mnt/c/work/6699-Cmake

addr() { "$TC/arm-none-eabi-nm" build-ui/fw-mchf.elf | awk -v n="$1" '$3==n {print "0x"$1}'; }

A_WFCOUNT=$(addr sp_wf_count.lto_priv.0)
A_WFHEAD=$(addr sp_wf_head.lto_priv.0)
A_SEQ=$(addr sp_drawn_seq)
A_VIEW=$(addr sp_view)
echo "sp_wf_count=$A_WFCOUNT sp_wf_head=$A_WFHEAD sp_drawn_seq=$A_SEQ sp_view=$A_VIEW"

sleep 6

"$OCD" -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg \
  -c "adapter speed 1000" \
  -c "init" \
  -c "halt" \
  -c "echo {== regs ==}" \
  -c "reg pc" -c "reg lr" -c "reg sp" \
  -c "mdw 0xE000ED28 1" \
  -c "echo {== spectrum ==}" \
  -c "mdw $A_WFCOUNT 1" \
  -c "mdw $A_WFHEAD 1" \
  -c "mdw $A_SEQ 1" \
  -c "mdw $A_VIEW 4" \
  -c "resume" \
  -c "shutdown" 2>&1 | grep -vE "^Info : (CMSIS|SWCLK|clock|SWD|\[stm32|starting|Listening)" | tail -30
