import sys, io
from PIL import Image, ImageDraw
import render as R, poses as P

def png(s):
    b = io.BytesIO(); s.write_to_png(b); b.seek(0); return Image.open(b).convert('RGBA')

def pivot_for(ch):
    hm = R.head_metrics(ch)
    return P.HIP_Y + ch.get('hip_dy', 0.0) + ch['neck_top'] + hm[0] - hm[1] - 0.5

keys = sys.argv[2].split(',')
names = sys.argv[3].split(',') if len(sys.argv) > 3 else None
facings = [int(x) for x in sys.argv[4].split(',')] if len(sys.argv) > 4 else [-1]
cw, chh = R.W * R.SS, R.H * R.SS
rows = []
for k in keys:
    ch = R.CH[k]
    for fc in facings:
        fl = [(n, p) for n, p in P.frame_list(k, fc, pivot_for(ch)) if not names or n in names]
        rows.append([(k + ':' + n, R.render_pose(ch, p, fc, P.phase_of(n))) for n, p in fl])
cols = max(len(r) for r in rows)
sheet = Image.new('RGBA', (cols * cw, len(rows) * chh), (150, 170, 196, 255))
d = ImageDraw.Draw(sheet)
for ri, r in enumerate(rows):
    for ci, (n, s) in enumerate(r):
        x, y = ci * cw, ri * chh
        if (ri + ci) % 2: d.rectangle([x, y, x + cw - 1, y + chh - 1], fill=(160, 180, 205, 255))
        sheet.alpha_composite(png(s), (x, y))
        d.text((x + 3, y + 3), n, fill=(0, 0, 0, 255))
        d.line([x, y + R.GY * R.SS, x + cw, y + R.GY * R.SS], fill=(90, 110, 140, 255))
sc = float(sys.argv[5]) if len(sys.argv) > 5 else 1.0
if sc != 1.0:
    sheet = sheet.resize((int(sheet.width * sc), int(sheet.height * sc)), Image.LANCZOS)
sheet.save(sys.argv[1]); print(sheet.size)
