# FreeDV 移除说明与重新引入指南

本文记录 FreeDV（含 codec2 / fdmdv / kiss-fft）从本工程移除的完整过程，
目的是以后要恢复 DV 功能时有一个可靠的起点，而不是从零摸索。

- **移除提交**：`608f3bf`（"移除 FreeDV:整个功能从工程中删除"）
- **移除前的最后可用版本**：`2f0a1ea`
- **对应体积变化**：text `614,694` → `292,190`（−322.5 KB），bss `95,040` → `92,912`，
  data `2,860` → `2,700`

其中约 112 KB 是 codec2 的码书常量（`codes0`/`codes1` 等静态表），
其余是各模式代码和只在 codec2 里用到的 CMSIS FFT 旋转因子表
（`twiddleCoef_*`）——这些表被 gc-sections 一并回收了。

---

## 1. 移除前的架构

FreeDV 在工程里不是独立模块，而是**横跨音频收发路径、UI、菜单、配置四层**的功能：

| 层次 | 位置 | 作用 |
| --- | --- | --- |
| 算法库 | `drivers/freedv/`（54 个源文件） | codec2、fdmdv、cohpsk、kiss-fft、LDPC 等 |
| 胶水层 | `drivers/audio/freedv_uhsdr.[ch]` | 模式配置、ring buffer、多模式共享缓冲 `mmb`、显示状态 |
| 音频接收 | `drivers/audio/audio_driver.c` | `AudioDriver_RxProcessorFreeDV()` + 专用 IIR/Hilbert 滤波 |
| 音频发射 | `drivers/audio/tx_processor.c` | `TxProcessor_FreeDV()` + 发射插值滤波 |
| 卷积降噪路径 | `drivers/audio/audio_convolution.c` | 用 `dvmode_signal` 绕过模拟解调 |
| 模式管理 | `drivers/ui/radio_management.c` | `digimodes[]` 表、`ts.dvmode` 开关 |
| UI | `drivers/ui/ui_driver.c` | 数字模式显示、`FreeDv_Display*` 调用 |
| 菜单 | `drivers/ui/menu/` | Debug 组两个调试项 |

数据流大致是：

```
音频 DMA 中断 → adb.iq_buf → AudioDriver_RxProcessorFreeDV
   → fdv_iq_rb ─┐
                 ├─ FreeDV glue（freedv_api/codec2）→ fdv_audio_rb → 扬声器
   → fdv_demod_rb┘
发射方向反过来走 fdv_audio_rb → fdv_iq_rb → 发射插值滤波 → adb.iq_buf
```

`mmb` 是一个联合体，FreeDV 和降噪（NR）**共用同一块物理内存**：
两者互斥，谁用谁占。

---

## 2. 具体删除了什么

### 2.1 文件

- `drivers/freedv/` 整目录（54 个 `.c/.h` + 码书文本资源）
- `drivers/audio/freedv_uhsdr.c`、`drivers/audio/freedv_uhsdr.h`

### 2.2 编译宏（`hardware/uhsdr_board_config.h`）

以下四个宏被删除，不再定义：

```c
#define USE_FREEDV
#define USE_SIMPLE_FREEDV_FILTERS
#define USE_FREEDV_1600
#define USE_FREEDV_700D
```

注意 `USE_FREEDV` 不只是编译开关，它还控制着
`digital_modes_t` 里 `DigitalMode_FreeDV` 这一项是否存在。
移除时该项整体消失了，但**编号被保留了下来**：

```c
typedef enum
{
    DigitalMode_None = 0,
    DigitalMode_Reserved_FreeDV,   /* 原 FreeDV 的位置，enabled=false，界面上不可选 */
    DigitalMode_RTTY,              /* 仍是 2 */
    DigitalMode_BPSK,              /* 仍是 3 */
    DigitalMode_Num_Modes
} digital_modes_t;
```

`digimodes[]` 里对应放了一个 `{ "" , false }` 的空位。
`UiDriver_E4NextDigitalMode()` 会跳过 `enabled == false` 的项，
所以界面上既看不到也选不到它，而已保存的配置和 CAT 命令里的编号保持原样。

### 2.3 音频路径

| 文件 | 删除内容 |
| --- | --- |
| `audio_driver.c` | `AudioDriver_FreeDV_Rx_Init()`、`AudioDriver_RxProcessorFreeDV()`、`IIR_biquad_FreeDV_I/Q`、`FreeDV_coeffs[]`、`Fir_FreeDV_Rx_Hilbert_*` 及其状态数组，以及调用点 |
| `tx_processor.c` | `TxProcessor_FreeDV()`、`case DigitalMode_FreeDV`、发射插值滤波初始化 |
| `audio_convolution.c` | `dvmode_signal` 变量与 FreeDV 旁路分支 |

### 2.4 音频率表

| 文件 | 删除内容 |
| --- | --- |
| `filters/filters.h` | `Fir_TxFreeDV_Interpolate`、`i/q_rx_FREEDV_700D*` 的 extern、`FIR_TX_FREEDV_INTERPOLATE_NUM_TAPS` |
| `filters/iq_rx_filter.c` | 4 组 `FREEDV_700D` 系数（约 5.5 KB） |
| `filters/fir_rx_interpolate_16.c` | `FirFreeDVInterpolate`、`Fir_Rx_FreeDV_Interpolate_Coeffs`、`Fir_TxFreeDV_Interpolate` |
| `audio_filter.[ch]` | `Fir_TxFreeDV_Interpolate_I/Q` 及其状态与初始化 |

### 2.5 UI / 菜单 / 状态

| 位置 | 删除内容 |
| --- | --- |
| `ui_menu_internal.h` | `MENU_DEBUG_FREEDV_MODE`、`MENU_DEBUG_FREEDV_SQL_THRESHOLD` 枚举项 |
| `ui_menu_structure.c` | 对应的两条菜单描述 |
| `ui_menu.c` | 两个菜单处理分支（模式选择、静噪阈值） |
| `ui_driver.c` | `FreeDv_DisplayClear/Prepare/Update`、`FreeDv_HandleFreeDv` 调用，数字模式颜色里对 `ts.dvmode` 的依赖 |
| `uhsdr_board.h` | `ts.dvmode` 字段 |
| `src/uhsdr_main.c` | `ts.dvmode = false;` 初始化 |
| `ui_lcd_layouts.[ch]` | `FREEDV_SNR` / `FREEDV_BER` / `FREEDV_FONT` 三个布局字段 |
| `radio_management.c` | `digimodes[]` 里的 `"FreeDV"` 项、`ts.dvmode` 赋值、`RadioManagement_IsTxAtZeroIF()` 中的 FreeDV 分支 |
| `radio_management.h` | `digital_modes_t` 里的 `DigitalMode_FreeDV` 枚举项（现由 `DigitalMode_Reserved_FreeDV` 占位保号） |

---

## 3. 保留下来的替代设计

降噪原来借用 FreeDV 的 `mmb` 联合体，现在独立出来了：

- 新增 `drivers/audio/audio_nr_buffers.h`：定义 `NR_Buffer` / `NR_Sample_t`
  以及 `NR_BUFFER_NUM`、`NR_BUFFER_SIZE`、`NR_BUFFER_FIFO_SIZE`。
- `nr_audio_buffers[]` 定义在 `audio_nr.c`，仍然带 `__MCHF_SPECIALMEM`
  （放在 CCM，保持 CPU 独占、零等待）。

**重新引入 FreeDV 时，建议让它使用自己独立的缓冲，不要再去共用 NR 的这块内存。**
当年共用是为了省 8 KB CCM，代价是两个功能互相牵扯；现在 CCM 有富余，没必要再耦合。

---

## 4. 重新引入的步骤

### 步骤 0：开分支

```bash
git switch -c 恢复DV功能
```

### 步骤 1：取回源码

```bash
git checkout 2f0a1ea -- drivers/freedv \
                        drivers/audio/freedv_uhsdr.c \
                        drivers/audio/freedv_uhsdr.h
```

这些文件与当前代码**不能直接编译**，因为胶水层依赖的接口后来变过
（见下面每一步）。把源码取回来只是拿回算法库，剩下的要按步骤接回去。

### 步骤 2：恢复编译宏

在 `hardware/uhsdr_board_config.h` 里重新定义：

```c
#define USE_FREEDV
#define USE_SIMPLE_FREEDV_FILTERS   // F4 平台用简化滤波器
#define USE_FREEDV_1600             // 与 USE_FREEDV_700D 二选一
```

### 步骤 3：恢复模式枚举与模式表

1. `drivers/ui/radio_management.h`：把 `DigitalMode_Reserved_FreeDV` 改回
   `DigitalMode_FreeDV`，**位置不要动**（它就在 `DigitalMode_None` 之后，编号 1），
   这样 RTTY=2、BPSK=3 保持原值，旧配置不会错位。
2. `drivers/ui/radio_management.c`：把 `digimodes[]` 里那个
   `{ "" , false }` 占位项换成 `{ "FreeDV" , true }`，位置同样不要动。

### 步骤 4：恢复状态字段

- `uhsdr_board.h`：`bool dvmode;`
- `uhsdr_main.c`：`ts.dvmode = false;`
- `radio_management.c` 的 `RadioManagement_ChangeCodec()`：恢复
  “codec == 0 → dvmode=false，否则 dvmode=enableCodec”的逻辑
  （当前版本被简化成只设置 `ts.digital_mode`）。

### 步骤 5：接回音频路径

| 文件 | 要恢复的内容 |
| --- | --- |
| `audio_driver.c` | `AudioDriver_FreeDV_Rx_Init()` 及其滤波器、`AudioDriver_RxProcessorFreeDV()`；在 `AudioDriver_RxProcessor()` 里恢复 `if (ts.dvmode && ts.digital_mode == DigitalMode_FreeDV) {...}` 分支 |
| `tx_processor.c` | `TxProcessor_FreeDV()`；恢复 `case DigitalMode_FreeDV`（当前该分支是 `else if (ts.digital_mode != DigitalMode_None)` 加上 RTTY/BPSK 的 case） |
| `audio_convolution.c` | 恢复 FreeDV 旁路判断（`dvmode_signal`） |
| `audio_filter.c` | 恢复发射插值滤波器实例与初始化 |
| `filters/*.c`、`filters.h` | 恢复 `FREEDV_700D` 系数与插值滤波器 |

### 步骤 6：接回 UI 与菜单

- `ui_driver.c`：恢复 `FreeDv_DisplayClear/Prepare/Update` 调用与
  `FreeDv_HandleFreeDv()` 的主循环调用；数字模式指示颜色恢复按 `ts.dvmode` 区分。
- `ui_menu_internal.h` / `ui_menu_structure.c` / `ui_menu.c`：
  恢复两条 Debug 菜单项及其处理分支（模式选择、静噪阈值）。
- `ui_lcd_layouts.[ch]`：如需显示 SNR/BER，恢复三个布局字段。

### 步骤 7：构建与验证

```bash
cmake --build build --target fw-mchf -j4
arm-none-eabi-size build/fw-mchf.elf
```

---

## 5. 已知的坑

1. **启动阶段绝对不能调用 FreeDV。**
   移除前我们追查到一个 HardFault：故障指令落在 codec2 的
   `make_analysis_window`，访问了 `0x2005FFFC`（超出 SRAM 的野指针）。
   移除 FreeDV 后崩溃消失。重新引入时务必确认 FreeDV 只在
   `ts.dvmode == true` 且系统初始化完成后才被调用，
   而不是靠未初始化的 `ts` 字段或野指针“撞”进去。

2. **`ts` 结构体在 CCM，且 CCM 是 NOLOAD、上电不保证清零。**
   `TransceiverStateInit()` 只显式设置部分字段，其余字段在复位后是随机值。
   恢复 `ts.dvmode` 时一定要在 `TransceiverStateInit()` 里显式置 `false`，
   否则会重演上面那条。

3. **EEPROM 兼容**：`DigitalMode_FreeDV` 的枚举值决定了配置里数字模式字段的含义。
   移除时已经用一个 `DigitalMode_Reserved_FreeDV` 空位把编号 1 占住了，
   所以 RTTY/BPSK 仍然是 2/3，旧配置不会错位；恢复时只要把那一项改名即可，
   **不要插在别的顺序上**。`EEPROM_DIGI_MODE_CONF`（ID 389）本身没有删除。

4. **内存预算**：恢复会重新占用约 322 KB flash；当前 text 约 292 KB，
   剩余空间充足。RAM 侧 `mmb` 约 8 KB（CCM），建议新方案用独立缓冲并
   评估是否还需要 CCM。

5. **码书与 `.svn` 残留**：`drivers/freedv/codebook/` 里原本混有 Subversion
   元数据（`.svn/`），恢复时不必带回这些文件。

---

## 6. 验收清单

- [ ] 固件能编译，体积增量在 300 KB 量级
- [ ] 数字模式菜单里出现 FreeDV，且能切换
- [ ] 收：进入 FreeDV 模式后能解调（配合另一台 FreeDV 设备或信号源）
- [ ] 发：TX 时 IQ 频谱正常、无 underrun 报警
- [ ] 静噪阈值可调、菜单显示与状态一致
- [ ] 切回 SSB/CW 后音频、频谱、发射全部正常
- [ ] 断电重启后设置保持（枚举值未错位）
- [ ] 连续运行 10 分钟无 HardFault（重点看 `SCB->CFSR`）
