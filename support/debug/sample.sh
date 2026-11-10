#!/usr/bin/env bash
# 采样分析:反复用"连上就停"的方式读 PC,统计热点函数（WSL 内运行）
OCD="/mnt/c/Users/77492/Tools/openocd-0.12.0/bin/openocd.exe"
TC="$HOME/.local/opt/gcc-arm-none-eabi-10.3-2021.10/bin"
cd /mnt/c/work/6699-Cmake

LOG=/tmp/pcsamples.txt
: > $LOG

for i in $(seq 1 14); do
  pc=$("$OCD" -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "adapter speed 1000" \
        -c "init" -c "halt" -c "reg pc" -c "resume" -c "shutdown" 2>&1 \
        | grep -oE 'pc \(/32\): 0x[0-9a-f]{8}' | grep -oE '0x[0-9a-f]{8}' | head -1)
  echo "$pc" >> $LOG
  sleep 0.$((RANDOM % 9 + 1))
done

echo "样本数: $(grep -c 0x $LOG)"
echo "--- 热点(函数 / 文件:行) ---"
grep 0x $LOG | while read -r pc; do
  "$TC/arm-none-eabi-addr2line" -f -e build-ui/fw-mchf.elf "$pc"
done | paste - - | sort | uniq -c | sort -rn | head -15
