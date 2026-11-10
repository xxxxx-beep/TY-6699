# 频谱快照(直接从 DAP 抓图)

一条命令把板子上**正在显示的频谱**抓下来,渲染成和屏幕一致的 PNG。
不用拍照、不用开 IDE。

```powershell
pwsh support/spectrum-shot/spectrum-shot.ps1                       # 1 帧,4 倍放大
pwsh support/spectrum-shot/spectrum-shot.ps1 -Frames 4             # 4 帧竖拼,看跳变
pwsh support/spectrum-shot/spectrum-shot.ps1 -Out C:\tmp\sp.png -Scale 2
```

输出:PNG(默认 `build-preview/spectrum-shot.png`)+ 每帧的 `min/max/avg`
和最强 5 个频点(单位 Hz,相对拨盘频率)。

## 它做了什么

1. 从 ELF 里用 `arm-none-eabi-nm` 查 `sp_bins`(256 个频点)和 `sp_view`
   (通带上下沿、调谐线、是否要让开解码条、当前采样率)的地址 —— 改了代码、
   符号挪了位置也不用改脚本;
2. openocd 连上板子 `halt` → 读这两块 → `resume`,全过程只读;
3. 按 `drivers/ui/view/widget_spectrum.c` 的同一套几何与配色画 312×76:
   通带底色 + 提亮网格、10 dB 横向网格、kHz 纵向刻度与标签、
   **描线 + 3 px 光晕 + 填充**、通带内整体提亮一档、调谐线带顶部小三角;
   有解码条时基线自动上移(和固件一样)。

## 打印的统计

每帧一行:`min/max/avg`、当前采样率、**通带上下沿、调谐线位置**、是否让开了解码条,
以及最强 5 个频点(Hz,相对拨盘频率)。

## 参数

| 参数 | 默认 | 说明 |
|---|---|---|
| `-Out` | `build-preview/spectrum-shot.png` | 输出路径(相对仓库根或绝对) |
| `-Scale` | `4` | 放大倍数,4 倍是 1248×304 |
| `-Frames` | `1` | 抓几帧;多帧会竖着拼,间隔 1 秒 |
| `-Elf` | `build-ui/fw-mchf.elf` | 查符号用的 ELF |
| `-Ocd` | `C:\Users\77492\Tools\openocd-0.12.0\bin\openocd.exe` | openocd 路径 |

## 前提

- CMSIS-DAP 连着、能 `halt`(板上固件必须是 LVGL 版本,`sp_bins` 才有意义);
- WSL 里装着 `arm-none-eabi-nm`(查符号用),路径写在脚本的 `Get-Symbol` 里。

> 注意:抓图会短暂 `halt` CPU(几十毫秒),音频会有一声极短的停顿,属于正常。
