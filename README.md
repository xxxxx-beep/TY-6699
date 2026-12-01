# mcHF / UHSDR CMake 固件工程（LVGL 重制版）

本项目基于 **mcHF / UHSDR** 延续 **GNU General Public License v3.0 (GPL-3.0)** 协议开源，面向 **STM32F407VG**（1MB Flash、128KB SRAM + 64KB CCM）SDR 收发信机，采用 **CMake + Ninja** 构建，并基于 **LVGL** 进行界面重制。

## 开源协议

- 本项目主体代码延续原 mcHF / UHSDR 项目的 **GNU GPL v3.0** 协议开源，完整协议文本见 [LICENSE](LICENSE)。
- `third_party/`（如 LVGL 及其子库）及部分第三方辅助组件遵循其各自目录中的原始许可证。

## 固件镜像说明

构建后在 `build/` 下生成以下固件镜像：

- `bl-mchf`：Bootloader 镜像（链接地址 `0x08000000`）
- `fw-mchf`：主应用固件镜像（链接地址 `0x08010000`）
- `mchf-bl-fw.bin`：Bootloader 与主应用合并镜像

## 构建指南

### 依赖工具

- **Arm GNU Toolchain 15.x**（`arm-none-eabi-gcc`，需位于 `PATH` 中，或通过 `-DARM_TOOLCHAIN_DIR` 指定）
- **CMake**（>= 3.20）与 **Ninja**
- **Python 3**（配置阶段会使用随仓库提供的 `support/hex2dfu/intelhex`）

### 编译命令

```bash
# 使用默认 preset (f4-gcc15) 构建全部目标
./build.sh

# 或手动使用 CMake Preset
cmake --preset f4-gcc15
cmake --build --preset f4-gcc15

# 仅构建主应用
cmake --build build --target fw-mchf
```

## 宿主机 UI 预览

无需连接硬件即可在宿主机渲染界面截图，详见 [support/ui-preview/README.md](support/ui-preview/README.md)。

## 目录结构

```text
├── src/            # 主程序入口与 Bootloader
├── drivers/        # 音频、CAT、控制、解码、输入、测量、频谱与 LVGL 界面层
├── hardware/       # 板级硬件定义与振荡器/外设封装
├── basesw/         # STM32 CubeMX / HAL 基础外设初始化
├── misc/           # 配置存储、虚拟 EEPROM、数学与辅助工具
├── linker/         # ARM GCC 链接脚本（STM32F407VG 1MB Flash）
├── cmake/          # CMake 构建模块与工具链配置
├── support/        # 宿主机 UI 预览、DFU 打包工具等支持脚本
├── third_party/    # 第三方库（LVGL 等）
└── docs/           # 架构、界面重制与规范文档
```
