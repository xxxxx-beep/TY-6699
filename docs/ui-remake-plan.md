> 注:文中提到的 `UHSDR_LVGL_*` 编译开关已全部删除(恒真/恒假),LVGL 为唯一界面,旧界面在 `drivers/ui/legacy/`。

# UI 重制路线图

LVGL 全量重制 mcHF/RS-918 的界面。本文记录分阶段计划、每阶段的验收标准,以及
已经踩过的坑,避免反复走弯路。

---

## 阶段总览

| 阶段 | 内容 | 状态 |
|------|------|------|
| P0 | LVGL 静态库接入与体积测量 | 完成 |
| P1 | 显示端口(绘制缓冲 + 零拷贝 flush) | 完成 |
| P1.5 | 启动画面(品牌区 + 自检日志 + 进度条) | 完成 |
| P2 | 桌面主界面重建 | P2.0 / P2.1 / P2.2 / P2.2b 完成(P2.2b 实机待验证);主屏各区域已铺齐 |
| P3 | 菜单、对话框、编码器导航 | P3.1 菜单、P3.2 解码条完成(均实机待验证);P3.3 对话框 / 编码器接 LVGL 输入未开始 |
| P4 | 频谱 / 瀑布 | 代码已实现(FFT 数据源 + 自绘频谱/瀑布 + SNAP),**实机待验证**;预算数据见 P4 一节 |
| P5 | 引导程序换皮 + Flash 分区调整 | 未开始 |
| 分层整理 | 核心层与界面层解耦 | 阶段 A–F 部分完成;`layer_check.py` 43 处(R1=18,R2=25,R3=0),见文末"分层整理" |

**实机验证欠账**:P2.2b、P3.1、P3.2、P4 均只通过编译与宿主机预览,尚未上板
(背光/色彩、SPI 刷新节奏、菜单与解码条交互)。调试器在线时一并补。

*状态更新于 2026-11-11;构建以 GCC 15.3.1(`build-gcc15`)验证通过。P4 依据代码核查(spectrum_src / widget_spectrum 已存在并编入),非实机结论。*

---

## P0 / P1 / P1.5(已完成,留作参考)

**P0** 把 LVGL v9.6 以静态库形式编进来,裁剪清单见 `third_party/lvgl/VENDORED.md`,
配置在 `drivers/ui/lvgl_port/lv_conf.h`。实测:内核自身 +83 KB text、+20 KB bss。

**P1** 显示端口在 `lv_port_display.c`:

- 绘制缓冲 320×20(12.8 KB),位于主 SRAM(CCM 不能被 DMA 访问);
- `LV_COLOR_FORMAT_RGB565_SWAPPED` 让 LVGL 直接按面板字节序渲染,flush 时不做任何转换;
- `UiLcdHy28_BulkWriteRaw()` 把缓冲直接交给 SPI DMA,等待完成后才 `flush_ready`;
- 实测整屏 12 条带 12 × 4.891 ms ≈ 59 ms(21 MHz,99.7% 的时钟利用率)。

**P1.5** 启动画面在 `ui_boot.c`,(原 `UHSDR_LVGL_BOOT` 开关已删除,始终启用)。

### 端口约定(重要)

1. **大块背景一律纯色,禁用 `bg_grad`。** LVGL 9.6 软件渲染器在 PARTIAL 模式下画
   带渐变的大对象时不会把渐变铺进每块刷新区域,缓冲区里会残留上一条带的内容,
   屏幕表现为重影。与 SPI 速率无关,21 MHz 和 10.5 MHz 现象完全一样。
2. **面板只支持 RGB565**(ST7789 COLMOD 0x55),不存在索引色模式。
3. SPI 时钟 21 MHz(`ui_lcd_hy28.c` 里 ST7789V 描述的 `spi_speed`)。

---

## P2 — 桌面主界面重建

### P2.0 旧界面下线(已完成)

在写任何新界面之前,先把旧桌面占的资源腾出来。编译开关 `UHSDR_LVGL_UI`:

| 动作 | 位置 | 效果 |
|------|------|------|
| 旧桌面的落笔原语全部变成空操作 | `ui_driver.c` 顶部宏块 | 不再有像素写到面板 |
| CW 解码器的屏显停笔 | `cw_decoder.c` 顶部宏块 | 解码与 USB 输出不受影响 |
| 频谱引擎整体移出构建 | `cmake/mchf-f4-app.cmake` | 约 34 KB 静态 RAM + 15 KB flash |
| FFT 采样搬运从音频中断里去掉 | `audio_driver.c` | 中断里少 2×blockSize 次存储 |
| 频谱接口留空壳 | `ui_spectrum_parked.c` | 菜单等调用方不必写 #ifdef |

RAM 的账:频谱那 34 KB 是 `SpectrumDisplay` 里的几块缓冲(FFT 环形缓冲 4 KB、
IQ 样本 4 KB、幅值与平均各 2 KB、瀑布图 20 KB),链接时放在 CCM 段。打开开关后
这些成员在 `ui_spectrum.h` 里被关掉,`sd` 从 34,356 B 缩到 308 B。

**注意:这一步之后屏幕在开机画面最后一帧就停住了** —— 旧界面不画,新界面还没写。
这是刻意的中间状态,不是故障。

**没释放的**:菜单(`ui_menu.c`,约 19 KB flash)仍然是旧渲染器,等 P3。(P3.1 已换成 LVGL;另外这张表里"CW 解码器停笔"一项当时其实没生效,见 P3.1。)

### 取数与落笔分开

旧代码把"算出该显示什么"和"画到屏上"缠在一起。为了将来新界面能拿到同一份结果,
把四处纯计算抽成了公开函数:

| 函数 | 原来长在 | 作用 |
|------|----------|------|
| `UiModel_GetDisplayFrequency()` | `UiDriver_UpdateLcdFreq()` | 变频器缩放 + CW 侧音偏移后的显示频率 |
| `UiModel_GetDemodModeText()` | `UiDriver_DisplayDemodMode()` | USB / LSB / CW-U / SAM-L / FM-W … |
| `UiModel_GetStepName()` | `UiDriver_DisplayFreqStepSize()` | `100Hz` / `1kHz` / `1MHz` |
| `UiModel_GetFButtonLabel()` | F1..F5 五个标签函数 | 底栏按键文字与颜色(含宏按键占位) |
| `UiModel_FormatPower()` | `UiDriver_Power2String()` | `5W` / `50mW` / `FULL` |

这四个(加上功率格式化是五个)现在住在 `drivers/ui/model/ui_model.c`。

### P2.1 模型层(已完成)

新增 `drivers/ui/model/ui_model.{h,c}`,分层的规矩写在该文件头部:

| 层 | 职责 | 硬约束 |
|----|------|--------|
| model | 把收发信机状态压成一帧读数 | 不许出现 `lv_` 与 `UiLcdHy28_` |
| view | 快照 → LVGL 控件树 | 不许出现 `ts.` / `df.` / `ads.` |
| input | 硬件事件 → 动作 | 不画、不读 LVGL |
| port | flush / indev / tick | 不放业务逻辑 |

`ui_model_t` 覆盖主界面上会出现的读数:拨盘频率、显示频率(含变频器与 CW 偏移)、
锁频/异频/收发/菜单状态、模式文本、频段名、步进文本、功率、S 表读数,以及底栏
五个键的文字与颜色(文字拷进结构体,不引用会被改写的宏按键标签缓冲)。

刷新点:`UiDriver_TaskHandler_MainTasks()` 里每轮主循环一次(约 12~25 Hz),
调用 `UiModel_Tick()`。P2.1 阶段还没有消费者 —— 旧渲染器仍然自己取数,快照
先跑起来,一是验证取数路径,二是给 P2.3 的主界面准备好数据源。

验收:两个构建配置都编译通过;`ui_driver.c` 里被搬走的函数在 HEAD 与现在的
引用计数一致(说明只是搬家,没有动逻辑)。**实机验证待补** —— 调试器当时不在线。

已知欠账:`ui_model.c` 仍然 include `ui_driver.h`,因为 `is_splitmode()`、
`is_vfo_b()` 这类状态谓词还住在 `ui_driver.c` 里。它们本该属于模型层,等 P2.4
接输入时一并搬。

### P2.2 顶部选项条(已完成)

主屏第一次出现:顶部一条 E4 选项条。

```
 0 ┌───────────────┬──────────────────────────────┐
   │ RIT Offset    │ [AGC] [IN] [CMP] [NB] [NR] … │  左边固定:当前项
   │ +000          │  12    5    OFF   ON   3     │  全称 + 值,两行
40 ├───────────────┴──────────────────────────────┤
   │                                              │
   │              (P2.3 起往这里填)                │
240 └──────────────────────────────────────────────┘
```

- **一条平表,没有二级菜单**:以前 "Quick Actions" 是个入口,选中它短按才进第二层;
  现在参数项(16)和快捷功能项(8)排在同一条上,一共 24 格,编码器一路转到底;
- **按族连续重排**(后续调整):音频与增益 0..6 / DSP 与滤波 7..14 /
  调谐 VFO 15..16 / 模式与键控 17..23,族内先参数后快捷。频段(BND)和频谱
  显示(SCP)两项已移除,各有专用功能键。重排后右侧 4 格平均 1.50 族/屏
  (重排前 2.77),同族整段同色;
- **位置 ≠ 枚举**:平表下标是显示顺序,取值/改值/适用性判断一律经
  `UiModel_E4ItemId()` + `UiModel_E4ItemIsQuick()` 映射,不再用
  `index >= E4_ADJ_COUNT` 分派(ui_driver.c 的 ADJ/QCK switch 仍按枚举名,不受影响);
- **降花度**:族色分两头 —— **整个格子铺满低饱和族色**(`UI_C_*_SOFT`)作底,
  缩写用高饱和类别色(`UI_C_*`),数值保持中性 `TEXT`;当前项卡片左侧 2 px
  高饱和族色竖条呼应(SET 时收起)。参数与快捷不做视觉区分(整格填充后描边只剩
  一条多余的线),重名的 `NB`、`IN` 靠卡片全称辨认;
- 当前项**固定在左上**:全称在上、值在下,底色深青,调值时变琥珀;
- 右侧固定 **4 格**,装的是"当前项之后的第 1..4 个**可用**项"(按 `usable` 掩码往后找,
  和 `UiDriver_E4NextApplicable()` 同一语义)—— 这条表是**圆的**:光标停在最后一项
  (Digital Mode)时,它右边接着就是 AFG。不可用项不会进列表 —— 它们会被光标跳过,
  摆出来就是"显示着却转不到"的格子(停在 AGC 时右边四个 NB/NR/MNT/PEK 全不可达);
- 没有滚动位置这回事:换项时按取模重填 4 个格子的标签,内容没变就不写
  (`e4_set_slot()` 里比较项号),所以既不会卡住也不会整条弹回;
- 选项文字与值都来自模型层(`UiModel_E4ItemShort/Long/Value`),和旧面板一致;
- E4 的状态机因此从 7 个状态减到 5 个(NAV / SET / TUNING / MENU_NAV / MENU_SET),
  两个光标变量合成一个 `ui_e4_cursor`;短按只在 NAV 与 SET 之间切换,进 SET 之后
  转编码器:参数项改数值,快捷功能项切开关或换选项。
- 旧面板(`UiDriver_E4RenderListPanel`)同样改成一张表,当前行仍保留 "Q" 标记。

新增 `drivers/ui/view/`: `ui_theme.{h,c}`、`widget_e4_bar.{h,c}`、`screen_main.{h,c}`。
E4 的两张选项表从此住在 `ui_model.c`。

#### 踩到的坑:LVGL 内存池不够用,直接进 HardFault

第一版把格子做进同一条里(每格 2 个对象);改成"当前项卡片 + 右侧两行格子"之后,
每格变成 3 个对象,17 格加上卡片/滚动区/分隔线,总共约 57 个对象。原来的
`LV_MEM_SIZE 20480` 撑不住,`lv_malloc` 失败后 LVGL 内部拿空指针继续走,
最后是 HardFault —— 现象是上电约 20 秒后 PC 停在 `Debug_WaitShort()`,
`CFSR` 多出 `UNALIGNED` 位。

排查方法:清 `CFSR` → 复位 → 20 秒后 halt,看 PC 落点;再拿 `xPSR` 的 IPSR
确认是 HardFault(IPSR=3)。把池子加到的 32 KB 后立刻正常。

现在:`LV_MEM_SIZE 32768`,主 SRAM 的 bss 约 78 KB / 128 KB,余量够。

约束(踩过的坑,后续照做):

- **整屏接管,不做区域共存**。LVGL 在 PARTIAL 模式下按脏区域并集分条带刷新,
  顶部控件和底部控件一起变就会把中间整条盖掉;而让 LVGL 背景透明更糟 ——
  没有被重写的像素会把绘制缓冲里的残留推给面板(就是当初那个重影故障);
- **不用 `bg_grad`**。LVGL 9.6 的软件渲染器在 PARTIAL 模式下画大对象的渐变
  不会真正铺满刷新条带,同样产生重影。大块背景一律纯色;
- 控件刷新按"值变了才改标签"来写,避免每帧整屏重画;
- 菜单还在旧渲染器上:菜单打开期间新界面必须完全停止落笔,退出时整屏重画一次。

**已知缺口**:光标位置仍由 `ui_driver.c` 的 E4 状态机持有,模型每帧通过
`UiDriver_E4ListGet()` / `E4CursorGet()` / `E4IsAdjusting()` / `E4FormatValue()`
几个窄口子取样。等 P2.4 接输入时再决定是否把状态整个搬进模型层。

### P2.2b 视觉重做(已完成,实机验证待补)

按 `docs/ui-visual-spec.md` 把开机画面和主屏整体重做了一遍,顺带把主屏剩下的部分
(状态徽章、副行、F 键栏、频谱占位)也铺齐了:

- 新配色(对齐 RGB565 的深蓝灰色阶 + 类别色),开机画面改用主题 token;
- `LV_DRAW_SW_COMPLEX` 打开 —— 关着时带圆角的矩形整块不画,旧 E4 格子其实一直是透明的;
- 主频率换成等宽数字字体 `ui_font_freq36`,加步进下划线、锁频变弱;
- 电平表改成单对象自绘,RX/TX 共用一行;
- 新增 `widget_status.c`、`widget_fkeys.c`;
- 模型层新增 `vfo_b` / `other_freq` / `step_hz` / `filter_text` / `fbtn_state` 与 E4 类别;
  E4 名字表拆到 `ui_model_e4.c`,开机自检取数拆到 `ui_boot_probe.c`
  (两处拆分都是为了让宿主机预览能直接链接同一份代码);
- 新增宿主机预览 `support/ui-preview/`。

验收:两个构建配置都编译通过,UI 配置零告警;预览 8 个场景无残留像素。
**实机未验证**(背光、实际色彩、SPI 带宽下的刷新节奏都要上板看)。

### P2.3 起:主界面其余部分(已并入 P2.2b / P4)

状态徽章、副行、F 键栏在 P2.2b 铺齐,频谱区在 P4 实现,解码条在 P3.2。`screen_main.c` 现已
挂齐全部控件;这一节不再有独立待办。

---

## P3 — 菜单与对话框

### P3.1 菜单(已完成,实机验证待补)

版式与交互见 `docs/ui-visual-spec.md` 第 7 节(下钻分页 + 摘要条,8 行 × 22 px)。

| 层 | 文件 | 做什么 |
|----|------|--------|
| 导航 | `menu/ui_menu_nav.c`(新) | 组栈 + 光标 + 翻页;调 `UiMenu_UpdateItem()` 取值/改值,把颜色翻译成语义 |
| 模型 | `ui_model.c` | 菜单打开时 `UiMenu_FillView()` 填 `ui_menu_view_t`(当前页 8 行) |
| 视图 | `view/screen_menu.c`(新) | 摘要条、面包屑、8 行复用列表、滚动指示、底栏 |
| 输入 | `ui_driver.c` | E4 长按在菜单里 = 返回上一级(`UiDriver_E4MenuBack`) |

- 导航接口和旧渲染器**同名**(`UiMenu_RenderChangeItem` / `UiMenu_RenderNextScreen` …),
  `ui_driver.c` 的十几个调用点不用分两套;新增的只有 `UiMenu_Back()` 和 `UiMenu_FillView()`;
- 旧的槽位渲染器(`ui_menu_internal.c` 的后半段)已移入 `drivers/ui/legacy/ui_menu_internal_legacy.c`,不进构建;
  `ui_menu.c` 的取值大 switch 一行没动;
- 行的值只在导航/改值后,或者每 250 ms 重取一次(本页可能有电压、温度这类活读数);
- 菜单打开时主屏对象全部删掉、关闭时重建:两屏同时在时宿主机预览池子 88%,分开后 52%;
- 丢掉的东西:备份/恢复配置、清 EEPROM、重启 Codec 这几项执行期间旧菜单会就地写一行
  "Working…",新界面不显示(这些操作本身是阻塞的,屏幕不会刷新)。后续用对话框补。

顺带修的两个旧 bug:

- **菜单组错位**(d3a33f7 引入):删触摸屏时去掉了 `groups[]` 里的 men2touch 组,却留着
  枚举 `MENU_MEN2TOUCH`。之后的组全部错一位 —— System Info 打开的是 Debug 表,
  Hall of Fame 越界读 `groups[10]`。旧界面同样受影响。已删掉枚举项;
- **CW 解码器在 LVGL 界面下仍往面板上写 WPM**:停笔宏判断的是从没定义过的
  `UHSDR_LVGL_DESKTOP`。该编译开关后来整体删除,界面恒为 LVGL。

### P3.2 解码文本条(已完成,实机验证待补)

CW 解码的 WPM 与解出的字符、RTTY / BPSK 的文本,由 `view/widget_decode.c` 画在频谱区底边
(规范第 8 节)。取数:`cw_decoder_config.speed` 与 `UiDriver_TextMsgGet()`(旧文本消息行的缓冲,
旧的落笔早在 P2.0 就停了,缓冲一直在照常更新)。缓冲在音频中断里写,模型每帧整段拷一次。

**调谐指示(旧界面的绿色 SNAP 框)**:并进解码条,见规范第 8 节。载波估计来自
`drivers/spectrum/spectrum_src.c` 的 `sp_snap_update()`(从旧 `UiSpectrum_CalculateSnap()` 移植,
在 FFT 上找峰),结果写进 `sc.delta_hz` / `sc.update_ms`,模型层读这两个字段。

**数据链已接通**(阶段 C / P4):FFT 与 SNAP 由 `SpectrumSrc_Tick()` 在主循环里约 8 Hz 运行,
F2 SNAP 置 `sc.snap` 后攒满 6 次估计跳频;当前模式不支持 SNAP 时会丢掉挂着的 `sc.snap`。
只在峰值高出底噪 10 dB 以上才算检测到载波,否则读数显示 `--`。**实机待验证。**

### P3.3 起

- 对话框:确认(是/否)、数值输入、保存提示;
- 编码器/按键事件接到 LVGL 的 group + keypad indev 上,避免两套焦点逻辑。

---

## P4 — 频谱 / 瀑布

### RAM 与栈预算(2026-11 实测,动 P4 前先看这段)

`arm-none-eabi-size -A` 加链接脚本符号。下表为 P4 之前的实测(旧数据,仅作对照);
2026-11-11 GCC 15.3.1 构建的最新值见表后。

| 区域 | 容量 | 已用 | 剩余 |
|------|------|------|------|
| 主 SRAM 0x20000000 | 128 KB | 80.4 KB(data 3,076 + bss 79,204) | 47.6 KB |
| CCM 0x10000000 | 64 KB | 26.4 KB | 37.6 KB |
| Flash 应用区 | 960 KB | 570 KB | 390 KB |

主 SRAM 里的 80.4 KB 已经含 LVGL 的 32 KB 池子与 12.8 KB 绘制缓冲;剩下 47.6 KB
（`_end` = 0x20014180 到 `_estack` = 0x2001FFF8）全部是栈 + newlib 堆。

**2026-11-11 最新(含 P4 频谱与瀑布,GCC 15.3.1)**:

| 区域 | 容量 | 已用 | 剩余 |
|------|------|------|------|
| 主 SRAM | 128 KB | 88.8 KB(data 2,676 + bss 86,116) | 约 42 KB(栈 + 堆) |
| CCM | 64 KB | 52.0 KB(`.ccm` 53,236) | 约 12 KB |
| Flash 应用区 | 960 KB | 约 575 KB(`fw-mchf.bin` 588,420 B) | 约 385 KB |

CCM 余量已很紧(瀑布历史 11 KB + FFT/平均等若干 1 KB 级数组都在里面);下面的栈水位是 P4 之前测的,
**P4 上板后需重读一次** `StackWatermark_PeakUsed`。

**栈高水位实测**(P4 之前;`src/stack_watermark.c`:上电填 0xA5,1 Hz 扫描;从 `_end` 往上
留 8 KB 给堆、不填):

- 空闲态:峰值 4,528 B;
- 菜单打开(整屏重画 + 8 行列表 + 底栏):峰值 4,708 B;
- 也就是栈只用了 4.6 KB,低水位之上还有 43 KB 没碰过。

对 P4 的含义:

- FFT/瀑布的工作缓冲放 CCM(37.6 KB 可用,旧频谱那 34,356 B 装回来还剩 3.6 KB);
- **画布必须在主 SRAM**(面板走 DMA,CCM 不是 DMA 目标)。按实测,即使开一块
  320×80 的 I8 画布(25 KB),栈仍有 ~18 KB 余量,可行;但更省的做法是复用那条
  12.8 KB 的条带缓冲,主 SRAM 一个字节都不用多要;
- 水位测量留在固件里(`StackWatermark_PeakUsed`),P4 上板后再读一次即可。

### 实际实现(与原计划不同)

原计划是 LVGL canvas(I8 索引色)。实际没有用 canvas:

- **数据源** `drivers/spectrum/spectrum_src.{c,h}`(核心层,不碰 LVGL):音频中断收 IQ,主循环约 8 Hz
  做 256 点 FFT,每频点 dB 指数平均,以底噪均值为基准过软膝曲线输出电平;瀑布历史 44 行 × 256
  频点(uint8 电平,不存像素),缓冲全部在 CCM;
- **画法** `view/widget_spectrum.c`:单个对象在 `DRAW_MAIN` 里自绘,按当前 20 px 条带裁剪,
  相邻列相同的段合并成一个矩形,避免每帧几千个绘制任务;瀑布直接写缓冲;
  只用 VFO 青一个色相,亮度表达强弱;解码条出现时频谱让出底部 20 px;
- 因此主 SRAM 没有为频谱多要字节,复用 12.8 KB 条带缓冲。

验收(未完成,需上板):瀑布滚动无撕裂、帧率与旧引擎持平或更好、CPU 占用下降、
栈水位与 CCM 余量复测。

---

## P5 — 引导程序与分区

- BL 用不了 LVGL(64 KB 分区只剩 33.6 KB,LVGL 内核要 83 KB),手绘皮肤,预算 ≤ 6 KB;
- 分区调整:BL 64 KB / APP 832 KB / 配置 128 KB(扇区 11 单页快照日志);
- 升级顺序:先刷 APP(会迁移配置格式),再刷 BL。

---

## 分层整理(与 P4 并行,2026-11)

目标:核心层(audio/decode/cat/input/control/measure/spectrum/hardware)不依赖
`drivers/ui/`,界面层单向依赖核心层。守门脚本 `build-ui/layer_check.py`:

```bash
py -3 build-ui/layer_check.py   # Windows
python3 build-ui/layer_check.py # WSL/Linux
```

当前 43 处(R1 包含界面头=18,R2 调用界面实现=25,R3 `ts` 含界面类型=0)。
初次扫描 377,但旧口径把控制层实现的 `UiDriver_*` 也算作界面调用;按实现归属
统计后,同一时点基线 74,现降到 43。阶段 A–F 已完成的部分见 `CLAUDE.md`。

新增的中立模块:

- `drivers/decode/decode_text.{c,h}`:CW/RTTY/PSK 与键盘文字行,ISR 写、界面读;
- `drivers/spectrum/spectrum_src.{c,h}`:IQ 采集 + 256 点 FFT + 瀑布历史 + SNAP 载波估计;
- `hardware/uhsdr_display.h`:显示屏硬件属性(`mchf_display_t`);
- `hardware/oscillator/`:从 `drivers/ui/oscillator/` 迁出;
- `drivers/control/radio_state.h`:拨盘频率 `df` 与数字模式枚举;
- `drivers/control/app_tasks.c`:PendSV 高优先级核心任务;
- `drivers/ui/ui_frontend.{c,h}`:应用层看到的界面门面。

剩余高风险项:菜单导航仍由 `input_encoders.c` 直接调用 `UiMenu_*`;`audio_driver.c`
为旧 `sd` zoom 状态仍包含 `ui_spectrum.h`;`hardware/uhsdr_board.c` 仍调 rotary
初始化。逐项处理后再把脚本纳入构建前置检查。

---

## 已知的坑

| 坑 | 说明 |
|----|------|
| 背景渐变重影 | 见上面"端口约定"第 1 条 |
| CCM 不是 DMA 目标 | `__MCHF_SPECIALMEM` 的缓冲区只能 CPU 访问 |
| `ts` 在 CCM 且不清零 | 复位后是随机值,`TransceiverStateInit()` 只设部分字段 |
| CFSR 会跨 BL→APP 跳转 | BL 是软跳转,不清 SCB 寄存器,老的总线错误会带到 APP 里 |
| 列宽按字宽算 | Montserrat 14 下 `TCXO sensor` 是 101.4 px,别凭感觉给列宽 |
| 滚动条尾部夹死 | "把下一格顶到左边缘"只在内容还够长时成立:26 格滚到尾部后 `lv_obj_scroll_by()` 被夹在最大偏移上,末段几项整条不动,越过最后一项才一次性弹回开头。选项条最终改成固定 4 格 + 取模填充,不再有滚动位置 |
| 枚举与表下标脱节 | `groups[]` 按 `MENU_GROUP_ITEM` 枚举下标取组,两边增删必须同步(P3.1 修过一次错位) |
| 停笔宏名字写错 | `#if defined(...)` 里的宏没定义时不报错,只是静默失效;新加停笔块后用 `rg` 确认宏真的会被定义 |
