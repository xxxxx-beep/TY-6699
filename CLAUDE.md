# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 项目概览

- STM32F407VG（1MB Flash，128KB SRAM + 64KB CCM）上的 mcHF/UHSDR SDR 收发信机固件（CMake 工程），裸机 super-loop，无 RTOS。
- 两个镜像：bootloader `bl-mchf`（0x08000000）+ 应用 `fw-mchf`（0x08010000）；合并镜像 `mchf-bl-fw.bin`，固件在偏移 0x10000 处。
- 当前工作：LVGL 界面重制。状态与验收标准以 `docs/ui-remake-plan.md` 为准（P0–P4 代码已完成，P2.2b/P3.1/P3.2/P4 实机待验证；P3.3 对话框、P5 未开始）。

## 构建

```bash
./build.sh [preset]                      # 默认 f4-gcc15，产出 build/{bl-mchf,fw-mchf,mchf-bl-fw}.bin
cmake --preset f4-gcc15 && cmake --build --preset f4-gcc15
cmake --build build --target fw-mchf     # 只编应用
```

- 依赖：Arm GNU Toolchain **15.x**（唯一支持的编译器，已验证 15.3.1；配置阶段版本不对会直接报错）、Ninja、Python3；配置阶段会 import `support/hex2dfu/intelhex`。
- 编译器来源：`PATH` 上的 `arm-none-eabi-gcc`（把 GCC 15 的 `bin` 放最前），或 `-DARM_TOOLCHAIN_DIR=<15.x 根目录>`。CMake 4.4 的 `-DARM_TOOLCHAIN_DIR` 在 try_compile 里不传递，所以 preset 不写死路径，靠 PATH。链接期 newlib nano 的 `_close/_read/_write` stub 警告属正常。
- **Windows 上 `python3` 是空壳（静默退出），用 `py -3`。**
- 源文件由 `cmake/mchf-f4-sources.cmake` 用 `CONFIGURE_DEPENDS` glob 发现，新增 `.c` 不需要改 CMake。
- LVGL 是唯一界面，无相关编译开关。旧界面在 `drivers/ui/legacy/`，仅归档，不进构建、不再维护。
- `third_party/lvgl` 编成 `mchf_lvgl` 静态库，不参与 LTO，`-w` 关告警。

## 检查与测试

- 无固件单元测试；验证靠编译通过 + 宿主机预览（`support/ui-preview/`）+ 实机（SWD）。
- 格式 `.clang-format`；静态检查 `.clangd`（clang-tidy）；代码注释与文档以中文为主。

## 分层约束

依赖方向：`drivers/ui/`（界面）→ 应用层 → 核心层（`drivers/audio|cat|input|control|measure|decode|spectrum`）→ 状态/硬件（`ts`/`df`/`ads`、`hardware/`）。核心层不得反向依赖界面。

- 守门脚本 `py -3 build-ui/layer_check.py`，有违规退出码 1：R1 核心目录不得 include `drivers/ui/` 头；R2 不得调用真正在 `drivers/ui/` 实现的 `Ui*_` 函数（控制层自己实现的 `UiDriver_*` 不算）；R3 `TransceiverState` 不得含界面类型。
- 当前 43 处（R1=18，R2=25，R3=0），阶段 A–F 部分完成。剩余项与各阶段内容见 `docs/ui-remake-plan.md`“分层整理”。**新代码不得增加违规数。**
- 界面内部硬约束（`ui_model.h` 头部）：model 不许出现 `lv_` 与 `UiLcdHy28_`；view 不许直接读 `ts.`/`df.`/`ads.`；input/control/measure 不许调 `UiLcdHy28_` 绘制函数。

## 代码结构

**主循环**：`startup_stm32f407xx.S`（须是第一个目标文件）→ `main.c`（CubeMX 的 `MX_*_Init`）→ `mchfMain()`（`src/uhsdr_main.c`）：

```c
for(;;) {
    UiLvgl_TaskHandler();             // LVGL 定时器与刷新
    UiDriver_TaskHandler_MainTasks(); // 输入/控制/测量周期任务(不画任何东西)
}
```

启动阶段界面调用收口在 `drivers/ui/ui_frontend.{c,h}`；主循环拆分（核心任务 vs `UiFrontend_Tick`）未完成。

**音频（中断驱动）**：I2S DMA 回调 `AudioDriver_I2SCallback`（`drivers/audio/audio_driver.c`）。接收 `AudioDriver_RxProcessor` → 解调 → AGC/降噪/滤波；发射 `TxProcessor_Run`（`tx_processor.c`）。ISR 钩子表在 `audio_isr_hooks.c`。`architecture.yaml` 行号是 fork 快照，以函数名为准。

**硬件**：`hardware/` 调用 `basesw/mcHF/Src/` 的 CubeMX 初始化；所有硬件 ISR 在 `stm32f4xx_it.c`。`fsmc.c` 是死代码，不要调 `MX_FSMC_Init()`。引脚/按键以 `hardware.yaml` 为准（`BUTTON_M1`/`BUTTON_F3` 在 PD14/PD15，与上游不同）。

**界面**：
- `input/`（按键、编码器、E4 状态机）、`control/`（改频率/模式/DSP 等动作）、`measure/`：只改状态，不落笔。
- `drivers/spectrum/spectrum_src.c`：IQ 采集 + 256 点 FFT + 瀑布历史 + SNAP 估计（缓冲在 CCM）；`drivers/decode/decode_text.c`：解码文字通道。
- `lvgl_port/`：显示端口（320×20 条带、RGB565 SWAPPED、SPI DMA 零拷贝 flush）、`lv_conf.h`、开机画面。
- `model/ui_model.c`：状态压成一帧只读快照（`UiModel_Tick()` 每轮调一次）；`view/`：快照 → 控件树；`menu/ui_menu_nav.c` + `view/screen_menu.c`：菜单。

**Bootloader**：`src/bootloader/`，`-Os`，软跳转到应用、不清 SCB 寄存器，旧 CFSR 错误会带进应用。

**Flash**：固定 1MB（STM32F407VG），链接脚本 `linker/arm-gcc-link_f4_flash1024k.ld`。512K 变体已移除（`linker/arm-gcc-link_f4_flash512k.ld` 仅留作归档）。

## 坑

- **LVGL 内存池** `LV_MEM_SIZE`=32768：池不够会 `lv_malloc` 失败 → 空指针 → 上电约 20 秒 HardFault。新增控件前确认余量。
- **CCM 不是 DMA 目标**：DMA 缓冲放主 SRAM。CCM 现仅剩约 12 KB，新增大缓冲前先查 `arm-none-eabi-size -A`。
- **大块背景禁用 `bg_grad`**：PARTIAL 模式渐变不铺满条带会重影；面板只支持 RGB565。
- **`ts` 在 CCM 且不清零**：复位后随机值，`TransceiverStateInit()` 只设部分字段，新字段要显式初始化。
- **Flash 分区**：bootloader 链接脚本 ROM 长度 32k，应用从 0x08010000 起（预留 64KB），以 linker 脚本为准，P5 前不要改。

## 残留与待清理

- `cmake/mchf-f4-config.cmake` 仍 include 已删除的 `drivers/freedv`，`CODEC2_*`/`FREEDV_*` 宏仍在定义（见 `docs/freedv-removal.md`）。
- `architecture.yaml`/`hardware.yaml` 是快照，可能过期。
- 工作区有大量未提交改动（`git status` 过百项，含阶段 A–F 的搬迁）；修改前先 `git diff`，不要覆盖进行中的改动。

## 文档

`docs/ui-remake-plan.md`（路线图、端口约定、踩坑，优先读）、`docs/ui-visual-spec.md`（视觉规范）、`docs/freedv-removal.md`、`third_party/lvgl/VENDORED.md`、`useful_manuals/bootloader_doc.md`。
