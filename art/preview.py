import sys
import cairocffi as cairo
import render as R, poses as P, newchars
keys = sys.argv[2].split(',') if len(sys.argv) > 2 else newchars.SETS
names = sys.argv[3].split(',') if len(sys.argv) > 3 else ['stand', 'walk1', 'walk4', 'sit', 'fall0', 'dangle2', 'wave0', 'surprised', 'pet0', 'land']
fc = int(sys.argv[4]) if len(sys.argv) > 4 else -1
cw, chh = R.W * R.SS, R.H * R.SS
out = cairo.ImageSurface(cairo.FORMAT_ARGB32, cw * len(names), chh * len(keys))
ctx = cairo.Context(out); ctx.set_source_rgb(0.86, 0.88, 0.91); ctx.paint()
for r, k in enumerate(keys):
    ch = R.CH[k]
    fl = dict(P.frame_list(k, fc, 19.0))
    for c, n in enumerate(names):
        s = R.render_pose(ch, fl[n], fc, P.phase_of(n))
        ctx.set_source_surface(s, c * cw, r * chh); ctx.paint()
out.write_to_png(sys.argv[1])
