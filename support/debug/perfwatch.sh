#!/usr/bin/env bash
# 强制切到 3D 守听界面并测量（WSL 内运行）
OCD="/mnt/c/Users/77492/Tools/openocd-0.12.0/bin/openocd.exe"
TC="$HOME/.local/opt/gcc-arm-none-eabi-10.3-2021.10/bin"
cd /mnt/c/work/6699-Cmake
addr() { "$TC/arm-none-eabi-nm" build-ui/fw-mchf.elf | awk -v n="$1" '$3==n {print "0x"$1}'; }

A_HZ=$(addr DbgPerf_LoopHz); A_MAX=$(addr DbgPerf_LoopMaxMs); A_LMAX=$(addr DbgPerf_LvglMaxUs)
A_LAVG=$(addr DbgPerf_LvglAvgUs); A_CNT=$(addr DbgPerf_LoopCount)
A_FORCE=$(addr DbgPerf_ForceWatch); A_WTOBJ=$(addr wt_obj.lto_priv.0); A_WTSEQ=$(addr wt_drawn_seq.lto_priv.0)

echo "force=$A_FORCE wt_obj=$A_WTOBJ wt_seq=$A_WTSEQ"

# 1) 打开强制开关、清峰值
"$OCD" -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "adapter speed 1000" \
  -c "init" -c "halt" -c "mwb $A_FORCE 0x01" -c "mww $A_MAX 0" -c "mww $A_LMAX 0" \
  -c "resume" -c "shutdown" 2>&1 | tail -2

sleep 8

# 2) 读数(看 wt_obj 是否非零 = 界面真的建起来了)
"$OCD" -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "adapter speed 1000" \
  -c "init" -c "halt" \
  -c "mdw $A_WTOBJ 1" -c "mdw $A_WTSEQ 1" \
  -c "mdw $A_HZ 1" -c "mdw $A_MAX 1" -c "mdw $A_LMAX 1" -c "mdw $A_LAVG 1" -c "mdw $A_CNT 1" \
  -c "reg pc" -c "resume" -c "shutdown" 2>&1 | grep -E "0x[0-9a-f]{8}:|pc \("
