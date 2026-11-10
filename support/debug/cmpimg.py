import sys
from PIL import Image
import numpy as np

old = Image.open(sys.argv[1]).convert('RGB')
new = Image.open(sys.argv[2]).convert('RGB')
print('sizes', old.size, new.size)
a = np.asarray(old).astype(int)
b = np.asarray(new).astype(int)
diff = np.abs(a - b).sum(axis=2)
print('max diff', diff.max(), 'mean diff', diff.mean())
ys, xs = np.where(diff > 40)
if len(ys):
    print('changed bbox x', xs.min(), xs.max(), 'y', ys.min(), ys.max(), 'count', len(ys))
# 逐区统计
for name, (x0, x1, y0, y1) in {
    'passband block': (360, 540, 200, 420),
    'left terrain':  (20, 300, 200, 420),
    'top area':      (20, 620, 60, 180),
}.items():
    for tag, img in (('old', a), ('new', b)):
        reg = img[y0:y1, x0:x1]
        print(f'{name:15s} {tag}: mean={reg.mean():6.1f} std={reg.std():6.1f}')
