#!/usr/bin/env bash
# 宿主机界面预览:编译 → 渲染各场景 → 转 PNG(2 倍放大)并拼一张总览。
# 在 Linux / WSL 下运行:  support/ui-preview/render.sh [输出目录]
# 额外的 cmake 参数可以通过 PREVIEW_CMAKE_ARGS 传入,例如
#   PREVIEW_CMAKE_ARGS="-DPREVIEW_COMPLEX=1" support/ui-preview/render.sh /tmp/ui-complex
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
out="${1:-$root/build-preview/shots}"
bld="${PREVIEW_BUILD_DIR:-$root/build-preview}"

cmake -S "$here" -B "$bld" -G Ninja ${PREVIEW_CMAKE_ARGS:-} >/dev/null
cmake --build "$bld" >/dev/null

mkdir -p "$out"
rm -f "$out"/*.ppm "$out"/*.png
set +e
"$bld/ui_preview" "$out"
rc=$?
set -e

python3 - "$out" <<'EOF'
import sys, glob, os
from PIL import Image, ImageDraw
out = sys.argv[1]
shots = sorted(glob.glob(os.path.join(out, "*.ppm")))
imgs = []
for p in shots:
    im = Image.open(p).convert("RGB")
    big = im.resize((im.width * 2, im.height * 2), Image.NEAREST)
    big.save(p[:-4] + ".png")
    imgs.append((os.path.basename(p)[:-4], im))
    os.remove(p)
cols = 2
rows = (len(imgs) + cols - 1) // cols
pad, cap = 12, 16
sheet = Image.new("RGB", (cols * (320 + pad) + pad, rows * (240 + pad + cap) + pad), (40, 40, 40))
d = ImageDraw.Draw(sheet)
for i, (name, im) in enumerate(imgs):
    x = pad + (i % cols) * (320 + pad)
    y = pad + (i // cols) * (240 + pad + cap)
    d.text((x, y), name, fill=(220, 220, 220))
    sheet.paste(im, (x, y + cap))
sheet.save(os.path.join(out, "00_overview.png"))
EOF

echo "PNG -> $out"
exit $rc
