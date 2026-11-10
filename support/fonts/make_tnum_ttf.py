#!/usr/bin/env python3
"""把 TTF 里数字 0-9 的 cmap 指向它自带的等宽(tnum)字形(名字以 .tf 结尾)。

lv_font_conv 不会应用 OpenType 的 tnum 特性,所以先改 cmap 再转换。
需要 fonttools(建议放在临时 venv 里:pip install fonttools)。

用法: make_tnum_ttf.py <输入.ttf> <输出.ttf>
"""

import sys

from fontTools.ttLib import TTFont

NAMES = "zero one two three four five six seven eight nine".split()


def main():
    src, dst = sys.argv[1], sys.argv[2]
    font = TTFont(src)
    missing = [n for n in NAMES if n + ".tf" not in font.getGlyphOrder()]
    if missing:
        sys.exit("字体里没有这些 .tf 字形: %s" % ", ".join(missing))
    for table in font["cmap"].tables:
        for i, name in enumerate(NAMES):
            if 0x30 + i in table.cmap:
                table.cmap[0x30 + i] = name + ".tf"
    font.save(dst)


if __name__ == "__main__":
    main()
