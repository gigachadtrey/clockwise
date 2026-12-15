"""Brandon, Gabrielle, Cici, Elia and No Name: clothes, bodies and heads on top of render.py's rig.
Importing this registers them (render.CH) and the drawing hooks (render.OUTFIT / HEADS / HEAD_METRICS)."""
import math
import cairocffi as cairo
import render as R
from render import hx, D, add, u, Limb, C_OUT, C_WHITE, OL, stroke, blush, rot_pts, build_side, run_ops, path_poly, hull

SETS = ['brandon', 'gabrielle', 'cici', 'elia', 'noname']

def dark(c, k=0.82):
    r, g, b = int(c[0:2], 16), int(c[2:4], 16), int(c[4:6], 16)
    return '%02x%02x%02x' % (int(r * k), int(g * k), int(b * k))

def outlined(ctx, fn, col, w=OL):
    fn(); ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * w); ctx.set_line_join(cairo.LINE_JOIN_ROUND)
    ctx.stroke_preserve(); ctx.set_source_rgba(*hx(col) if isinstance(col, str) else col); ctx.fill()

def poly(ctx, pts):
    ctx.new_path(); ctx.move_to(*pts[0])
    for p in pts[1:]: ctx.line_to(*p)
    ctx.close_path()

def lerp(a, b, t): return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)

SHOE = [(2.6, -2.2), (3.4, 1.0), (3.0, 3.3), (-9.8, 3.3), (-11.4, 2.2), (-10.6, 0.2), (-5.8, -0.9), (-1.8, -2.3)]
MARY_JANE = [(2.2, -1.8), (2.8, 1.4), (2.4, 3.1), (-8.6, 3.1), (-10.2, 2.2), (-9.6, 0.6), (-5.4, -0.4), (-1.6, -1.9)]
SOCK_FOOT = [(2.0, -1.6), (2.6, 1.6), (2.2, 3.0), (-8.0, 3.0), (-10.0, 2.1), (-9.2, 1.0), (-5.0, 0.0), (-1.6, -1.6)]

# ------------------------------------------------------------------ arms and legs with clothes on
def outfit_arm(ch, xf, sh, spec, part, side):
    m = R.Multi()
    if part in ('lower', 'none'): return m          # the whole arm is drawn with 'upper' (one rigid part in the ragdoll)
    o = ch['outfit']; far = side == 'far'
    skin = Limb(xf); R.add_arm(skin, ch, sh, *spec)
    m.add(skin, o['arm_skin_far' if far else 'arm_skin'])
    UA, FA = R.ARM_LEN[ch['arms']]
    e = add(sh, u(spec[0]), UA); w = add(e, u(spec[1]), FA)
    sl = o.get('sleeve')
    if sl:
        lb = Limb(xf)
        r0, r1, r2 = sl['r']
        cw = lerp(e, w, sl.get('to', 1.0))
        lb.cap(sh, r0, e, r1); lb.cap(e, r1, cw, r2)
        m.add(lb, dark(sl['col'], 0.84) if far else sl['col'])
        if sl.get('cuff'):
            c0 = lerp(e, w, sl.get('to', 1.0) - 0.12)
            cb = Limb(xf); cb.cap(c0, r2 * 0.95, cw, r2 * 0.95)
            m.add(cb, dark(sl['cuff'], 0.84) if far else sl['cuff'])
    pf = o.get('puff')
    if pf:
        pe = lerp(sh, e, pf.get('len', 0.5))
        pb = Limb(xf); pb.cap(sh, pf['r'], pe, pf['r'] * 0.9)
        deco = None
        if pf.get('stripes'):
            def deco(ctx, sh=sh, pe=pe, col=pf['stripes']):
                ctx.save(); ctx.transform(xf.matrix())
                ang = math.atan2(pe[1] - sh[1], pe[0] - sh[0]); nx, ny = -math.sin(ang), math.cos(ang)
                ctx.set_source_rgba(*hx(col)); ctx.set_line_width(0.9)
                for i in range(-4, 5):
                    c0 = (sh[0] + nx * i * 1.5 - math.cos(ang) * 6, sh[1] + ny * i * 1.5 - math.sin(ang) * 6)
                    c1 = (pe[0] + nx * i * 1.5 + math.cos(ang) * 6, pe[1] + ny * i * 1.5 + math.sin(ang) * 6)
                    ctx.new_path(); ctx.move_to(*c0); ctx.line_to(*c1); ctx.stroke()
                ctx.restore()
        m.add(pb, dark(pf['col'], 0.84) if far else pf['col'], deco)
    return m

def outfit_leg(ch, xf, hp, k, a, spec, part, side):
    m = R.Multi()
    if part in ('lower', 'none'): return m
    o = ch['outfit']; far = side == 'far'; boot = spec.get('boot', 0.0)
    r0, r1, r2 = o.get('leg_r', (3.7, 2.8, 1.9))
    def at(t):
        if t <= 0.5: return lerp(hp, k, t / 0.5), r0 + (r1 - r0) * t / 0.5
        return lerp(k, a, (t - 0.5) / 0.5), r1 + (r2 - r1) * (t - 0.5) / 0.5
    def seg(lb, t0, t1, grow, radii=None):
        ts = [t0] + [t for t in (0.5,) if t0 < t < t1] + [t1]
        for i in range(len(ts) - 1):
            (p0, q0), (p1, q1) = at(ts[i]), at(ts[i + 1])
            if radii: q0, q1 = radii(ts[i]), radii(ts[i + 1])
            lb.cap(p0, q0 + grow, p1, q1 + grow)
    sk = Limb(xf); seg(sk, 0.0, 1.0, 0.0)
    m.add(sk, o['leg_skin_far' if far else 'leg_skin'])
    def wear(lw):
        lb = Limb(xf); seg(lb, lw['t0'], lw['t1'], lw.get('grow', 0.3), lw.get('radii'))
        m.add(lb, dark(lw['col'], 0.84) if far else lw['col'])
    for lw in o.get('legwear', []):
        if not lw.get('over'): wear(lw)
    sh = Limb(xf); sh.poly(rot_pts(o['foot'], a, boot))
    m.add(sh, dark(o['shoe'], 0.84) if far else o['shoe'])
    if o.get('strap'):                                  # Mary Jane strap
        st = Limb(xf); st.cap(add(a, (-4.6, -1.2)), 0.55, add(a, (-1.0, -1.6)), 0.55)
        m.add(st, o['shoe'])
    for lw in o.get('legwear', []):
        if lw.get('over'): wear(lw)
    return m

def torso_path(ctx, P, segs):
    run_ops(ctx, build_side(segs, P))

def neck(ctx, P, ch, col):
    nt = ch['neck_top']; th = ch['th']
    lb = Limb(lambda p: p)
    nr = ch.get('neck_r', 2.6)
    lb.cap(P(0, -31), nr + 0.4, P(0, nt / th + 1.0), nr)
    lb.draw(ctx, hx(col))

# ------------------------------------------------------------------ bodies
def torso_brandon(ctx, ch, xf, Rf, pose, phase, legs):
    th = ch['th']; P = lambda x, y: Rf(x, y * th)
    ctx.save(); ctx.transform(xf.matrix())
    o = ch['outfit']
    neck(ctx, P, ch, o['arm_skin'])
    segs = [('M', (-4.4, -33.2)), ('C', (-8, -34.0), (-13.4, -33.2), (-15.8, -30.6)), ('C', (-17.4, -28.6), (-17.0, -24.0), (-16.2, -20.0)),
            ('C', (-15.6, -12.0), (-15.4, -4.0), (-15.2, 3.6))]
    torso_path(ctx, P, segs)
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL); ctx.set_line_join(cairo.LINE_JOIN_ROUND); ctx.stroke_preserve()
    ctx.set_source_rgba(*hx(o['sweater'])); ctx.fill()
    # folds, ribbed hem, turtleneck
    ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    for (a, b, c, d) in (((-9, -22), (-8, -15), (-9.5, -8), (-8.6, -1)), ((7.5, -24), (8.6, -16), (7.6, -9), (8.4, -2)), ((-1.5, -18), (0.5, -12), (-1, -6), (0, 0))):
        ctx.new_path(); ctx.move_to(*P(*a)); ctx.curve_to(*P(*b), *P(*c), *P(*d)); stroke(ctx, hx(dark(o['sweater'], 0.78)), 0.75)
    ctx.new_path(); ctx.move_to(*P(-14.8, 0.2)); ctx.curve_to(*P(-6, 1.6), *P(6, 1.6), *P(14.8, 0.2)); stroke(ctx, hx(dark(o['sweater'], 0.72)), 0.8)
    col = Limb(lambda p: p)
    col.cap(P(0, -31.6), 5.2, P(0, -35.6), 4.6)
    col.draw(ctx, hx(o['sweater']))
    for x in (-3.2, -1.1, 1.1, 3.2):
        ctx.new_path(); ctx.move_to(*P(x, -38.5)); ctx.line_to(*P(x * 1.1, -32.0)); stroke(ctx, hx(dark(o['sweater'], 0.74)), 0.6)
    ctx.restore()

def skirt(ctx, P, legs, waist_y, half_w, frac, flare, col, ruffle=None, lines_col=None, petticoat=None):
    """A skirt that hangs off the waist and spreads over the thighs, whatever the pose (hull of waist + thighs)."""
    pts = [P(-half_w, waist_y), P(half_w, waist_y), P(-half_w - 1, waist_y + 3), P(half_w + 1, waist_y + 3)]
    hems = []
    for side in ('far', 'near'):
        hp, k, hk, a = legs[side]
        q = lerp(hp, k, frac)
        ang = math.atan2(k[1] - hp[1], k[0] - hp[0]); nx, ny = -math.sin(ang), math.cos(ang)
        pts += [(q[0] + nx * flare, q[1] + ny * flare), (q[0] - nx * flare, q[1] - ny * flare)]
        hems.append(q)
    hl = hull(pts)
    if petticoat:
        big = hull(pts + [(x, y + 2.2) for x, y in pts[4:]])
        path_poly(ctx, big)
        ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL); ctx.stroke_preserve(); ctx.set_source_rgba(*hx(petticoat)); ctx.fill()
        ys = max(p[1] for p in big); x0 = min(p[0] for p in big); x1 = max(p[0] for p in big)
        ctx.set_source_rgba(*hx('b9b9bd')); ctx.set_line_width(0.6)
        n = 7
        for i in range(n):
            xx = x0 + (x1 - x0) * (i + 0.5) / n
            ctx.new_path(); ctx.arc(xx, ys - 1.3, (x1 - x0) / n / 2, 0.15 * math.pi, 0.85 * math.pi); ctx.stroke()
    path_poly(ctx, hl)
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL); ctx.set_line_join(cairo.LINE_JOIN_ROUND); ctx.stroke_preserve()
    ctx.set_source_rgba(*hx(col)); ctx.fill()
    if lines_col:
        path_poly(ctx, hl); ctx.save(); ctx.clip()
        top = P(0, waist_y)
        ys = max(p[1] for p in hl); x0 = min(p[0] for p in hl); x1 = max(p[0] for p in hl)
        ctx.set_source_rgba(*hx(lines_col)); ctx.set_line_width(0.6); ctx.set_line_cap(cairo.LINE_CAP_ROUND)
        for i in range(1, 7):
            t = i / 7
            ctx.new_path(); ctx.move_to(top[0] + (t - 0.5) * half_w * 1.4, top[1] + 2); ctx.line_to(x0 + (x1 - x0) * t, ys - 0.8); ctx.stroke()
        ctx.restore()
    if ruffle:
        ys = max(p[1] for p in hl); x0 = min(p[0] for p in hl); x1 = max(p[0] for p in hl)
        ctx.set_source_rgba(*hx(ruffle)); ctx.set_line_width(0.7)
        n = 6
        for i in range(n):
            xx = x0 + (x1 - x0) * (i + 0.5) / n
            ctx.new_path(); ctx.arc(xx, ys - 2.0, (x1 - x0) / n / 2.2, 0.1 * math.pi, 0.9 * math.pi); ctx.stroke()
    return hl

def torso_gabrielle(ctx, ch, xf, Rf, pose, phase, legs):
    th = ch['th']; P = lambda x, y: Rf(x, y * th)
    o = ch['outfit']
    ctx.save(); ctx.transform(xf.matrix())
    neck(ctx, P, ch, o['arm_skin'])
    segs = [('M', (-2.6, -32.6)), ('C', (-6, -33.6), (-10.4, -33.2), (-12.2, -31.0)), ('C', (-13.6, -29.4), (-13.2, -26.4), (-11.2, -24.2)),
            ('C', (-10.2, -20), (-9.0, -16), (-8.0, -13.0)), ('C', (-7.4, -10.6), (-7.6, -8.6), (-8.2, -5.6))]
    torso_path(ctx, P, segs)
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL); ctx.set_line_join(cairo.LINE_JOIN_ROUND); ctx.stroke_preserve()
    ctx.set_source_rgba(*hx(o['dress'])); ctx.fill()
    ctx.new_path(); ctx.move_to(*P(-5.6, -32.4)); ctx.curve_to(*P(-3, -29.6), *P(3, -29.6), *P(5.6, -32.4)); stroke(ctx, hx(dark(o['dress'], 0.7)), 0.7)
    ctx.new_path(); ctx.move_to(*P(-7.2, -12.6)); ctx.curve_to(*P(-2, -11.4), *P(2, -11.4), *P(7.2, -12.6)); stroke(ctx, hx(dark(o['dress'], 0.7)), 0.7)
    skirt(ctx, P, legs, -7.0, 8.6, 0.42, 6.2, o['skirt'], ruffle=dark(o['skirt'], 0.7), lines_col=dark(o['skirt'], 0.75))
    ctx.restore()

def torso_cici(ctx, ch, xf, Rf, pose, phase, legs):
    th = ch['th']; P = lambda x, y: Rf(x, y * th)
    o = ch['outfit']
    ctx.save(); ctx.transform(xf.matrix())
    # bare shoulders / chest above the off-shoulder neckline
    neck(ctx, P, ch, o['chest'])
    segs = [('M', (-3.0, -33.0)), ('C', (-7, -33.8), (-11.4, -33.2), (-13.0, -31.0)), ('C', (-14.0, -29.0), (-13.4, -26.0), (-12.0, -24.5)),
            ('L', (-6, -24))]
    sh = build_side([('M', (-3.0, -33.0)), ('C', (-7, -33.8), (-11.4, -33.2), (-13.0, -31.0)), ('C', (-14, -29), (-13.4, -26.0), (-12.0, -22.0))], P)
    run_ops(ctx, sh)
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL); ctx.stroke_preserve(); ctx.set_source_rgba(*hx(o['chest'])); ctx.fill()
    # the big sweater: from an off-shoulder neckline down past the hips
    segs = [('M', (-3.0, -26.6)), ('C', (-7.4, -27.2), (-12.6, -28.4), (-14.6, -28.6)), ('C', (-16.6, -27.6), (-16.4, -23.4), (-15.4, -19.6)),
            ('C', (-14.8, -11.0), (-14.8, -3.0), (-14.4, 4.6))]
    torso_path(ctx, P, segs)
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL); ctx.set_line_join(cairo.LINE_JOIN_ROUND); ctx.stroke_preserve()
    ctx.set_source_rgba(*hx(o['sweater'])); ctx.fill()
    ctx.new_path(); ctx.move_to(*P(-14.2, -27.2)); ctx.curve_to(*P(-6, -24.6), *P(6, -24.6), *P(14.2, -27.2)); stroke(ctx, hx('474749'), 0.9)
    ctx.new_path(); ctx.move_to(*P(-14.0, 1.2)); ctx.curve_to(*P(-6, 2.6), *P(6, 2.6), *P(14.0, 1.2)); stroke(ctx, hx('474749'), 0.8)
    for (a, b, c, d) in (((-9, -20), (-8.4, -13), (-9.4, -6), (-8.6, 0)), ((8, -21), (9, -14), (8.2, -7), (8.8, -1))):
        ctx.new_path(); ctx.move_to(*P(*a)); ctx.curve_to(*P(*b), *P(*c), *P(*d)); stroke(ctx, hx('1f1f21'), 0.7)
    # white fluff at the neck (her fur)
    c = P(0, -32.5)
    ctx.new_path()
    pts = []
    for i in range(14):
        ang = math.pi * (0.95 + 1.1 * i / 13)
        r = 5.6 if i % 2 == 0 else 3.6
        pts.append((c[0] + math.cos(ang) * r * 1.2, c[1] + 2.2 - math.sin(ang) * r * 0.55))
    pts += [(c[0] + 4.0, c[1] + 1.0), (c[0] - 4.0, c[1] + 1.0)]
    poly(ctx, pts)
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(1.6); ctx.set_line_join(cairo.LINE_JOIN_ROUND); ctx.stroke_preserve()
    ctx.set_source_rgba(*hx('fffaf2')); ctx.fill()
    ctx.restore()

def back_cici(ctx, ch, xf, Rf, pose, phase, mode):
    """the big fluffy fox tail"""
    ctx.save(); ctx.transform(xf.matrix())
    b = Rf(5.0, -2.0)
    sw = math.sin(phase) * 3
    if mode == 'sit':   path = [b, (b[0] + 12, b[1] + 6), (b[0] + 24 + sw * 0.5, b[1] + 8), (b[0] + 36 + sw * 0.5, b[1] + 4)]
    elif mode == 'up':  path = [b, (b[0] + 12, b[1] - 2), (b[0] + 18 + sw, b[1] - 16), (b[0] + 22 + sw, b[1] - 30)]
    elif mode == 'hang': path = [b, (b[0] + 6, b[1] + 10), (b[0] + 4 + sw, b[1] + 22), (b[0] + 8 + sw, b[1] + 34)]
    else:               path = [b, (b[0] + 12, b[1] + 6), (b[0] + 20 + sw, b[1] + 22), (b[0] + 18 + sw, b[1] + 38)]
    def bez(t):
        (x0, y0), (x1, y1), (x2, y2), (x3, y3) = path
        mt = 1 - t
        return (mt ** 3 * x0 + 3 * mt * mt * t * x1 + 3 * mt * t * t * x2 + t ** 3 * x3, mt ** 3 * y0 + 3 * mt * mt * t * y1 + 3 * mt * t * t * y2 + t ** 3 * y3)
    N = 18
    left, right = [], []
    for i in range(N + 1):
        t = i / N
        p = bez(t); q = bez(min(1, t + 0.02)); r = bez(max(0, t - 0.02))
        ang = math.atan2(q[1] - r[1], q[0] - r[0]); nx, ny = -math.sin(ang), math.cos(ang)
        w = 2.4 + 9.0 * math.sin(math.pi * min(1, t * 1.15) ** 0.8) * (1 - 0.15 * t)
        jag = 1.2 if i % 2 else 0
        left.append((p[0] + nx * (w + jag), p[1] + ny * (w + jag))); right.append((p[0] - nx * (w + jag), p[1] - ny * (w + jag)))
    pts = left + right[::-1]
    poly(ctx, pts)
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL); ctx.set_line_join(cairo.LINE_JOIN_ROUND); ctx.stroke_preserve()
    ctx.set_source_rgba(*hx('f6c344')); ctx.fill()
    # white tip (the last third)
    k0 = int(N * 0.62)
    tip = left[k0:] + right[k0:][::-1]
    poly(ctx, tip); ctx.set_source_rgba(*hx('fffaf0')); ctx.fill()
    ctx.set_source_rgba(*hx('e0a92c')); ctx.set_line_width(0.7); ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    for t in (0.25, 0.4):
        p = bez(t); ctx.new_path(); ctx.move_to(p[0] - 1, p[1] - 2); ctx.line_to(p[0] + 2, p[1] + 3); ctx.stroke()
    ctx.restore()

def back_elia(ctx, ch, xf, Rf, pose, phase, mode):
    """the big black bow at the back of her waist, ribbon tails flaring out"""
    ctx.save(); ctx.transform(xf.matrix())
    th = ch['th']; P = lambda x, y: Rf(x, y * th)
    c = P(7.0, -8.0)
    for (dx, dy, s) in ((9, -3, 1), (7, 3, -1)):
        poly(ctx, [c, (c[0] + dx, c[1] + dy - 4.5 * s), (c[0] + dx + 3, c[1] + dy), (c[0] + dx, c[1] + dy + 4.5 * s)])
        ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL); ctx.set_line_join(cairo.LINE_JOIN_ROUND); ctx.stroke_preserve()
        ctx.set_source_rgba(*hx('17171a')); ctx.fill()
    for (ex, ey) in ((16, 20), (11, 24)):
        poly(ctx, [(c[0] + 1, c[1] + 1), (c[0] + ex - 4, c[1] + ey - 6), (c[0] + ex, c[1] + ey), (c[0] + ex - 5, c[1] + ey - 2), (c[0] - 1, c[1] + 2)])
        ctx.set_source_rgba(*C_OUT); ctx.stroke_preserve(); ctx.set_source_rgba(*hx('17171a')); ctx.fill()
    ctx.restore()

def torso_elia(ctx, ch, xf, Rf, pose, phase, legs):
    th = ch['th']; P = lambda x, y: Rf(x, y * th)
    o = ch['outfit']
    ctx.save(); ctx.transform(xf.matrix())
    neck(ctx, P, ch, o['face'])
    # the flared rose skirt with its petticoat, then the bodice and apron
    hl = skirt(ctx, P, legs, -8.0, 8.0, 0.62, 10.5, o['skirt'], lines_col='38383e', petticoat='f2f2f4')
    path_poly(ctx, hl); ctx.save(); ctx.clip()
    for i in range(14):                                   # roses
        x = 40 + (i * 37) % 40; y = 98 + (i * 23) % 26
        ctx.new_path(); ctx.arc(x, y, 1.6, 0, 2 * math.pi); ctx.set_source_rgba(*hx('4a4a52')); ctx.set_line_width(0.45); ctx.stroke()
        ctx.new_path(); ctx.arc(x + 0.3, y - 0.2, 0.7, 0, 2 * math.pi); ctx.stroke()
    ctx.restore()
    segs = [('M', (-2.6, -32.6)), ('C', (-6, -33.6), (-10.2, -33.2), (-11.8, -31.0)), ('C', (-13.2, -29.2), (-12.8, -26.4), (-11.0, -24.4)),
            ('C', (-9.8, -20), (-8.8, -16.0), (-7.8, -13.0)), ('C', (-7.2, -11.0), (-7.4, -9.0), (-8.0, -6.6))]
    torso_path(ctx, P, segs)
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL); ctx.set_line_join(cairo.LINE_JOIN_ROUND); ctx.stroke_preserve()
    ctx.set_source_rgba(*hx(o['dress'])); ctx.fill()
    # white lacing down the front + ruffled collar and bow
    ctx.set_source_rgba(*hx('f2f2f4')); ctx.set_line_width(0.9); ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    for i in range(5):
        y0 = -27 + i * 3.6
        ctx.new_path(); ctx.move_to(*P(-2.6, y0)); ctx.line_to(*P(2.6, y0 + 3.2)); ctx.stroke()
        ctx.new_path(); ctx.move_to(*P(2.6, y0)); ctx.line_to(*P(-2.6, y0 + 3.2)); ctx.stroke()
    lb = Limb(lambda p: p); lb.cap(P(-3.4, -31.8), 2.0, P(3.4, -31.8), 2.0); lb.draw(ctx, hx('f2f2f4'))
    c = P(0, -30.6)
    for s in (-1, 1):
        poly(ctx, [c, (c[0] + s * 3.0, c[1] - 1.6), (c[0] + s * 3.2, c[1] + 1.6)])
        ctx.set_source_rgba(*C_OUT); ctx.set_line_width(1.2); ctx.stroke_preserve(); ctx.set_source_rgba(*hx('17171a')); ctx.fill()
    # apron over the front of the skirt
    top = P(-1.5, -7.6)
    hem = max(p[1] for p in hl) - 1.5
    ap = [(top[0] - 7.2, top[1]), (top[0] + 7.2, top[1]), (top[0] + 8.6, hem - 3), (top[0] + 6.6, hem), (top[0] - 6.6, hem), (top[0] - 8.6, hem - 3)]
    path_poly(ctx, ap, smooth=False)
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL * 0.8); ctx.set_line_join(cairo.LINE_JOIN_ROUND); ctx.stroke_preserve()
    ctx.set_source_rgba(*hx('f7f7f8')); ctx.fill()
    ctx.restore()

def torso_noname(ctx, ch, xf, Rf, pose, phase, legs):
    th = ch['th']; P = lambda x, y: Rf(x, y * th)
    ctx.save(); ctx.transform(xf.matrix())
    neck(ctx, P, ch, '141416')
    segs = [('M', (-2.8, -32.6)), ('C', (-7, -34.0), (-11.6, -33.6), (-13.6, -31.2)), ('C', (-15.0, -29.4), (-14.6, -26.0), (-12.4, -23.6)),
            ('C', (-10.6, -18.5), (-7.8, -13.5), (-7.0, -9.0)), ('C', (-6.8, -5.6), (-8.0, -3.0), (-7.8, 0.8))]
    torso_path(ctx, P, segs)
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL); ctx.set_line_join(cairo.LINE_JOIN_ROUND); ctx.stroke_preserve()
    ctx.set_source_rgba(*hx('141416')); ctx.fill()
    ctx.new_path(); ctx.move_to(*P(-6.6, -9)); ctx.curve_to(*P(-3, -4.6), *P(3, -4.6), *P(6.6, -9)); stroke(ctx, hx('2a2a30'), 0.6)
    ctx.restore()

# ------------------------------------------------------------------ faces
def human_eye(ctx, ex, ey, expr, iris, line='1d1622', k=1.0, lidk=0.0, lashes=False):
    ctx.set_line_cap(cairo.LINE_CAP_ROUND); ctx.set_line_join(cairo.LINE_JOIN_ROUND)
    if expr in ('normal', 'annoyed', 'wide'):
        lid = {'normal': 0.0, 'annoyed': 0.7, 'wide': -0.6}[expr] + lidk
        ctx.save(); ctx.translate(ex, ey); ctx.scale(k, k)
        ctx.new_path(); ctx.move_to(-2.6, lid); ctx.curve_to(-1.4, -1.4 + lid, 1.6, -1.4 + lid, 2.6, 0.2 + lid)
        ctx.curve_to(1.8, 2.4, -1.6, 2.4, -2.6, lid); ctx.close_path()
        ctx.set_source_rgba(*C_WHITE); ctx.fill()
        ctx.save(); ctx.new_path(); ctx.move_to(-2.6, lid); ctx.curve_to(-1.4, -1.4 + lid, 1.6, -1.4 + lid, 2.6, 0.2 + lid)
        ctx.curve_to(1.8, 2.4, -1.6, 2.4, -2.6, lid); ctx.close_path(); ctx.clip()
        ctx.new_path(); ctx.arc(0.1, 0.8, 1.45, 0, 2 * math.pi); ctx.set_source_rgba(*hx(iris)); ctx.fill()
        ctx.new_path(); ctx.arc(0.1, 0.9, 0.7, 0, 2 * math.pi); ctx.set_source_rgba(*hx('1b1418')); ctx.fill()
        ctx.new_path(); ctx.arc(-0.4, 0.3, 0.35, 0, 2 * math.pi); ctx.set_source_rgba(*C_WHITE); ctx.fill()
        ctx.restore()
        ctx.new_path(); ctx.move_to(-3.0, 0.4 + lid); ctx.curve_to(-1.4, -1.6 + lid, 1.6, -1.6 + lid, 2.9, lid)
        stroke(ctx, hx(line), 1.1)
        ctx.new_path(); ctx.move_to(-3.0, 0.4 + lid); ctx.line_to(-3.8, 1.4 + lid); stroke(ctx, hx(line), 0.6)
        if lashes:
            for (x, y) in ((-3.0, 0.3 + lid), (-2.4, -0.5 + lid)):
                ctx.new_path(); ctx.move_to(x, y); ctx.line_to(x - 1.3, y - 1.0); stroke(ctx, hx(line), 0.55)
        ctx.restore()
    elif expr == 'squint':
        ctx.new_path(); ctx.move_to(ex - 2.0, ey - 1.0); ctx.line_to(ex + 1.6, ey + 0.4); ctx.line_to(ex - 2.0, ey + 1.8); stroke(ctx, hx(line), 1.0)
    else:
        up = expr == 'pet'
        ctx.new_path(); ctx.move_to(ex - 2.6 * k, ey + 0.6); ctx.curve_to(ex - 1.2 * k, ey + (-0.8 if up else 1.8), ex + 1.2 * k, ey + (-0.8 if up else 1.8), ex + 2.6 * k, ey + 0.6)
        stroke(ctx, hx(line), 1.0)

def face_shape(ctx, skin):
    def face():
        ctx.new_path(); ctx.move_to(-8.4, -3); ctx.curve_to(-8.6, 4, -6, 9.2, 0.2, 11.2); ctx.curve_to(5.5, 9.4, 8.6, 4, 8.4, -3)
        ctx.curve_to(8, -10, -8, -10, -8.4, -3); ctx.close_path()
    outlined(ctx, face, skin)

def hair_lines(ctx, col, curves, w=0.75):
    ctx.set_source_rgba(*hx(col)); ctx.set_line_width(w); ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    for (a, b, c, d) in curves:
        ctx.new_path(); ctx.move_to(*a); ctx.curve_to(*b, *c, *d); ctx.stroke()

def head_begin(ctx, xf, c, tilt):
    ctx.save(); ctx.transform(xf.matrix()); ctx.translate(*c); ctx.rotate(tilt)

def head_brandon(ctx, ch, xf, c, tilt, expr, part='front'):
    HAIR, HI, SKIN = '4b332e', '6f4d43', 'f3cdae'
    head_begin(ctx, xf, c, tilt)
    sway = ch.get('_hair_sway', 0.0)
    if part == 'back':
        def back():
            ctx.new_path(); ctx.move_to(-10, -8)
            ctx.curve_to(-15, -2, -14, 10, -13 + sway * 0.4, 17); ctx.line_to(-9, 14); ctx.line_to(-7 + sway * 0.4, 19); ctx.line_to(-3, 14.5)
            ctx.line_to(1 + sway * 0.4, 19.5); ctx.line_to(4, 14); ctx.line_to(8 + sway * 0.4, 19); ctx.line_to(10, 13); ctx.line_to(14 + sway * 0.4, 16)
            ctx.curve_to(15, 6, 15, -4, 9, -9); ctx.close_path()
        outlined(ctx, back, HAIR)
        ctx.restore(); return
    face_shape(ctx, SKIN)
    ex, ey = -4.0, 1.8
    human_eye(ctx, ex, ey, expr, '4b3428', lidk=0.55 if expr in ('normal', 'wide') else 0.0)
    if expr in ('normal', 'annoyed', 'wide'):               # tired: a soft bag under the eye
        ctx.new_path(); ctx.move_to(ex - 2.0, ey + 2.6); ctx.curve_to(ex - 0.8, ey + 3.4, ex + 0.8, ey + 3.4, ex + 2.0, ey + 2.6); stroke(ctx, hx('d9a98e'), 0.6)
    for (x, y) in ((-6.6, 4.6), (-5.4, 5.3), (-4.0, 4.9), (-2.6, 5.4), (-1.4, 4.8)):
        ctx.new_path(); ctx.arc(x, y, 0.32, 0, 2 * math.pi); ctx.set_source_rgba(*hx('b67d60')); ctx.fill()
    if expr == 'pet': blush(ctx, ex - 0.4, ey + 3.8, 2.2, 1.0, 0.45)
    ctx.new_path(); ctx.move_to(-0.6, 4.4); ctx.line_to(-1.0, 5.6); stroke(ctx, hx('c99a80'), 0.6)
    ctx.new_path()
    if expr == 'wide':
        ctx.save(); ctx.translate(-1.2, 8.0); ctx.scale(0.9, 1.1); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore(); ctx.set_source_rgba(*hx('5a2a2a')); ctx.fill()
    elif expr == 'pet':
        ctx.move_to(-2.6, 7.6); ctx.curve_to(-1.6, 8.5, -0.4, 8.5, 0.6, 7.6); stroke(ctx, hx('6a3a38'), 0.75)
    else:
        ctx.move_to(-2.4, 8.2); ctx.curve_to(-1.4, 7.8, -0.4, 8.0, 0.4, 8.0); stroke(ctx, hx('6a3a38'), 0.7)
    def mop():                                           # the big soft messy mop, bangs over his back-side eye
        ctx.new_path(); ctx.move_to(-10.4, 3)
        ctx.curve_to(-12.6, -6, -9.6, -12.4, -4.6, -13.8); ctx.curve_to(-4.8, -16.6, -2.0, -17.8, 0.0, -15.6)
        ctx.curve_to(1.6, -18.2, 5.6, -17.6, 6.0, -14.4); ctx.curve_to(11.0, -12.4, 13.0, -6.0, 11.8, 2.0)
        ctx.line_to(12.8, 9.5); ctx.line_to(9.8, 6.0); ctx.line_to(9.4, 12.0); ctx.line_to(6.2, 6.0)
        ctx.curve_to(5.6, 3.0, 4.2, 0.2, 1.6, -1.6); ctx.line_to(1.0, 3.4); ctx.line_to(-0.8, -1.8)
        ctx.line_to(-2.6, -4.2); ctx.line_to(-4.4, -1.2); ctx.line_to(-5.6, -4.6); ctx.line_to(-7.6, -0.6); ctx.line_to(-8.4, 6.2); ctx.close_path()
    outlined(ctx, mop, HAIR)
    hair_lines(ctx, HI, (((-8, -9), (-5, -12), (-1, -12.6), (2, -11.6)), ((5, -11), (8.4, -8), (9.6, -3), (9.8, 3)),
                         ((-10.4, -1), (-10.8, 2), (-10.4, 4), (-9.6, 6))))
    ctx.restore()

def head_gabrielle(ctx, ch, xf, c, tilt, expr, part='front'):
    HAIR, HAIRD, HI, SKIN, EAR, EARIN = '7c3f97', '5e2c74', 'a764c4', 'bf8058', 'cfc3e4', '9b8fc6'
    head_begin(ctx, xf, c, tilt)
    sway = ch.get('_hair_sway', 0.0)
    if part == 'back':
        for (bx, tx, ty, lean) in ((-2.6, -9.0, -37.0, -1), (3.6, 4.0, -38.5, 1)):     # tall bunny ears
            def ear(bx=bx, tx=tx, ty=ty):
                ctx.new_path(); ctx.move_to(bx - 3.2, -9)
                ctx.curve_to(bx - 4.6, -20, tx - 4.4, ty + 6, tx, ty); ctx.curve_to(tx + 3.8, ty + 6, bx + 3.4, -20, bx + 2.8, -9); ctx.close_path()
            outlined(ctx, ear, EAR)
            ctx.new_path(); ctx.move_to(bx, -11); ctx.curve_to(bx - 1, -20, tx - 1.4, ty + 9, tx, ty + 4); stroke(ctx, hx(EARIN), 1.8)
        def back():                                       # very long hair flowing down behind her
            ctx.new_path(); ctx.move_to(-9.5, -9)
            ctx.curve_to(-14, -2, -10, 16, -6 + sway, 28); ctx.curve_to(-4 + sway, 38, 4 + sway, 50, 9 + sway, 57)
            ctx.line_to(12 + sway, 52); ctx.line_to(15 + sway, 56); ctx.curve_to(18 + sway, 44, 17, 28, 16, 14)
            ctx.curve_to(15, 2, 14, -6, 9, -10); ctx.close_path()
        outlined(ctx, back, HAIR)
        hair_lines(ctx, HAIRD, (((4, 2), (6, 20), (8 + sway, 40), (11 + sway, 58)), ((10, 0), (12, 16), (13, 32), (14 + sway, 50))), 0.8)
        hair_lines(ctx, HI, (((1, 6), (2, 18), (4 + sway, 30), (6 + sway, 44)),), 0.7)
        ctx.restore(); return
    face_shape(ctx, SKIN)
    human_eye(ctx, -4.0, 1.6, expr, '5e3b29', lashes=True)
    human_eye(ctx, 3.4, 1.6, expr, '5e3b29', k=0.72, lashes=False)
    if expr == 'pet': blush(ctx, -4.4, 5.2, 2.2, 1.0, 0.5)
    ctx.new_path(); ctx.move_to(-0.4, 4.6); ctx.line_to(-0.8, 5.6); stroke(ctx, hx('9a6644'), 0.6)
    ctx.new_path()
    if expr == 'wide':
        ctx.save(); ctx.translate(-0.8, 8.0); ctx.scale(0.9, 1.1); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore(); ctx.set_source_rgba(*hx('5a2a3a')); ctx.fill()
    elif expr == 'pet':
        ctx.move_to(-2.0, 7.6); ctx.line_to(-1.0, 8.4); ctx.line_to(0.0, 7.6); ctx.line_to(1.0, 8.4); stroke(ctx, hx('5e3030'), 0.7)
    else:                                               # a little pout
        ctx.move_to(-2.0, 8.4); ctx.curve_to(-1.2, 7.6, -0.2, 7.6, 0.4, 8.4); stroke(ctx, hx('5e3030'), 0.75)
    def bangs():
        ctx.new_path(); ctx.move_to(-9.8, 6)
        ctx.curve_to(-11.6, -6, -7, -13.4, 0.4, -13.6); ctx.curve_to(7, -13.4, 11.4, -8, 10.6, 3)
        ctx.line_to(11.8, 12); ctx.line_to(8.4, 6.6); ctx.curve_to(8.2, 2.6, 7.2, -0.6, 5.0, -3.0); ctx.line_to(4.2, 0.2)
        ctx.line_to(2.6, -3.8); ctx.line_to(0.4, -1.0); ctx.line_to(-1.2, -4.6); ctx.line_to(-3.4, -1.2); ctx.line_to(-5.0, -4.4)
        ctx.line_to(-6.8, -0.2); ctx.line_to(-7.6, 9.0); ctx.close_path()
    outlined(ctx, bangs, HAIR)
    hair_lines(ctx, HI, (((-7, -9), (-4, -12), (0, -12.4), (4, -11.6)), ((-9.6, -2), (-10, 3), (-9.4, 6), (-8.6, 8))))
    ctx.restore()

def head_cici(ctx, ch, xf, c, tilt, expr, part='front'):
    BOX, BOXD, EAR, TIP, LINE = 'd08d5d', 'b07246', 'f6c344', '7a4421', '1b1410'
    head_begin(ctx, xf, c, tilt)
    if part == 'back':
        for (bx, tx, ty) in ((-7.0, -14.0, -27.0), (6.0, 9.0, -28.0)):       # fox ears behind the box corners
            def ear(bx=bx, tx=tx, ty=ty):
                ctx.new_path(); ctx.move_to(bx - 5.0, -7.5); ctx.curve_to(bx - 4.8, -16, tx - 3.0, ty + 6, tx, ty)
                ctx.curve_to(tx + 3.2, ty + 7, bx + 5.4, -15, bx + 4.6, -7.5); ctx.close_path()
            outlined(ctx, ear, EAR)
            ctx.save(); ear(); ctx.clip()
            ctx.new_path(); ctx.arc(tx, ty + 1.5, 4.6, 0, 2 * math.pi); ctx.set_source_rgba(*hx(TIP)); ctx.fill()
            ctx.restore()
            ctx.set_source_rgba(*hx('ffffff')); ctx.set_line_width(0.9); ctx.set_line_cap(cairo.LINE_CAP_ROUND)
            for i in range(3):
                ctx.new_path(); ctx.move_to(bx - 1.5 + i * 1.4, -9.5); ctx.line_to(bx - 2.5 + i * 1.2 + (tx - bx) * 0.25, -15 - i * 1.6); ctx.stroke()
        ctx.restore(); return
    # the cardboard box: front face + a darker side face
    def side():
        ctx.new_path(); ctx.move_to(6.2, -10.2); ctx.line_to(10.4, -8.6); ctx.line_to(10.4, 9.6); ctx.line_to(6.2, 10.8); ctx.close_path()
    outlined(ctx, side, BOXD)
    def front():
        ctx.new_path(); ctx.move_to(-11.0, -10.2); ctx.line_to(6.2, -10.2); ctx.line_to(6.2, 10.8); ctx.line_to(-11.0, 10.8); ctx.close_path()
    outlined(ctx, front, BOX)
    ctx.new_path(); ctx.move_to(-10.0, -6.5); ctx.line_to(5.0, -6.6); stroke(ctx, hx('dca17a'), 0.5)
    # her face, drawn on the box
    ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    eyes = ((-6.6, -0.6), (0.6, -0.6))
    for (ex, ey) in eyes:
        if expr in ('normal', 'wide', 'annoyed'):
            sy = 2.4 if expr == 'wide' else (1.3 if expr == 'annoyed' else 2.0)
            ctx.new_path(); ctx.save(); ctx.translate(ex, ey); ctx.scale(1.15, sy); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore()
            ctx.set_source_rgba(*hx(LINE)); ctx.fill()
            ctx.new_path(); ctx.arc(ex - 0.35, ey - 0.6, 0.38, 0, 2 * math.pi); ctx.set_source_rgba(*C_WHITE); ctx.fill()
            for (dx, dy, lx, ly) in ((-1.5, -1.6, -2.8, -2.6), (-1.0, -2.2, -1.8, -3.6), (1.2, -1.9, 2.4, -3.0)):    # lashes
                ctx.new_path(); ctx.move_to(ex + dx, ey + dy); ctx.line_to(ex + lx, ey + ly); stroke(ctx, hx(LINE), 0.6)
        elif expr == 'squint':
            ctx.new_path(); ctx.move_to(ex - 1.6, ey - 1.2); ctx.line_to(ex + 1.2, ey); ctx.line_to(ex - 1.6, ey + 1.2); stroke(ctx, hx(LINE), 0.9)
        else:
            up = expr == 'pet'
            ctx.new_path(); ctx.move_to(ex - 1.8, ey + 0.3); ctx.curve_to(ex - 0.8, ey + (-1.4 if up else 1.2), ex + 0.8, ey + (-1.4 if up else 1.2), ex + 1.8, ey + 0.3)
            stroke(ctx, hx(LINE), 0.9)
    for (bx, by) in ((-7.6, 3.4), (1.6, 3.4)):                 # blush marks
        ctx.new_path(); ctx.save(); ctx.translate(bx, by); ctx.scale(1.6, 0.8); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore()
        ctx.set_source_rgba(*hx('e0705e', 0.55)); ctx.fill()
        for i in range(2):
            ctx.new_path(); ctx.move_to(bx - 1.0 + i * 1.2, by + 0.6); ctx.line_to(bx - 0.2 + i * 1.2, by - 0.6); stroke(ctx, hx('a84a3a'), 0.45)
    ctx.new_path(); ctx.arc(-3.0, 2.2, 0.35, 0, 2 * math.pi); ctx.set_source_rgba(*hx(LINE)); ctx.fill()
    if expr in ('wide', 'pet', 'normal', 'blink'):                 # open smile
        ctx.new_path(); ctx.move_to(-5.0, 4.4); ctx.curve_to(-4.6, 8.0, -1.4, 8.0, -1.0, 4.4); ctx.close_path()
        ctx.set_source_rgba(*hx('8a2f2a')); ctx.fill_preserve(); ctx.set_source_rgba(*hx(LINE)); ctx.set_line_width(0.7); ctx.stroke()
    else:
        ctx.new_path(); ctx.move_to(-4.6, 5.0); ctx.curve_to(-3.8, 5.8, -2.2, 5.8, -1.4, 5.0); stroke(ctx, hx(LINE), 0.7)
    ctx.restore()

def head_elia(ctx, ch, xf, c, tilt, expr, part='front'):
    HAIR, SH, SKIN, BOW = 'f4f4f6', 'cfcfd6', 'f7f3f1', '161618'
    head_begin(ctx, xf, c, tilt)
    sway = ch.get('_hair_sway', 0.0)
    def bow(cx, cy, s=1.0):
        for d in (-1, 1):
            poly(ctx, [(cx, cy), (cx + d * 3.4 * s, cy - 2.0 * s), (cx + d * 3.6 * s, cy + 2.0 * s)])
            ctx.set_source_rgba(*C_OUT); ctx.set_line_width(1.0); ctx.set_line_join(cairo.LINE_JOIN_ROUND); ctx.stroke_preserve()
            ctx.set_source_rgba(*hx(BOW)); ctx.fill()
        ctx.new_path(); ctx.arc(cx, cy, 0.9 * s, 0, 2 * math.pi); ctx.set_source_rgba(*hx(BOW)); ctx.fill()
    if part == 'back':
        for (bx, ex_) in ((-7.0, -10.0), (7.5, 13.0)):              # twin tails down to her waist
            def tail(bx=bx, ex_=ex_):
                ctx.new_path(); ctx.move_to(bx - 2.6, -6)
                ctx.curve_to(bx - 7, 6, ex_ - 4 + sway, 24, ex_ - 1 + sway, 44); ctx.line_to(ex_ + 1.5 + sway, 39); ctx.line_to(ex_ + 3.5 + sway, 44)
                ctx.curve_to(ex_ + 5 + sway, 26, bx + 5, 6, bx + 3.2, -7); ctx.close_path()
            outlined(ctx, tail, HAIR)
            ctx.new_path(); ctx.move_to(bx, -2); ctx.curve_to(bx - 2, 10, ex_ + sway * 0.6, 24, ex_ + 1 + sway, 36); stroke(ctx, hx(SH), 0.8)
        def back():
            ctx.new_path(); ctx.move_to(-9, -8); ctx.curve_to(-11, 0, -10, 8, -8, 12); ctx.line_to(8, 12); ctx.curve_to(11, 6, 11, -2, 9, -9); ctx.close_path()
        outlined(ctx, back, HAIR)
        for (bx, by) in ((-7.6, -11.0), (6.2, -12.0)):              # black bows on top
            for d in (-1, 1):
                def lobe(bx=bx, by=by, d=d):
                    ctx.new_path(); ctx.move_to(bx, by + 1); ctx.curve_to(bx + d * 1.5, by - 5.5, bx + d * 5.5, by - 4.5, bx + d * 4.0, by + 0.5); ctx.close_path()
                outlined(ctx, lobe, BOW)
        ctx.restore(); return
    face_shape(ctx, SKIN)
    ex, ey = -4.0, 1.6
    human_eye(ctx, ex, ey, expr if expr != 'normal' else 'annoyed', '3c3c44', line='121214', lashes=True)
    ctx.new_path()
    if expr in ('normal', 'annoyed', 'pet', 'blink', 'sleep'):     # the wide grin
        ctx.move_to(-6.6, 5.8); ctx.curve_to(-4.8, 9.6, -0.6, 9.8, 1.8, 6.4); ctx.curve_to(-1.0, 7.6, -4.4, 7.4, -6.6, 5.8); ctx.close_path()
        ctx.set_source_rgba(*hx('2a1418')); ctx.fill()
        ctx.new_path(); ctx.move_to(-6.6, 5.8); ctx.curve_to(-4.8, 9.6, -0.6, 9.8, 1.8, 6.4); stroke(ctx, hx('121214'), 0.75)
        ctx.new_path(); ctx.move_to(-5.6, 6.5); ctx.curve_to(-3.4, 7.6, -1.0, 7.6, 0.8, 6.8); stroke(ctx, C_WHITE, 0.6)
    elif expr == 'wide':
        ctx.save(); ctx.translate(-1.8, 7.6); ctx.scale(1.3, 1.5); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore(); ctx.set_source_rgba(*hx('2a1418')); ctx.fill()
    else:
        ctx.move_to(-4.4, 7.4); ctx.curve_to(-2.6, 8.4, -0.8, 8.2, 0.8, 7.2); stroke(ctx, hx('121214'), 0.75)
    def bangs():                                                    # bangs sweeping over her back-side eye
        ctx.new_path(); ctx.move_to(-9.6, 4)
        ctx.curve_to(-11.4, -7, -6, -13.6, 0.4, -13.6); ctx.curve_to(7, -13.4, 11.2, -8, 10.4, 2)
        ctx.line_to(10.8, 11); ctx.line_to(7.6, 6.0); ctx.line_to(6.0, 11.0); ctx.curve_to(4.6, 4.0, 2.4, -0.6, -1.0, -3.4)
        ctx.line_to(-2.4, -0.6); ctx.line_to(-3.8, -4.4); ctx.line_to(-5.6, -1.0); ctx.line_to(-7.2, 6.4); ctx.close_path()
    outlined(ctx, bangs, HAIR)
    hair_lines(ctx, SH, (((-6, -9), (-3, -12), (1, -12.4), (4, -11.4)), ((6, -9), (8.6, -5), (9.2, -1), (9.0, 4))), 0.7)
    bow(6.8, 1.0, 0.75); bow(7.6, 5.0, 0.7)                          # little bow clips on her bangs
    ctx.restore()

def head_noname(ctx, ch, xf, c, tilt, expr, part='front'):
    HAIR, HAIRD, HI, SKIN = '9fdaea', '6fb2cc', 'd6f2f9', '121214'
    head_begin(ctx, xf, c, tilt)
    sway = ch.get('_hair_sway', 0.0)
    if part == 'back':
        def back():
            ctx.new_path(); ctx.move_to(-10, -8)
            ctx.curve_to(-14, 0, -13, 10, -12 + sway * 0.5, 18); ctx.line_to(-8, 14); ctx.line_to(-6 + sway * 0.5, 21); ctx.line_to(-2, 15)
            ctx.line_to(2 + sway * 0.5, 22); ctx.line_to(5, 15); ctx.line_to(9 + sway * 0.5, 21); ctx.line_to(11, 13); ctx.line_to(15 + sway * 0.5, 17)
            ctx.curve_to(15, 6, 14, -4, 9, -9); ctx.close_path()
        outlined(ctx, back, HAIR)
        hair_lines(ctx, HAIRD, (((4, 0), (6, 8), (7 + sway * 0.4, 14), (8 + sway * 0.5, 19)), ((10, -2), (12, 6), (12, 11), (13, 15))), 0.8)
        # the faint halo of little marks above his head
        ctx.set_source_rgba(*hx('e3e9f4', 0.9)); ctx.set_line_width(0.7)
        ctx.new_path(); ctx.save(); ctx.translate(0.5, -17.8); ctx.scale(11.5, 2.6); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore(); ctx.stroke()
        for i in range(9):
            a = math.pi * (1.05 + 0.9 * i / 8)
            x, y = 0.5 + math.cos(a) * 11.5, -17.8 + math.sin(a) * 2.6
            ctx.new_path(); ctx.move_to(x, y - 1.0); ctx.line_to(x + 0.3, y - 2.6); ctx.stroke()
        ctx.restore(); return
    def face():
        ctx.new_path(); ctx.move_to(-8.2, -3); ctx.curve_to(-8.6, 4, -5.6, 9.6, 0.0, 11.4); ctx.curve_to(5.4, 9.6, 8.4, 4, 8.2, -3)
        ctx.curve_to(7.8, -10.4, -7.8, -10.4, -8.2, -3); ctx.close_path()
    outlined(ctx, face, SKIN)
    ex, ey = -3.6, 1.0                                                 # one white eye, no mouth
    if expr in ('normal', 'annoyed', 'wide'):
        h = {'normal': 1.0, 'annoyed': 0.6, 'wide': 1.35}[expr]
        def eye():
            ctx.new_path(); ctx.move_to(ex - 3.1, ey + 0.2); ctx.curve_to(ex - 1.5, ey - 2.0 * h, ex + 1.7, ey - 2.0 * h, ex + 3.1, ey - 0.1)
            ctx.curve_to(ex + 1.7, ey + 1.9 * h, ex - 1.5, ey + 1.9 * h, ex - 3.1, ey + 0.2); ctx.close_path()
        eye(); ctx.set_source_rgba(*C_WHITE); ctx.fill()
        ctx.save(); eye(); ctx.clip()
        ctx.new_path(); ctx.arc(ex + 0.2, ey + 0.1, 1.3, 0, 2 * math.pi); ctx.set_source_rgba(*hx('3b5566')); ctx.fill()
        ctx.new_path(); ctx.arc(ex + 0.2, ey + 0.1, 0.62, 0, 2 * math.pi); ctx.set_source_rgba(*hx('0c0c10')); ctx.fill()
        ctx.restore()
    elif expr == 'squint':
        ctx.new_path(); ctx.move_to(ex - 2.0, ey - 1.2); ctx.line_to(ex + 1.6, ey); ctx.line_to(ex - 2.0, ey + 1.2); stroke(ctx, C_WHITE, 0.9)
    else:
        up = expr == 'pet'
        ctx.new_path(); ctx.move_to(ex - 2.2, ey); ctx.curve_to(ex - 1, ey + (-1.2 if up else 1.0), ex + 1, ey + (-1.2 if up else 1.0), ex + 2.2, ey); stroke(ctx, C_WHITE, 0.9)
    def bangs():                                                       # messy fringe, strands down both sides of his face
        ctx.new_path(); ctx.move_to(-10.0, 9.0)
        ctx.curve_to(-12.2, 2, -11.8, -9, -6.0, -13.2); ctx.curve_to(-1.0, -16.0, 6.0, -15.4, 9.6, -11.2)
        ctx.curve_to(12.6, -7.6, 12.6, 0, 11.6, 6); ctx.line_to(12.4, 13.0); ctx.line_to(9.4, 8.6); ctx.line_to(8.8, 14.0)
        ctx.line_to(6.8, 7.0); ctx.line_to(6.2, 3.0); ctx.curve_to(5.4, -1.6, 3.6, -4.6, 1.6, -6.0); ctx.line_to(0.8, -3.2)
        ctx.line_to(-0.6, -6.6); ctx.line_to(-2.6, -4.2); ctx.line_to(-3.8, -7.2); ctx.line_to(-5.6, -4.6); ctx.line_to(-6.8, -6.4)
        ctx.line_to(-7.4, -1.0); ctx.line_to(-7.9, 4.0); ctx.line_to(-8.6, 11.6); ctx.close_path()
    outlined(ctx, bangs, HAIR)
    hair_lines(ctx, HI, (((-8, -9.6), (-4.6, -12.6), (0, -13.4), (4, -12.4)), ((6, -10.6), (9.2, -7.4), (10.4, -2), (10.6, 4)),
                         ((-10.2, -3), (-10.8, 2), (-10.2, 6), (-9.4, 9))))
    hair_lines(ctx, HAIRD, (((2, -6), (3.6, -3), (4.6, 1), (4.8, 5)), ((-8.6, 0), (-9, 4), (-8.6, 7), (-8.4, 10))), 0.65)
    ctx.restore()

# ------------------------------------------------------------------ register
R.OUTFIT.update(arm=outfit_arm, leg=outfit_leg,
                torso=lambda ctx, ch, xf, Rf, pose, phase, legs: ch['outfit']['torso'](ctx, ch, xf, Rf, pose, phase, legs),
                back=lambda ctx, ch, xf, Rf, pose, phase, mode: ch['outfit'].get('back', lambda *a: None)(ctx, ch, xf, Rf, pose, phase, mode))
R.HEADS.update(brandon=head_brandon, gabrielle=head_gabrielle, cici=head_cici, elia=head_elia, noname=head_noname)
R.HEAD_BACK.update(['brandon', 'gabrielle', 'cici', 'elia', 'noname'])
R.HEAD_METRICS.update(brandon=(-10.0, 18.0, 12.5), gabrielle=(-10.0, 38.5, 12.0), cici=(-10.5, 28.0, 12.5),
                      elia=(-10.0, 18.5, 12.0), noname=(-10.5, 21.5, 12.5))

R.char('brandon', name='Brandon', head='brandon', legs='planti', arms='hand', torso=None, th=1.1, sh=(13.8, -28.6), hipj=(5.4, -1.4),
       near='5d5c50', far='4c4b41', neck_top=-41.0, sole=3.3, half_w=19,
       outfit=dict(torso=torso_brandon, sweater='5f5e52', arm_skin='f3cdae', arm_skin_far='dcb595', leg_skin='f3cdae', leg_skin_far='dcb595',
                   sleeve=dict(col='5f5e52', r=(4.7, 4.3, 3.8), to=0.9, cuff='56554a'),
                   leg_r=(3.9, 3.0, 2.0), foot=SHOE, shoe='2c2d34',
                   legwear=[dict(col='505669', t0=0.0, t1=1.04, grow=0.0, over=True,
                                 radii=lambda t: 6.0 - 0.6 * min(t, 0.5) * 2 + (1.6 * (t - 0.5) * 2 if t > 0.5 else 0))]))
R.char('gabrielle', name='Gabrielle', head='gabrielle', legs='planti', arms='slim', torso=None, th=1.06, sh=(11.4, -28.4), hipj=(5.0, -1.6),
       near='5d4a8a', far='4c3c72', neck_top=-38.5, sole=3.1, half_w=17,
       outfit=dict(torso=torso_gabrielle, dress='5d4a8a', skirt='6e3f8f', arm_skin='bf8058', arm_skin_far='a96f4a', leg_skin='bf8058', leg_skin_far='a96f4a',
                   sleeve=dict(col='b8acda', r=(3.8, 4.8, 3.2), to=0.96, cuff='a99bd0'),
                   leg_r=(3.3, 2.5, 1.7), foot=MARY_JANE, shoe='2e1a4a', strap=True,
                   legwear=[dict(col='d9a2cd', t0=0.30, t1=1.0, grow=0.35)]))
R.char('cici', name='Cici', head='cici', legs='planti', arms='slim', torso=None, th=1.06, sh=(12.0, -28.4), hipj=(5.2, -1.6),
       near='2f2f31', far='242426', neck_top=-38.5, sole=3.0, half_w=18,
       outfit=dict(torso=torso_cici, back=back_cici, sweater='2f2f31', chest='fdeedf', arm_skin='7b4521', arm_skin_far='693a1c',
                   leg_skin='ffc857', leg_skin_far='e8b347',
                   sleeve=dict(col='2f2f31', r=(4.4, 4.8, 4.0), to=0.84, cuff='222224'),
                   leg_r=(3.4, 2.5, 1.7), foot=SOCK_FOOT, shoe='2a2b38',
                   legwear=[dict(col='2a2b38', t0=0.46, t1=1.0, grow=0.4)]))
R.char('elia', name='Elia', head='elia', legs='planti', arms='slim', torso=None, th=1.04, sh=(11.2, -28.4), hipj=(5.0, -1.6),
       near='1a1a1d', far='121214', neck_top=-38.5, sole=3.1, half_w=20,
       outfit=dict(torso=torso_elia, back=back_elia, dress='1b1b1e', skirt='202024', face='f7f3f1',
                   arm_skin='1b1b1e', arm_skin_far='141416', leg_skin='f6f6f7', leg_skin_far='dedee2',
                   puff=dict(col='ededf0', r=4.6, len=0.55, stripes='1d1d20'),
                   leg_r=(3.2, 2.4, 1.7), foot=MARY_JANE, shoe='141416', strap=True, legwear=[]))
R.char('noname', name='No Name', head='noname', legs='planti', arms='hand', torso=None, th=1.14, sh=(12.8, -29.4), hipj=(5.2, -1.4),
       near='141416', far='0c0c0e', neck_top=-42.0, sole=3.0, scale=1.08, leg=(24.0, 24.0), hip_dy=-6.0, half_w=17,
       outfit=dict(torso=torso_noname, arm_skin='141416', arm_skin_far='0c0c0e', leg_skin='141416', leg_skin_far='0c0c0e',
                   leg_r=(3.6, 2.7, 1.8), foot=R.FOOT_BARE, shoe='141416', legwear=[]))
