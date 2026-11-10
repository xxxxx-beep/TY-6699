#!/usr/bin/env python3
"""把 lv_font_conv 生成的字体里的数字改成等宽(tabular figures)。

为什么要这样:Barlow 默认数字是比例宽('1' 约 12 px、'0' 约 20 px),频率读数
一调谐整串就左右抖,也没法在"当前步进那一位"下面画固定位置的下划线。
lv_font_conv 不会应用 OpenType 的 tnum 特性,所以在生成的 C 文件上做后处理:
先用 make_tnum_ttf.py 换成字体自带的等宽字形,再把所有数字的 adv_w 设成同一个值,字形在格子里水平居中。

生成主频率字体(drivers/ui/view/fonts/ui_font_freq36.c)的完整步骤:

    python3 support/fonts/make_tnum_ttf.py Barlow-BoldItalic.ttf Barlow-BoldItalic-tf.ttf
    npx -y lv_font_conv@1.5.3 --font Barlow-BoldItalic-tf.ttf \\
        -r 0x20,0x2B,0x2D,0x2E,0x30-0x39 --size 36 --bpp 4 --format lvgl \\
        --no-compress --no-kerning --lv-font-name ui_font_freq36 -o raw.c
    python3 support/fonts/make_tabular_font.py raw.c 19 \\
        drivers/ui/view/fonts/ui_font_freq36.c

字体来源:https://github.com/jpt/barlow(fonts/ttf/Barlow-BoldItalic.ttf),
SIL Open Font License 1.1,许可证全文见 drivers/ui/view/fonts/OFL.txt。

用法: make_tabular_font.py <lv_font_conv 输出> <数字宽度 px> <输出文件>
"""

import re
import sys

DIGITS = [chr(c) for c in range(0x30, 0x3A)]


def main():
    src, width_px, dst = sys.argv[1], int(sys.argv[2]), sys.argv[3]
    text = open(src, encoding="utf-8").read()

    # 字形顺序 = 码位升序(lv_font_conv 按 -r 的区间排),id 0 保留
    ranges = re.search(r"-r ([0-9A-Fa-fx,\-]+)", text)
    if ranges is None:
        sys.exit("找不到生成参数里的 -r,无法确定字形顺序")
    codepoints = []
    for part in ranges.group(1).split(","):
        if "-" in part:
            a, b = part.split("-")
            codepoints.extend(range(int(a, 16), int(b, 16) + 1))
        else:
            codepoints.append(int(part, 16))
    codepoints.sort()

    dsc_re = re.compile(
        r"\{\.bitmap_index = (\d+), \.adv_w = (\d+), \.box_w = (\d+), "
        r"\.box_h = (\d+), \.ofs_x = (-?\d+), \.ofs_y = (-?\d+)\}")
    entries = list(dsc_re.finditer(text))
    if len(entries) != len(codepoints) + 1:
        sys.exit("glyph_dsc 条目数(%d)与码位数(%d)+1 对不上"
                 % (len(entries), len(codepoints)))

    adv = width_px * 16     # adv_w 的单位是 1/16 px
    out, last = [], 0
    for idx, m in enumerate(entries):
        out.append(text[last:m.start()])
        last = m.end()
        if idx == 0 or chr(codepoints[idx - 1]) not in DIGITS:
            out.append(m.group(0))
            continue
        box_w = int(m.group(3))
        if box_w > width_px:
            sys.exit("数字 '%s' 宽 %d px,超过了格子宽 %d px"
                     % (chr(codepoints[idx - 1]), box_w, width_px))
        ofs_x = (width_px - box_w + 1) // 2
        out.append("{.bitmap_index = %s, .adv_w = %d, .box_w = %d, .box_h = %s, "
                   ".ofs_x = %d, .ofs_y = %s}"
                   % (m.group(1), adv, box_w, m.group(4), ofs_x, m.group(6)))
    out.append(text[last:])
    result = "".join(out)

    header = ("/*\n * 由 support/fonts/make_tabular_font.py 后处理:数字等宽 %d px、字形居中。\n"
              " * 不要手改,改参数后重新生成。\n */\n" % width_px)
    # 生成参数里的绝对路径只留文件名,不把本机目录写进仓库
    result = re.sub(r"(--font |-o )\S*/", r"\1", result)
    # 头文件按工程习惯直接 include lvgl.h(lv_font_conv 默认的相对路径在这里不成立)
    result = re.sub(r'#ifdef LV_LVGL_H_INCLUDE_SIMPLE\s*#include "lvgl.h"\s*#else\s*#include "[^"]*"\s*#endif',
                    '#include "lvgl.h"', result)
    open(dst, "w", encoding="utf-8", newline="\n").write(header + result)


if __name__ == "__main__":
    main()
