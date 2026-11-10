#!/usr/bin/env bash
# 列出和守听界面相关的符号地址（WSL 内运行）
TC="$HOME/.local/opt/gcc-arm-none-eabi-10.3-2021.10/bin"
cd /mnt/c/work/6699-Cmake
"$TC/arm-none-eabi-nm" -S build-ui/fw-mchf.elf | grep -iE 'wt_obj|wt_drawn_seq|sp_wf_count'
