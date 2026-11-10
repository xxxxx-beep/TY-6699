# 宿主机界面预览

不上板子就能看 LVGL 界面。用的是固件同一份 LVGL 源码、同一份 `lv_conf.h`、同一套视图代码
(`drivers/ui/view/*.c`、`ui_boot.c`、`ui_model_e4.c`),只把硬件相关的东西换成桩:

| 固件里 | 预览里 |
|---|---|
| `ui_model.c`(读 `ts` / `df` / `sm`) | `preview_model.c`,手填的快照 |
| `ui_boot_probe.c`(读硬件自检) | `preview_main.c` 里的示例日志 |
| SPI DMA flush | 拷进内存帧缓冲 |
| `ui_lcd_hy28.h` / `uhsdr_board.h` | `stubs/` 下的最小头文件 |

刷新方式和固件一致:320×20 条带、PARTIAL 模式。

## 运行

在 Linux / WSL 下(需要 gcc、cmake、ninja、python3 + Pillow):

```bash
support/ui-preview/render.sh                 # 输出到 build-preview/shots/
PREVIEW_BUILD_DIR=/tmp/uipv support/ui-preview/render.sh   # 构建目录放到 WSL 本地盘,快很多
```

产出:每个场景一张 2 倍放大的 PNG,外加 `00_overview.png` 总览。

## 它会检查什么

- **残留像素**:每张图先按增量刷新画一次,再整屏作废重画一次,逐像素比较。不一致说明
  有控件改了却没把旧区域置脏,或者条带没铺满(就是当初 `bg_grad` 那种重影)。
  有任何差异时程序返回 2。
- **内存池占用**:每张图打印 `lv_mem_monitor()` 的结果。注意宿主机是 64 位,指针 8 字节,
  对象比 Cortex-M4 上大,所以预览把池子加倍到 64 KB,打印的数字只能拿来看**趋势**;
  固件里的真实余量以板上的 `lv_mem_monitor()` 为准。

## 加一个场景

在 `preview_main.c` 的 `main()` 里改 `preview_model` 的字段,调 `main_task()`,再 `shot("名字")`。
场景之间不重建屏幕,所以顺带也在测"值变了才改"的缓存逻辑。
