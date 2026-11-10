#!/usr/bin/env bash
# 性能探针读数:先量默认主屏(DUAL),再强制切到 3D 守听界面量一次（WSL 内运行）
OCD="/mnt/c/Users/77492/Tools/openocd-0.12.0/bin/openocd.exe"
TC="$HOME/.local/opt/gcc-arm-none-eabi-10.3-2021.10/bin"
cd /mnt/c/work/6699-Cmake

addr() { "$TC/arm-none-eabi-nm" build-ui/fw-mchf.elf | awk -v n="$1" '$3==n {print "0x"$1}'; }

a_hz=$(addr DbgPerf_LoopHz)
a_max=$(addr DbgPerf_LoopMaxMs)
a_lmax=$(addr DbgPerf_LvglMaxUs)
a_lavg=$(addr DbgPerf_LvglAvgUs)
a_cnt=$(addr DbgPerf_LoopCount)
a_force=$(addr DbgPerf_ForceWatch)

echo "地址: LoopHz=$a_hz LoopMaxMs=$a_max LvglMaxUs=$a_lmax LvglAvgUs=$a_lavg cnt=$a_cnt force=$a_force"

run() {
  "$OCD" -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "adapter speed 1000" "$@" 2>&1
}

read_all() {
  run -c "init" -c "halt" \
      -c "mdw $a_hz 1" -c "mdw $a_max 1" -c "mdw $a_lmax 1" -c "mdw $a_lavg 1" -c "mdw $a_cnt 1" \
      -c "resume" -c "shutdown" | grep -E "0x[0-9a-f]{8}:"
}

echo "== DUAL 主屏(清峰值后跑 8 秒)=="
run -c "init" -c "halt" -c "mww $a_max 0" -c "mww $a_lmax 0" -c "resume" -c "shutdown" >/dev/null
sleep 8
read_all

echo "== 3D 守听界面(强制)=="
run -c "init" -c "halt" -c "mwb $a_force 0x01" -c "mww $a_max 0" -c "mww $a_lmax 0" \
    -c "resume" -c "shutdown" >/dev/null
sleep 8
read_all

run -c "init" -c "halt" -c "mwb $a_force 0x00" -c "resume" -c "shutdown" >/dev/null
echo "已恢复非强制模式"
