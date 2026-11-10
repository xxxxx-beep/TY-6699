# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 项目概览

- STM32F407VG（LQFP100，1MB Flash，128KB SRAM + 64KB CCM）上的 mcHF/UHSDR SDR 收发信机固件（CMake 工程）。
- 裸机 super-loop，无 RTOS。
- 两个镜像：bootloader `bl-mchf`（0x08000000）+ 应用 `fw-mchf`（0x08010000）；合并镜像 `mchf-bl-fw.bin`，固件在偏移 0x10000 处。
- 当前工作：LVGL 界面重制。路线图与验收标准见 `docs/ui-remake-plan.md`（P0–P2.2b、P3.1 菜单、P3.2 解码条已完成，后几项实机待验证；P4 频谱未开始）。

## 构建

```bash
./build.sh [preset]                      # 默认 f4-debug，产出 build/{bl-mchf,fw-mchf,mchf-bl-fw}.bin
cmake --preset f4-debug && cmake --build --preset f4-debug
cmake --preset f4-ve-512k && cmake --build --preset f4-ve-512k   # 512KB 变体，输出到 build-ve/
cmake --build build --target fw-mchf     # 只编应用
```

- 依赖：`arm-none-eabi-gcc` 10.3（preset 通过 `ARM_TOOLCHAIN_DIR` 指定，默认 `$HOME/.local/opt/gcc-arm-none-eabi-10.3-2021.10`）、Ninja、Python3。配置阶段会 import `support/hex2dfu/intelhex`，缺失即失败。
- 源文件由 `cmake/mchf-f4-sources.cmake` 用 `CONFIGURE_DEPENDS` glob 自动发现，新增 `.c` 文件不需要改 CMake。
- LVGL 相关开关（`cmake/mchf-f4-app.cmake`，配置时 `-D`）：`UHSDR_LVGL_P0`、`UHSDR_LVGL_P1`、`UHSDR_LVGL_P1_TEST`、`UHSDR_LVGL_BOOT`、`UHSDR_LVGL_UI`。依赖链：`UI ⊃ BOOT ⊃ P1`。默认全部 OFF，即旧界面。
- `UHSDR_LVGL_UI=ON` 会把频谱引擎（`ui_spectrum.c`）移出构建，并让屏幕在开机画面结束后停止刷新，这是中间状态，不是故障。
- `cmake/mchf-f4-app.cmake` 中 `ui_driver.c` 的部分 unused 警告被关闭，属于过渡期设置。

## 检查与测试

- 没有固件单元测试框架，也没有单测运行方式。验证主要靠编译通过 + 实机（调试器/SWD）。
- Python 侧只有第三方 intelhex 的 unittest：`python3 support/hex2dfu/intelhex/test.py`。
- 格式：根目录 `.clang-format`（clang-format）。代码注释、文档以中文为主。
- 静态检查：`.clangd` + VS Code 中启用 `--clang-tidy`。仓库里没有 lint 脚本。
- `third_party/lvgl` 单独编成 `mchf_lvgl` 静态库，不参与 LTO，并以 `-w` 关闭告警。

## 代码结构（大图）

**启动链路**：`basesw/mcHF/Src/startup_stm32f407xx.S`（必须是第一个目标文件）→ `main.c`（HAL_Init、CubeMX 生成的 `MX_*_Init`）→ `mchfMain()`（`src/uhsdr_main.c`）完成状态初始化后进入：

```c
for(;;) {
    UiLvgl_TaskHandler();            // LVGL 定时器与刷新（未启用时为空函数）
    UiDriver_TaskHandler_MainTasks(); // 旧 UI 的事件与刷新
}
```

**音频链路（中断驱动）**：I2S DMA 回调 `AudioDriver_I2SCallback` 在 `drivers/audio/audio_driver.c`。
- 接收：`AudioDriver_RxProcessor` → 按模式分派解调（SAM、NB 等）→ AGC / 降噪 / 滤波（`audio_agc.c`、`audio_nr.c`、`audio_filter.c`，滤波系数在 `drivers/audio/filters/`）。
- 发射：`tx_processor.c` 的 `TxProcessor_Run`（麦克风增益、压缩/ALC、IQ 后处理）。
- 具体行号见 `architecture.yaml`，但它是 fork 时的快照，可能已漂移，以函数名为准。

**硬件层**：`hardware/`（板级配置、键盘、RTC、HMC1023、I2C）调用 `basesw/mcHF/Src/` 下 CubeMX 生成的外设初始化；所有硬件 ISR 都在 `basesw/mcHF/Src/stm32f4xx_it.c`。
- `fsmc.c` 是死代码，不要调用 `MX_FSMC_Init()`。
- 按键映射、引脚表以 `hardware.yaml` 为准（`BUTTON_M1`/`BUTTON_F3` 固定在 PD14/PD15，与上游不同）。

**界面层**（`drivers/ui/`）分两套，由编译开关切换：
- 旧界面：`ui_driver.c` 持有 E4 选项条状态机、落笔（画 `ui_lcd_hy28.c` 驱动的 ST7789）、频谱 `ui_spectrum.c`、菜单 `menu/`（结构表在 `ui_menu_structure.c`）。`ui_driver.c` 体量很大（7000+ 行）。
- 新界面（LVGL）：
  - `lvgl_port/`：显示端口（`lv_port_display.c`，320×20 条带绘制、RGB565 SWAPPED、SPI DMA 零拷贝 flush）、`lv_conf.h`、开机画面 `ui_boot.c`。
  - `model/ui_model.c`：把收发信机状态压成一帧只读快照（`UiModel_Tick()` 每轮主循环调用一次）。
  - `view/`：快照 → LVGL 控件树（`screen_main.c`、`widget_e4_bar.c`、`ui_theme.c`）。
  - 分层硬约束（写在 `ui_model.h` 头部）：model 不许出现 `lv_` 与 `UiLcdHy28_`；view 不许直接读 `ts.` / `df.` / `ads.`。input、port 的正式接入还在后续阶段。
- 新旧界面不做区域共存：LVGL 的 PARTIAL 刷新会把没重写的像素残留推给面板。菜单仍是旧渲染器，菜单打开期间新界面必须停止落笔。

**Bootloader**：`src/bootloader/`（USB-MSC 扫描、DFU 分支、IAP 命令、flash 擦写），与应用共用 `basesw` 与 `hardware`，由 `cmake/mchf-f4-bootloader*.cmake` 编译，`-Os`。它是软跳转到应用的，不清 SCB 寄存器，所以旧的 CFSR 错误会带进应用。

**Flash 变体**：`MCHF_F4_FLASH_SIZE`（`cmake/mchf-f4-config.cmake`）。`1024k` 为全功能；`512k` 去掉 DEBUG 宏，并用 `CODEC2_MODE_*` / `FREEDV_MODE_*` 宏裁剪模式。

## 开发时要注意的坑

- **LVGL 内存池**：`LV_MEM_SIZE` 为 32768。曾因池子不够导致 `lv_malloc` 失败后空指针继续使用，最终上电约 20 秒 HardFault。新增控件前先确认池子余量。
- **CCM 不是 DMA 目标**：DMA 缓冲必须放主 SRAM。
- **大块背景禁用 `bg_grad`**：LVGL 9.6 软件渲染器在 PARTIAL 模式下渐变不会铺满刷新条带，会出现重影。面板只支持 RGB565，无索引色。
- **`ts` 在 CCM 且不清零**：复位后是随机值，`TransceiverStateInit()` 只设置部分字段，新字段要显式初始化。
- **Flash 分区**：`linker/arm-gcc-link-bootloader_f4.ld` 的 bootloader ROM 长度是 32k，但应用从 0x08010000 开始（预留 64KB）；`docs/ui-remake-plan.md` 写的是 64KB 分区。以 linker 脚本为准，P5 调整前不要改动。

## 残留与待清理（FreeDV 移除后，见 `docs/freedv-removal.md`）

- `cmake/mchf-f4-config.cmake` 的 include 目录仍有 `drivers/freedv`（该目录已删除），`CODEC2_*` / `FREEDV_*` 宏也仍在定义。
- `CMakePresets.json` 中 `f4-ve-512k` 的 description 仍提及 FreeDV 1600。
- `architecture.yaml` / `hardware.yaml` 是 fork 时的快照，行号和部分描述可能已过期。
- 工作区有大量未提交改动（`git status` 约 54 项），修改前先用 `git diff` 确认，不要覆盖他人的进行中改动。

## 文档索引

- `docs/ui-remake-plan.md`：LVGL 重制路线图、端口约定、踩坑记录（优先阅读）。
- `docs/freedv-removal.md`：FreeDV 移除的范围与重新引入指南。
- `architecture.yaml`、`hardware.yaml`：代码与引脚地图（快照）。
- `third_party/lvgl/VENDORED.md`：LVGL 裁剪清单与升级方法。
- `useful_manuals/bootloader_doc.md`：bootloader 说明。
