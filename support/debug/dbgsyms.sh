#!/usr/bin/env bash
TC="$HOME/.local/opt/gcc-arm-none-eabi-10.3-2021.10/bin"
cd /mnt/c/work/6699-Cmake
"$TC/arm-none-eabi-nm" build-ui/fw-mchf.elf | grep -iE 'DbgPerf|main_scr|main_watch|main_started'
