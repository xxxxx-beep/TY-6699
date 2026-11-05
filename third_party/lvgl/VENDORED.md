# LVGL（vendored）

本目录是 [LVGL](https://github.com/lvgl/lvgl) **v9.6.0** 的裁剪副本，随仓库一起
提交，不使用 submodule —— 这个工程要求离线可构建。

## 来源

- 上游：`https://github.com/lvgl/lvgl`
- 版本：`v9.6.0`（tag）
- 引入日期：2026-11-05

## 保留的内容

| 路径 | 说明 |
| --- | --- |
| `src/` | 实现与私有头（约 27 MB） |
| `include/` | v9.6 起的公开头文件树（`lvgl.h` 转发到这里） |
| `lvgl.h`、`lvgl_private.h` | 上游根目录的兼容入口 |
| `lv_conf_template.h` | 配置模板，本工程的配置在 `drivers/ui/lvgl_port/lv_conf.h` |
| `lv_version.h` | 版本号 |
| `LICENCE.txt`、`README.md` | 许可证与上游说明 |

## 裁掉的内容

`tests/`、`docs/`、`examples/`、`demos/`、`scripts/`、`env_support/`、
`zephyr/`、`configs/`、`sbom/`、Kconfig 与各类项目描述文件（约 161 MB）。
这些都不参与 `mchf_lvgl` 静态库的编译。

## 构建方式

由 `cmake/mchf-lvgl.cmake` 编译成 `mchf_lvgl` 静态库：

- 关 **LTO**（约 480 个编译单元，走 LTO 会显著拖慢全量构建，而体积收益很小）；
- `-w` 关掉第三方代码告警；
- 配置通过 `-DLV_CONF_INCLUDE_SIMPLE` + `drivers/ui/lvgl_port/lv_conf.h` 注入。

## 升级方法

1. 下载目标 tag 的 tarball；
2. 用同样的裁剪规则覆盖 `src/`、`include/`、`lvgl.h`、`lvgl_private.h`、
   `lv_version.h`、`lv_conf_template.h`、`LICENCE.txt`；
3. 用新版 `lv_conf_template.h` 对比 `drivers/ui/lvgl_port/lv_conf.h`，
   把新增的配置项补进去（本工程只改了内存大小、绘制复杂度、色深支持、字体几项，
   文件头有详细说明）；
4. 重新构建 `fw-mchf` 并记录体积变化。
