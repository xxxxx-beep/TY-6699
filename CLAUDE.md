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
- 本机 Windows 已用 Arm GNU Toolchain 15.3.1 验证通过：`C:\Program Files (x86)\GNU Arm Embedded Toolchain\arm-gnu-toolchain-mingw-w64-x86_64-arm-none-eabi`。CMake 4.4 的 `-DARM_TOOLCHAIN_DIR` 在 try_compile 子配置里不传递，Windows 下改为把该目录的 `bin` 加进 `PATH`，再配置独立构建目录（如 `build-gcc15`）；text 段比 10.3 大约 2 KB。链接期只剩 newlib nano 的 `_close/_read/_write` 等 syscall stub 警告，属于裸机正常现象。
- 源文件由 `cmake/mchf-f4-sources.cmake` 用 `CONFIGURE_DEPENDS` glob 自动发现，新增 `.c` 文件不需要改 CMake。
- LVGL 是唯一界面,没有 LVGL 相关的编译开关(P0/P1/BOOT/UI/P1_TEST 已删除)。旧界面代码在 `drivers/ui/legacy/`,仅作归档,不进构建、不再维护。
- `cmake/mchf-f4-app.cmake` 中 `ui_driver.c` 的部分 unused 警告被关闭，属于过渡期设置。

## 检查与测试

- 没有固件单元测试框架，也没有单测运行方式。验证主要靠编译通过 + 实机（调试器/SWD）。
- Python 侧只有第三方 intelhex 的 unittest：`python3 support/hex2dfu/intelhex/test.py`。
- 格式：根目录 `.clang-format`（clang-format）。代码注释、文档以中文为主。
- 静态检查：`.clangd` + VS Code 中启用 `--clang-tidy`。仓库里没有 lint 脚本。
- `third_party/lvgl` 单独编成 `mchf_lvgl` 静态库，不参与 LTO，并以 `-w` 关闭告警。

## 分层约束与检查

依赖方向：`drivers/ui/`（界面）→ 应用层 → 核心层（`drivers/audio`、`drivers/cat`、`drivers/input`、`drivers/control`、`drivers/measure`、`drivers/decode`、`drivers/spectrum`）→ 状态/硬件（`ts`/`df`/`ads`、`hardware/`、`hardware/oscillator/`、显示器属性）。核心层不得反向依赖界面。

- `build-ui/layer_check.py` 是守门脚本：`py -3 build-ui/layer_check.py`（Linux/WSL 用 `python3`），有违规时退出码 1。
  - R1：核心目录不得 `#include` `drivers/ui/` 下的头文件。
  - R2：核心目录不得调用真正在 `drivers/ui/` 下实现的 `UiDriver_`/`UiMenu_`/`UiLcdHy28_`/`UiSpectrum_`/`UiLvgl_` 函数。控制层自己实现的 `UiDriver_*`（如 `UiDriver_SetSplitMode`）不算，避免用改名伪装分层。
  - R3：`TransceiverState` 不得含 `LcdLayout`、`UiArea_t` 等界面类型。
- 当前（阶段 A–F 部分完成）：43 处（R1=18，R2=25，R3=0）。初次扫描是 377 处，但当时 R2 把控制层自己实现的 `UiDriver_*` 也算成界面调用；改成“只统计真正在 `drivers/ui/` 下实现的函数”后，同一时点基线为 74 处，现已降到 43。剩余主要是：
  - 8 个 input/control 的 `.c` 仍直接包含 `ui_driver_internal.h`；菜单导航（`UiMenu_*`）仍由 `input_encoders.c`/`actions_menu.c` 直接调用。
  - `audio_driver.c` 为 `sd`（zoom/FFT 旧状态）仍包含 `ui_spectrum.h`；`hardware/uhsdr_board.c` 仍在 `Board_InitFull()` 里调 rotary/配置等界面初始化。
  - `codec.h` 仍包含 `ui_configuration.h`。

已完成的分层搬迁（行为不变，编译通过）：

| 阶段 | 内容 |
|---|---|
| A | `ts` 删除 `LcdLayout`；新增 `hardware/uhsdr_display.h`（`mchf_display_t` 等）；LCD 初始化从 `Board_InitMinimal()` 移到 `UiDriver_StartUpScreenInit()` |
| B | 解码文字通道迁到 `drivers/decode/decode_text.{c,h}`，ISR/主循环写入用临界区，界面只读快照 |
| C | 频谱采样/FFT 迁到 `drivers/spectrum/spectrum_src.{c,h}`；`SpectrumSrc_*` 替代 `UiSpectrumSrc_*` |
| D | PendSV 改调 `AppTasks_HighPrio()`（`drivers/control/app_tasks.c`）；新增 `drivers/ui/ui_frontend.{c,h}`，`uhsdr_main.c` 的启动调用改走门面 |
| E | `radio_management.h`、`ui_util.*` 移入 `drivers/control/`；`oscillator/` 移入 `hardware/`；`input_state.h` 接管 `KeypadState`/`ks`；control/input 头文件不再包含 `ui_driver_internal.h` |
| F | CAT 分裂/VFO 切换改调 `Control_SetSplit()`/`Control_ToggleVfoAB()`；按键活跃改为置 `ts.lcd_activity`，由界面层重置熄屏定时 |

## 代码结构（大图）

**启动链路**：`basesw/mcHF/Src/startup_stm32f407xx.S`（必须是第一个目标文件）→ `main.c`（HAL_Init、CubeMX 生成的 `MX_*_Init`）→ `mchfMain()`（`src/uhsdr_main.c`）完成状态初始化后进入：

```c
for(;;) {
    UiLvgl_TaskHandler();            // LVGL 定时器与刷新
    UiDriver_TaskHandler_MainTasks(); // 输入/控制/测量的周期任务(不画任何东西)
}
```

启动阶段的界面调用已收口到 `drivers/ui/ui_frontend.{c,h}`（`UiFrontend_StartupBegin/Init/StartupEnd/Log*`）；`mchfMain()` 不再直接调 `UiBoot_*`/`UiDriver_StartUpScreen*`。主循环拆分（核心任务 vs `UiFrontend_Tick`）尚未完成。

**音频链路（中断驱动）**：I2S DMA 回调 `AudioDriver_I2SCallback` 在 `drivers/audio/audio_driver.c`。
- 接收：`AudioDriver_RxProcessor` → 按模式分派解调（SAM、NB 等）→ AGC / 降噪 / 滤波（`audio_agc.c`、`audio_nr.c`、`audio_filter.c`，滤波系数在 `drivers/audio/filters/`）。
- 发射：`tx_processor.c` 的 `TxProcessor_Run`（麦克风增益、压缩/ALC、IQ 后处理）。
- 具体行号见 `architecture.yaml`，但它是 fork 时的快照，可能已漂移，以函数名为准。

**硬件层**：`hardware/`（板级配置、键盘、RTC、HMC1023、I2C）调用 `basesw/mcHF/Src/` 下 CubeMX 生成的外设初始化；所有硬件 ISR 都在 `basesw/mcHF/Src/stm32f4xx_it.c`。
- `fsmc.c` 是死代码，不要调用 `MX_FSMC_Init()`。
- 按键映射、引脚表以 `hardware.yaml` 为准（`BUTTON_M1`/`BUTTON_F3` 固定在 PD14/PD15，与上游不同）。

**界面层与相关模块**:LVGL 是唯一界面,旧界面已整体移入 `drivers/ui/legacy/`(仅归档,不进构建、不再维护)。
- `drivers/input/`(按键、编码器、E4 状态机)、`drivers/control/`(UI 动作:改频率/模式/DSP 等)、`drivers/measure/`(S 表、发射表、电压、温度的计算):都只改状态,不落笔。
- `drivers/ui/ui_driver.c` 只剩初始化与主循环调度;`ui_startup.c`、`ui_timers.c`、`ui_state.c` 等是从原 7000+ 行巨石按功能拆出来的。
- `drivers/audio/audio_isr_hooks.c`:音频 ISR 钩子表,`Input_IsrTick`(按键去抖)和 `UiDriver_Callback_AudioISR` 在 `src/uhsdr_main.c` 注册。
- LVGL 界面:
  - `lvgl_port/`:显示端口(`lv_port_display.c`,320×20 条带绘制、RGB565 SWAPPED、SPI DMA 零拷贝 flush)、`lv_conf.h`、开机画面 `ui_boot.c`。
  - `model/ui_model.c`:把收发信机状态压成一帧只读快照(`UiModel_Tick()` 每轮主循环调用一次)。
  - `view/`:快照 → LVGL 控件树(`screen_main.c`、`widget_e4_bar.c`、`ui_theme.c`)。
  - 分层硬约束(写在 `ui_model.h` 头部):model 不许出现 `lv_` 与 `UiLcdHy28_`;view 不许直接读 `ts.` / `df.` / `ads.`;input/control/measure 不许调用 `UiLcdHy28_` 绘制函数。
  - 菜单:`menu/ui_menu_nav.c` 做导航,`view/screen_menu.c` 显示;旧槽位渲染器在 legacy。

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
