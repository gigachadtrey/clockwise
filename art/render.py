"""Family desktop-pet renderer: Clockwise (clock + teen head), Counterclockwise, Mina, Yottsu.

All characters share one pose vocabulary (poses.py). Bodies are posed in a "facing left"
base space and transformed (rotation about a pivot for dangling, mirror for facing right).
Clock faces are never mirrored, so their hands always read 12 + down-right.
"""
import math
import cairocffi as cairo

W, H = 120, 150
GY = 146
SS = 2
OL = 1.15
D = math.radians

def hx(s, a=1.0):
    s = s.lstrip('#')
    return (int(s[0:2], 16) / 255, int(s[2:4], 16) / 255, int(s[4:6], 16) / 255, a)

def u(a):
    return (math.cos(a), math.sin(a))

def add(p, q, k=1.0):
    return (p[0] + q[0] * k, p[1] + q[1] * k)

C_OUT = hx('07070b')
C_INK = hx('101015')
C_WHITE = hx('ffffff')

# ------------------------------------------------------------------ transform
class Xf:
    def __init__(self, facing=-1, rot=0.0, pivot=(60, 20), scale=1.0):
        self.f, self.rot, self.pivot, self.k = facing, rot, pivot, scale

    def __call__(self, p):
        x, y = p
        if self.k != 1.0:
            x, y = 60 + (x - 60) * self.k, GY + (y - GY) * self.k
        if self.rot:
            c, s = math.cos(self.rot), math.sin(self.rot)
            dx, dy = x - self.pivot[0], y - self.pivot[1]
            x, y = self.pivot[0] + dx * c - dy * s, self.pivot[1] + dx * s + dy * c
        if self.f > 0:
            x = W - x
        return (x, y)

    def matrix(self):
        rm = cairo.Matrix()
        rm.translate(*self.pivot); rm.rotate(self.rot); rm.translate(-self.pivot[0], -self.pivot[1])
        mm = cairo.Matrix(-1, 0, 0, 1, W, 0) if self.f > 0 else cairo.Matrix()
        if self.k != 1.0:
            sm = cairo.Matrix(self.k, 0, 0, self.k, 60 * (1 - self.k), GY * (1 - self.k))
            return sm.multiply(rm.multiply(mm))
        return rm.multiply(mm)

# ------------------------------------------------------------------ shapes
def capsule_path(ctx, c1, r1, c2, r2):
    dx, dy = c2[0] - c1[0], c2[1] - c1[1]
    d = math.hypot(dx, dy)
    if d <= abs(r1 - r2) + 1e-6:
        c, r = (c1, r1) if r1 >= r2 else (c2, r2)
        ctx.new_sub_path(); ctx.arc(c[0], c[1], r, 0, 2 * math.pi); ctx.close_path()
        return
    ang = math.atan2(dy, dx)
    phi = math.acos(max(-1, min(1, (r1 - r2) / d)))
    ctx.new_sub_path()
    ctx.arc(c1[0], c1[1], r1, ang + phi, ang + 2 * math.pi - phi)
    ctx.arc(c2[0], c2[1], r2, ang - phi, ang + phi)
    ctx.close_path()

def poly_cw(pts):
    a = 0
    for i in range(len(pts)):
        x1, y1 = pts[i]; x2, y2 = pts[(i + 1) % len(pts)]
        a += x1 * y2 - x2 * y1
    return pts if a > 0 else pts[::-1]

class Limb:
    def __init__(self, xf):
        self.xf, self.caps, self.polys = xf, [], []

    def cap(self, p1, r1, p2, r2):
        self.caps.append((self.xf(p1), r1, self.xf(p2), r2))

    def poly(self, pts):
        self.polys.append(poly_cw([self.xf(p) for p in pts]))

    def path(self, ctx, grow):
        for c1, r1, c2, r2 in self.caps:
            capsule_path(ctx, c1, r1 + grow, c2, r2 + grow)

    def draw(self, ctx, color, outline=True):
        if outline:
            ctx.set_source_rgba(*C_OUT); ctx.new_path(); self.path(ctx, OL); ctx.fill()
            for pts in self.polys:
                ctx.new_path(); ctx.move_to(*pts[0])
                for p in pts[1:]: ctx.line_to(*p)
                ctx.close_path()
                ctx.set_line_width(2 * OL); ctx.set_line_join(cairo.LINE_JOIN_ROUND)
                ctx.fill_preserve(); ctx.stroke()
        ctx.set_source_rgba(*color); ctx.new_path(); self.path(ctx, 0)
        for pts in self.polys:
            ctx.new_sub_path(); ctx.move_to(*pts[0])
            for p in pts[1:]: ctx.line_to(*p)
            ctx.close_path()
        ctx.fill()

class Multi:
    """Several limbs drawn one after another, each in its own colour (clothes over skin).
    deco: optional fn(ctx) drawn clipped to that limb's shape (stripes, patterns)."""
    def __init__(self): self.parts = []
    def add(self, limb, color, deco=None): self.parts.append((limb, color, deco)); return self
    def draw(self, ctx, color, outline=True):
        for lb, c, deco in self.parts:
            col = hx(c) if isinstance(c, str) else (c or color)
            lb.draw(ctx, col, outline)
            if deco:
                ctx.save(); ctx.new_path(); lb.path(ctx, 0)
                for pts in lb.polys:
                    ctx.new_sub_path(); ctx.move_to(*pts[0])
                    for q in pts[1:]: ctx.line_to(*q)
                    ctx.close_path()
                ctx.clip(); deco(ctx); ctx.restore()

# hooks filled in by newchars.py (characters with an 'outfit')
OUTFIT = {}
HEADS = {}
HEAD_BACK = set()
HEAD_METRICS = {}

def stroke(ctx, col, w):
    ctx.set_source_rgba(*col); ctx.set_line_width(w); ctx.stroke()

def heart(ctx, x, y, s, col):
    ctx.new_path()
    ctx.move_to(x, y + s * 0.95)
    ctx.curve_to(x - s * 1.7, y - s * 0.1, x - s * 0.85, y - s * 1.35, x, y - s * 0.45)
    ctx.curve_to(x + s * 0.85, y - s * 1.35, x + s * 1.7, y - s * 0.1, x, y + s * 0.95)
    ctx.close_path()
    ctx.set_source_rgba(*hx('5a1426')); ctx.set_line_width(0.9); ctx.set_line_join(cairo.LINE_JOIN_ROUND)
    ctx.stroke_preserve(); ctx.set_source_rgba(*col); ctx.fill()

def sparkle(ctx, x, y, r, col=C_WHITE):
    k = 0.22
    pts = [(0, -r), (k * r, -k * r), (r, 0), (k * r, k * r), (0, r), (-k * r, k * r), (-r, 0), (-k * r, -k * r)]
    ctx.new_path(); ctx.move_to(x + pts[0][0], y + pts[0][1])
    for i in range(1, 9):
        p0 = pts[(i - 1) % 8]; p1 = pts[i % 8]
        if i % 2:   # tip -> inner: curve inward
            ctx.curve_to(x + p0[0] * 0.5, y + p0[1] * 0.5, x + p1[0] * 0.6, y + p1[1] * 0.6, x + p1[0], y + p1[1])
        else:
            ctx.curve_to(x + p0[0] * 0.6, y + p0[1] * 0.6, x + p1[0] * 0.5, y + p1[1] * 0.5, x + p1[0], y + p1[1])
    ctx.close_path(); ctx.set_source_rgba(*col); ctx.fill()

# ------------------------------------------------------------------ legs
def solve_ik2(hip, ank, la, lb, knee_forward=True):
    dx, dy = ank[0] - hip[0], ank[1] - hip[1]
    d = math.hypot(dx, dy)
    d = min(d, la + lb - 0.05)
    d = max(d, abs(la - lb) + 0.05)
    base = math.atan2(dy, dx)
    a = math.acos(max(-1, min(1, (la * la + d * d - lb * lb) / (2 * la * d))))
    k1 = add(hip, u(base + a), la); k2 = add(hip, u(base - a), la)
    knee = min(k1, k2, key=lambda k: k[0]) if knee_forward else max(k1, k2, key=lambda k: k[0])
    ang = math.atan2(ank[1] - knee[1], ank[0] - knee[0])
    return knee, add(knee, u(ang), lb)

# Clockwise digitigrade: lightning-bolt zigzag, low knee, short shin, long last segment
DL1, DL2, DL3 = 27.0, 12.0, 28.5
DDELTA = D(-120)
DPREF = D(106)
DRAD = (4.7, 3.6, 3.4, 3.0, 2.9, 2.4)

def digi_ik(hip, ank, pref=None):
    pref = DPREF if pref is None else pref
    best, cands, prev = None, [], None
    for i in range(641):
        th = D(30) + D(200) * i / 640
        k = add(hip, u(th), DL1)
        hk = add(k, u(th + DDELTA), DL2)
        e = math.hypot(ank[0] - hk[0], ank[1] - hk[1]) - DL3
        if prev is not None and (prev <= 0) != (e <= 0):
            cands.append(th)
        if best is None or abs(e) < best[1]:
            best = (th, abs(e))
        prev = e
    th = min(cands, key=lambda t: abs(t - pref)) if cands else best[0]
    k = add(hip, u(th), DL1)
    hk = add(k, u(th + DDELTA), DL2)
    mt = math.atan2(ank[1] - hk[1], ank[0] - hk[0])
    return k, hk, add(hk, u(mt), DL3)

def digi_fk(hip, th, mt, shrel=None):
    shrel = DDELTA if shrel is None else shrel
    k = add(hip, u(th), DL1)
    hk = add(k, u(th + shrel), DL2)
    return k, hk, add(hk, u(mt), DL3)

BOOT_CW = [(2.6, -2.4), (3.4, 1.2), (3.0, 5.0), (-10.0, 5.0), (-14.6, 3.3), (-13.8, 2.3),
           (-9.0, 1.5), (-3.4, -0.6), (-1.8, -2.6)]
FOOT_SLIM = [(2.0, -1.6), (2.6, 1.6), (2.2, 3.0), (-8.0, 3.0), (-10.2, 2.2), (-9.4, 1.2), (-5.0, 0.2), (-1.6, -1.6)]
FOOT_BARE = [(2.4, -1.8), (3.0, 1.6), (2.6, 3.0), (-9.2, 3.0), (-10.6, 2.0), (-9.6, 0.6), (-5.2, -0.2), (-1.8, -1.8)]

def rot_pts(pts, a, ang, sc=1.0):
    c, s = math.cos(ang), math.sin(ang)
    return [(a[0] + (x * c - y * s) * sc, a[1] + (x * s + y * c) * sc) for x, y in pts]

# ------------------------------------------------------------------ character table
CH = {}

def char(key, **kw):
    CH[key] = kw

TORSO_CW = [('M', (-3.6, -32.5)), ('C', (-8, -34.2), (-13, -34.0), (-16.6, -32.8)), ('L', (-19.8, -30.6)),
            ('C', (-19.6, -28.0), (-18.0, -24.8), (-16.0, -22.6)), ('C', (-13.6, -17.5), (-10.2, -13.0), (-9.4, -8.5)),
            ('C', (-9.2, -5.0), (-10.8, -2.6), (-10.6, 0.8))]
TORSO_FEM = [('M', (-2.4, -32.6)), ('C', (-6, -33.8), (-10.5, -33.4), (-12.6, -31.2)),
             ('C', (-14.2, -29.6), (-13.8, -26.4), (-11.6, -24.4)), ('C', (-10.8, -20), (-9.8, -17), (-8.8, -15.5)),
             ('C', (-7.2, -12.8), (-5.6, -11.2), (-5.8, -8.8)), ('C', (-6.2, -6.0), (-10.6, -3.6), (-9.8, 0.6))]
TORSO_MASC = [('M', (-3.0, -32.8)), ('C', (-7.5, -34.5), (-13, -34), (-15.6, -31.6)),
              ('C', (-17.6, -29.6), (-17.2, -26.0), (-14.4, -24.0)), ('C', (-12.6, -19.5), (-9.0, -14.0), (-7.4, -9.0)),
              ('C', (-7.2, -5.6), (-8.6, -3.0), (-8.4, 0.8))]

char('clock', name='Clockwise', head='clock', legs='digi', arms='claw', torso=TORSO_CW, th=1.22, tsx=1.1,
     sh=(15.4, -28.0), hipj=(6.3, -1.2), boot_k=1.15, near='1c1f2a', far='12141b', neck_top=-47.0, hip_dy=-10.5, neck_r=3.7,
     clock=dict(R=13.5, rim='4d6489', rimd='2c3b5a', rimhi='8299c0', rimlo='3b5075', face='eef3f8', facesh='d3dce8',
                hand='c42a34', handd='6e1219', hands=((0, 0.93, 1.25), (135, 0.92, 1.25)), style='cw'))
char('teen', name='Clockwise', head='teen', legs='digi', arms='claw', torso=TORSO_CW, th=1.22, tsx=1.1,
     sh=(15.4, -28.0), hipj=(6.3, -1.2), boot_k=1.15, near='1c1f2a', far='12141b', neck_top=-47.0, hip_dy=-10.5, neck_r=3.7)
char('ccw', name='Counterclockwise', head='clock', legs='planti', arms='slim', torso=TORSO_FEM, th=1.06,
     sh=(11.8, -28.6), hipj=(5.2, -1.6), near='17171c', far='0f0f13', neck_top=-38.5, foot=FOOT_SLIM, sole=3.0,
     clock=dict(R=12.5, rim='7a2b31', rimd='4e1a1f', rimhi='a8545b', rimlo='5e2026', face='f3cdcb', facesh='e3b0b0',
                hand='5d6c90', handd='3a4562', hands=((0, 0.99, 1.15), (138, 0.99, 1.15)), style='ccw'))
char('yottsu', name='Yottsu', head='yottsu', legs='planti', arms='hand', torso=TORSO_MASC, th=1.1,
     sh=(14.6, -28.4), hipj=(5.6, -1.4), near='1b1b22', far='111116', neck_top=-41.0, foot=FOOT_BARE, sole=3.0, tail=True)
char('mina', name='Mina', head='mina', legs='robe', arms='sleeve', torso=None, th=1.08,
     sh=(12.6, -29.0), hipj=(5.0, -1.5), near='2d2633', far='241e29', neck_top=-41.0, sole=4.5)

# ------------------------------------------------------------------ torso
def build_side(segs, T):
    """segs describe the LEFT half from the neck down to the bottom; returns full closed path ops."""
    ops = []
    pts = []
    for s in segs:
        if s[0] == 'M': pts.append(s[1])
        elif s[0] == 'L': pts.append(s[1])
        else: pts.append(s[3])
    def mir(p): return (-p[0], p[1])
    ops.append(('M', T(*segs[0][1])))
    for s in segs[1:]:
        if s[0] == 'L': ops.append(('L', T(*s[1])))
        else: ops.append(('C', T(*s[1]), T(*s[2]), T(*s[3])))
    end = pts[-1]
    ops.append(('C', T(end[0] * 0.75, end[1] + 2.6), T(-end[0] * 0.75, end[1] + 2.6), T(-end[0], end[1])))
    for i in range(len(segs) - 1, 0, -1):
        s, prevp = segs[i], pts[i - 1]
        if s[0] == 'L': ops.append(('L', T(*mir(prevp))))
        else: ops.append(('C', T(*mir(s[2])), T(*mir(s[1])), T(*mir(prevp))))
    return ops

def run_ops(ctx, ops):
    ctx.new_path()
    for o in ops:
        if o[0] == 'M': ctx.move_to(*o[1])
        elif o[0] == 'L': ctx.line_to(*o[1])
        else: ctx.curve_to(*o[1], *o[2], *o[3])
    ctx.close_path()

def draw_torso(ctx, ch, xf, R, color):
    th = ch['th']; tsx = ch.get('tsx', 1.0)
    T = lambda x, y: xf(R(x * tsx, y * th))
    neck = Limb(xf)
    nt = ch['neck_top']
    nr = ch.get('neck_r', 3.0 if ch['torso'] is not TORSO_FEM else 2.3)
    neck.cap(R(0, -31 * th), nr + 0.4, R(0, nt + 1.0), nr)
    neck.draw(ctx, hx(ch['far']))
    ops = build_side(ch['torso'], T)
    run_ops(ctx, ops)
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL)
    ctx.set_line_join(cairo.LINE_JOIN_MITER); ctx.set_miter_limit(6); ctx.stroke_preserve()
    ctx.set_source_rgba(*hx(ch['near'])); ctx.fill()
    ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    if ch['torso'] is TORSO_CW:
        ctx.set_source_rgba(*hx('3d4560')); ctx.set_line_width(0.95)
        for sgn in (-1, 1):
            ctx.new_path(); ctx.move_to(*T(5.5 * sgn, -32.6))
            ctx.curve_to(*T(10 * sgn, -33.4), *T(13.5 * sgn, -32.4), *T(17.5 * sgn, -29.4)); ctx.stroke()

    elif ch['torso'] is TORSO_FEM:
        # white rim-light strokes like Cici's drawing
        ctx.set_source_rgba(*hx('e9e9f2', 0.9)); ctx.set_line_width(0.85)
        ctx.new_path(); ctx.move_to(*T(8.6, -15)); ctx.curve_to(*T(6.4, -11.5), *T(5.6, -9.5), *T(6.0, -7.5)); ctx.stroke()
        ctx.new_path(); ctx.move_to(*T(7.2, -6.2)); ctx.curve_to(*T(9.6, -4.4), *T(9.9, -2.0), *T(9.4, 0.2)); ctx.stroke()
        ctx.set_source_rgba(*hx('34343f')); ctx.set_line_width(0.7)
        ctx.new_path(); ctx.move_to(*T(-6.5, -20.5)); ctx.curve_to(*T(-4, -17.6), *T(-1, -17.6), *T(0.6, -19.4)); ctx.stroke()
    elif ch['torso'] is TORSO_MASC:
        ctx.set_source_rgba(*hx('2e2f3d')); ctx.set_line_width(0.75)
        ctx.new_path(); ctx.move_to(*T(-10, -22)); ctx.curve_to(*T(-6, -18.6), *T(-2, -19.0), *T(0, -21)); ctx.stroke()
        ctx.new_path(); ctx.move_to(*T(10, -22)); ctx.curve_to(*T(6, -18.6), *T(2, -19.0), *T(0, -21)); ctx.stroke()
        for yy in (-15.5, -11.5):
            ctx.new_path(); ctx.move_to(*T(-3.4, yy)); ctx.line_to(*T(3.4, yy)); ctx.stroke()
        ctx.new_path(); ctx.move_to(*T(0, -19)); ctx.line_to(*T(0, -8.5)); ctx.stroke()
        ctx.set_source_rgba(*hx('3c4153')); ctx.set_line_width(0.9)
        for sgn in (-1, 1):
            ctx.new_path(); ctx.move_to(*T(5 * sgn, -33.2)); ctx.curve_to(*T(10 * sgn, -34), *T(13.5 * sgn, -33), *T(16 * sgn, -30.4)); ctx.stroke()

# ------------------------------------------------------------------ arms
ARM_LEN = {'claw': (21.5, 20.5), 'slim': (16.0, 15.5), 'hand': (17.0, 16.0), 'sleeve': (15.5, 13.5)}

def add_arm(limb, ch, sh, a_up, a_fore, a_hand, spread=D(22), curl=0.0, part='all'):
    style = ch['arms']
    up_ok, lo_ok = part in ('all', 'upper'), part in ('all', 'lower')
    if style == 'claw':
        UA, FA = 21.5, 20.5
        e = add(sh, u(a_up), UA); mid = add(e, u(a_fore), FA * 0.42); w = add(e, u(a_fore), FA)
        if up_ok: limb.cap(sh, 3.3, e, 2.3)
        if not lo_ok: return w
        limb.cap(e, 2.4, mid, 3.4); limb.cap(mid, 3.4, w, 2.1)
        palm = add(w, u(a_hand), 2.6); limb.cap(w, 2.3, palm, 2.6)
        for i, off in enumerate((-spread, 0.0, spread)):
            a1 = a_hand + off * 0.8
            f1 = add(palm, u(a1), 3.6); f2 = add(f1, u(a1 + curl * (1 if i != 1 else 0.7)), 4.2)
            limb.cap(palm, 1.25, f1, 0.95); limb.cap(f1, 0.95, f2, 0.18)
        tb = add(palm, u(a_hand - D(70)), 2.8); limb.cap(palm, 1.1, tb, 0.3)
        return w
    slim = style == 'slim'
    UA, FA = (16.0, 15.5) if slim else (17.0, 16.0)
    r0, r1, r2, r3 = (2.5, 1.9, 1.85, 1.45) if slim else (3.0, 2.3, 2.4, 1.85)
    e = add(sh, u(a_up), UA); w = add(e, u(a_fore), FA)
    if up_ok: limb.cap(sh, r0, e, r1)
    if not lo_ok: return w
    limb.cap(e, r2, w, r3)
    palm = add(w, u(a_hand), 2.0)
    limb.cap(w, r3, palm, 2.0 if slim else 2.3)
    for off in (-spread * 0.9, -spread * 0.3, spread * 0.3, spread * 0.9):
        a1 = a_hand + off
        f1 = add(palm, u(a1), 3.4 if slim else 3.7)
        limb.cap(palm, 0.8, f1, 0.6)
    tb = add(palm, u(a_hand - D(65)), 2.6); limb.cap(palm, 0.9, tb, 0.6)
    return w

# ------------------------------------------------------------------ heads
def draw_clock_head(ctx, ch, xf, c_base, tilt, expr):
    st = ch['clock']; HR = st['R']
    f = xf.f
    c = xf(c_base)
    tilt_final = -(xf.rot + tilt) if f > 0 else (xf.rot + tilt)
    th = HR / 22.0
    back = (-f * 2.8 * th, 0.6 * th)
    for (cx, cy, col) in ((c[0] + back[0], c[1] + back[1], st['rimd']), (c[0], c[1], st['rim'])):
        ctx.new_path(); ctx.arc(cx, cy, HR + OL, 0, 2 * math.pi); ctx.set_source_rgba(*C_OUT); ctx.fill()
        ctx.new_path(); ctx.arc(cx, cy, HR, 0, 2 * math.pi); ctx.set_source_rgba(*hx(col)); ctx.fill()
    ctx.save(); ctx.translate(*c); ctx.rotate(tilt_final)
    ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    ctx.set_source_rgba(*hx(st['rimhi'])); ctx.set_line_width(1.4 * th)
    ctx.new_path(); ctx.arc(0, 0, HR - 2.2 * th, D(200), D(260)); ctx.stroke()
    ctx.set_source_rgba(*hx(st['rimlo'])); ctx.set_line_width(1.2 * th)
    ctx.new_path(); ctx.arc(0, 0, HR - 2.0 * th, D(20), D(110)); ctx.stroke()
    inner = HR - 4.6 * th
    ctx.new_path(); ctx.arc(0, 0, inner, 0, 2 * math.pi); ctx.set_source_rgba(*hx('0b0b11')); ctx.fill()
    FR = HR - 6.0 * th if st['style'] == 'cw' else HR - 5.4 * th
    ctx.new_path(); ctx.arc(0, 0, FR, 0, 2 * math.pi)
    g = cairo.RadialGradient(-4 * th, -5 * th, 2 * th, 0, 0, FR)
    g.add_color_stop_rgba(0, *hx(st['face'])); g.add_color_stop_rgba(0.72, *hx(st['face'])); g.add_color_stop_rgba(1, *hx(st['facesh']))
    ctx.set_source(g); ctx.fill()
    ctx.save(); ctx.new_path(); ctx.arc(0, 0, FR, 0, 2 * math.pi); ctx.clip()
    if st['style'] == 'cw':
        ctx.scale(th, th); face_cw(ctx, f, expr, max(1.0, 0.8 / th))
    else:
        k2 = HR / 16.5; ctx.scale(k2, k2); face_ccw(ctx, f, expr, FR / k2)
    ctx.restore()
    for (a, ln, w) in st['hands']:
        a = D(a); ln = ln * FR
        ex, ey = math.sin(a) * ln, -math.cos(a) * ln
        ctx.new_path(); ctx.move_to(0, 0); ctx.line_to(ex, ey)
        ctx.set_source_rgba(*hx(st['handd'])); ctx.set_line_width(w + 0.8); ctx.stroke()
        ctx.new_path(); ctx.move_to(0, 0); ctx.line_to(ex, ey)
        ctx.set_source_rgba(*hx(st['hand'])); ctx.set_line_width(w); ctx.stroke()
    ctx.new_path(); ctx.arc(0, 0, 1.35, 0, 2 * math.pi); ctx.set_source_rgba(*hx(st['handd'])); ctx.fill()
    ctx.new_path(); ctx.arc(0, 0, 0.9, 0, 2 * math.pi); ctx.set_source_rgba(*hx(st['hand'])); ctx.fill()
    ctx.restore()
    if expr == 'pet':
        pet_hearts(ctx, c, HR, f)

def pet_hearts(ctx, c, r, f, phase=0):
    pass  # hearts are drawn by render_pose (needs the frame phase)

def blush(ctx, x, y, rx=2.6, ry=1.3, a=0.55):
    ctx.save(); ctx.translate(x, y); ctx.scale(rx, ry); ctx.new_path(); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore()
    ctx.set_source_rgba(*hx('f2788f', a)); ctx.fill()

def face_cw(ctx, f, expr, lw=1.0):
    """Clockwise (drawn at the R=22 scale, dial radius 16): big round eyes sunk in dark smudgy sockets,
    heavy flat lids over the top half, tiny pupils, lash flicks; small wavy frown with one fang."""
    s = f * 1.1
    INK = hx('0d0e13')
    ctx.set_line_cap(cairo.LINE_CAP_ROUND); ctx.set_line_join(cairo.LINE_JOIN_ROUND)
    for side in (-1, 1):
        ex, ey, er = s + side * 9.9, -2.9, 4.5
        o = side
        # dark socket smudge + blue-grey bags
        g = cairo.RadialGradient(ex, ey + 0.9, er * 0.5, ex, ey + 1.3, er + 3.6)
        g.add_color_stop_rgba(0.0, *hx('121319', 0.97)); g.add_color_stop_rgba(0.50, *hx('1f232d', 0.92))
        g.add_color_stop_rgba(0.74, *hx('56627a', 0.55)); g.add_color_stop_rgba(1.0, *hx('9aa8be', 0.0))
        ctx.new_path(); ctx.save(); ctx.translate(ex, ey + 1.1); ctx.scale(1.0, 0.95); ctx.arc(0, 0, er + 3.6, 0, 2 * math.pi); ctx.restore()
        ctx.set_source(g); ctx.fill()
        if expr in ('normal', 'annoyed', 'wide'):
            lid = {'normal': ey - 0.4, 'annoyed': ey + 0.9, 'wide': ey - 3.0}[expr]
            ctx.new_path(); ctx.arc(ex, ey, er, 0, 2 * math.pi); ctx.set_source_rgba(*hx('f3f6f8')); ctx.fill()
            # heavy upper lid over the top of the eyeball
            ctx.save(); ctx.new_path(); ctx.arc(ex, ey, er, 0, 2 * math.pi); ctx.clip()
            lg = cairo.LinearGradient(0, ey - er, 0, lid)
            lg.add_color_stop_rgba(0, *hx('3d414c')); lg.add_color_stop_rgba(1, *hx('22252d'))
            ctx.new_path(); ctx.rectangle(ex - er - 1, ey - er - 1, 2 * er + 2, lid - (ey - er - 1)); ctx.set_source(lg); ctx.fill()
            # soft grey shading at the bottom of the eyeball
            sg = cairo.LinearGradient(0, ey + er * 0.2, 0, ey + er)
            sg.add_color_stop_rgba(0, *hx('c9d2dd', 0)); sg.add_color_stop_rgba(1, *hx('a8b4c4', 0.8))
            ctx.new_path(); ctx.rectangle(ex - er, ey, 2 * er, er); ctx.set_source(sg); ctx.fill()
            ctx.restore()
            ctx.new_path(); ctx.arc(ex, ey, er, 0, 2 * math.pi); stroke(ctx, INK, (0.6) * lw)
            # tiny pupil hanging just under the lid
            py_ = lid + 1.15 if expr != 'wide' else ey + 0.2
            ctx.new_path(); ctx.save(); ctx.translate(ex + f * 0.35, py_); ctx.scale(0.62, 0.95); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore()
            ctx.set_source_rgba(*INK); ctx.fill()
            # lid line, running out past the outer corner, with a little lash flick
            ctx.new_path(); ctx.move_to(ex - o * er * 0.98, lid + 0.15); ctx.line_to(ex + o * (er + 1.7), lid - 0.25)
            stroke(ctx, INK, (1.25 if expr != 'wide' else 0.9) * lw)
            ctx.new_path(); ctx.move_to(ex + o * (er + 0.9), lid - 0.2); ctx.line_to(ex + o * (er + 2.1), lid - 1.3)
            stroke(ctx, INK, (0.55) * lw)
        else:
            if expr == 'squint':
                ctx.new_path(); ctx.move_to(ex + o * 3.6, ey - 1.6); ctx.line_to(ex - o * 2.2, ey + 0.4); ctx.line_to(ex + o * 3.6, ey + 2.2)
                stroke(ctx, INK, (1.25) * lw)
                continue
            curve = {'blink': 0.4, 'sleep': 1.4, 'pet': 1.8}[expr]
            ctx.new_path(); ctx.move_to(ex - er, ey + 0.2); ctx.curve_to(ex - er * 0.5, ey + 0.2 + curve, ex + er * 0.5, ey + 0.2 + curve, ex + er, ey + 0.2)
            ctx.line_to(ex + o * (er + 1.3) if o > 0 else ex + er, ey - 0.1)
            stroke(ctx, INK, (1.3) * lw)
            ctx.new_path(); ctx.move_to(ex + o * er, ey + 0.1); ctx.line_to(ex + o * (er + 1.6), ey - 0.9)
            stroke(ctx, INK, (0.55) * lw)
            if expr == 'pet':
                blush(ctx, ex - o * 0.6, ey + 5.6, 2.6, 1.2, 0.6)
    # mouth: small wavy frown, fang at the right end
    mx, my = s - 1.6, 10.6
    ctx.new_path()
    if expr == 'wide':
        ctx.save(); ctx.translate(mx, my + 0.4); ctx.scale(2.3, 1.7); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore()
        ctx.set_source_rgba(*hx('2a1418')); ctx.fill_preserve(); stroke(ctx, INK, (0.8) * lw)
        fx, fy = mx + 1.2, my - 0.9
        ctx.new_path(); ctx.move_to(fx - 0.8, fy); ctx.line_to(fx + 0.8, fy); ctx.line_to(fx, fy + 1.6); ctx.close_path()
        ctx.set_source_rgba(*C_WHITE); ctx.fill()
        return
    if expr == 'pet':
        ctx.move_to(mx - 4.2, my - 0.2); ctx.curve_to(mx - 2.8, my + 1.0, mx - 1.4, my + 0.9, mx - 0.2, my + 0.3)
        ctx.curve_to(mx + 1.0, my + 1.0, mx + 2.6, my + 0.8, mx + 3.6, my - 0.2)
    elif expr == 'squint':
        ctx.move_to(mx - 4.2, my + 0.8); ctx.curve_to(mx - 2.6, my - 1.0, mx - 1.0, my + 1.4, mx + 0.6, my - 0.2)
        ctx.curve_to(mx + 1.8, my - 1.2, mx + 2.8, my + 0.6, mx + 3.8, my + 0.8)
    else:
        drop = 0.5 if expr == 'annoyed' else 0.0
        ctx.move_to(mx - 4.4, my + 0.9 + drop)
        ctx.curve_to(mx - 3.4, my - 0.5, mx - 2.0, my - 0.6, mx - 0.9, my + 0.1)
        ctx.curve_to(mx + 0.2, my + 0.8, mx + 1.8, my + 0.2, mx + 3.6, my + 0.6 + drop)
    stroke(ctx, INK, (0.95) * lw)
    fx, fy = mx + 3.5, my + 0.6
    ctx.new_path(); ctx.move_to(fx - 1.0, fy - 0.1); ctx.line_to(fx + 0.8, fy + 0.1); ctx.line_to(fx - 0.2, fy + 2.4); ctx.close_path()
    ctx.set_source_rgba(*C_WHITE); ctx.fill_preserve(); stroke(ctx, INK, (0.5) * lw)

def face_ccw(ctx, f, expr, FR):
    """Counterclockwise: happy ^ ^ eyes (open-happy, not closed) and a big smile, no tongue."""
    s = f * 1.6
    INK = hx('2a1a1e')
    ctx.set_line_cap(cairo.LINE_CAP_ROUND); ctx.set_line_join(cairo.LINE_JOIN_ROUND)
    for side in (-1, 1):
        ex, ey = s + side * 5.0, -1.6
        ctx.new_path()
        if expr == 'wide':
            ctx.arc(ex, ey, 1.6, 0, 2 * math.pi); ctx.set_source_rgba(*INK); ctx.fill()
            continue
        if expr == 'squint':
            ctx.move_to(ex - side * 2.4, ey - 1.6); ctx.line_to(ex + side * 1.6, ey); ctx.line_to(ex - side * 2.4, ey + 1.6)
            stroke(ctx, INK, 1.4); continue
        if expr == 'sleep':
            ctx.move_to(ex - 2.6, ey); ctx.curve_to(ex - 1.2, ey + 1.6, ex + 1.2, ey + 1.6, ex + 2.6, ey)
            stroke(ctx, INK, 1.3); continue
        # happy eyes: thick upward arcs, like her drawing
        ctx.move_to(ex - 2.8, ey + 1.0); ctx.curve_to(ex - 1.6, ey - 2.2, ex + 1.6, ey - 2.2, ex + 2.8, ey + 1.0)
        stroke(ctx, INK, 1.7)
        if expr == 'pet':
            blush(ctx, ex + side * 0.4, ey + 3.2, 2.1, 1.1, 0.6)
    mx, my = s * 0.9, 4.6
    ctx.new_path()
    if expr == 'wide':
        ctx.save(); ctx.translate(mx, my + 0.6); ctx.scale(2.0, 2.3); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore()
    elif expr == 'sleep':
        ctx.move_to(mx - 2.4, my + 0.4); ctx.curve_to(mx - 1, my + 1.6, mx + 1, my + 1.6, mx + 2.4, my + 0.4)
        stroke(ctx, INK, 1.1); return
    else:
        wdt = 5.4 if expr != 'squint' else 4.4
        ctx.move_to(mx - wdt, my - 0.6)
        ctx.curve_to(mx - wdt * 0.6, my - 0.2, mx + wdt * 0.6, my - 0.2, mx + wdt, my - 0.6)
        ctx.curve_to(mx + wdt * 0.8, my + 5.2, mx - wdt * 0.8, my + 5.2, mx - wdt, my - 0.6)
        ctx.close_path()
    ctx.set_source_rgba(*hx('3b1a20')); ctx.fill_preserve(); stroke(ctx, INK, 0.9)

TEEN_K = 1.0

def draw_teen_head(ctx, ch, xf, c, tilt, expr):
    """Teen Clockwise: black head, long messy black hair, one white sparkle eye, small white mouth."""
    ctx.save(); ctx.transform(xf.matrix()); ctx.translate(*c); ctx.rotate(tilt); ctx.scale(TEEN_K, TEEN_K)
    HAIR, HAIRHI, SKIN = hx('16161d'), hx('3b3e52'), hx('1d1d26')
    def outlined(path_fn, col):
        path_fn(); ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL); ctx.set_line_join(cairo.LINE_JOIN_ROUND)
        ctx.stroke_preserve(); ctx.set_source_rgba(*col); ctx.fill()
    # back hair: long messy strands down past the jaw
    def back():
        ctx.new_path(); ctx.move_to(-10, -7)
        ctx.curve_to(-15, 1, -14, 11, -16.5, 21); ctx.line_to(-12, 16.5); ctx.line_to(-11.5, 24); ctx.line_to(-7.5, 17)
        ctx.line_to(-4.5, 22.5); ctx.line_to(-0.5, 15); ctx.line_to(3.5, 23); ctx.line_to(6.5, 16.5); ctx.line_to(10.5, 23.5)
        ctx.line_to(11.5, 16); ctx.line_to(16.5, 20.5); ctx.curve_to(14.5, 10, 15.5, 0, 10.5, -7); ctx.close_path()
    outlined(back, HAIR)
    def face():
        ctx.new_path(); ctx.save(); ctx.scale(9.4, 10.8); ctx.arc(0, 0.6 / 10.8, 1, 0, 2 * math.pi); ctx.restore()
    outlined(face, SKIN)
    # front hair: messy top + long bangs sweeping over the back-side eye
    def front():
        ctx.new_path(); ctx.move_to(-11.5, -1)
        ctx.curve_to(-13, -10, -7, -15.5, 0, -15.2); ctx.line_to(2, -17.5); ctx.line_to(3.2, -14.6)
        ctx.curve_to(9.5, -13.6, 13, -8, 11.8, 0); ctx.line_to(12.6, 7.5); ctx.line_to(9.2, 4.2); ctx.line_to(8.6, 9.5)
        ctx.line_to(5.6, 4.0); ctx.line_to(3.4, 6.6); ctx.line_to(2.2, 0.8); ctx.curve_to(0.4, -2.6, -1.6, -3.6, -3.6, -3.4)
        ctx.line_to(-5.2, -1.0); ctx.line_to(-6.6, -4.2); ctx.line_to(-8.8, -0.4); ctx.line_to(-9.6, -3.6); ctx.close_path()
    outlined(front, HAIR)
    ctx.set_source_rgba(*HAIRHI); ctx.set_line_width(0.8); ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    for (a, b, cc, d) in (((-8, -10), (-5, -12.5), (-1, -13), (2, -12)), ((4, -11), (7, -9), (9, -5), (9.6, 1)), ((-11, 1), (-12, 6), (-12.5, 10), (-13, 14))):
        ctx.new_path(); ctx.move_to(*a); ctx.curve_to(*b, *cc, *d); ctx.stroke()
    ex, ey = -4.2, 0.6
    if expr in ('normal', 'annoyed', 'wide'):
        sparkle(ctx, ex, ey, 3.4 if expr == 'wide' else (2.4 if expr == 'annoyed' else 3.0))
    elif expr == 'squint':
        ctx.new_path(); ctx.move_to(ex - 2.2, ey - 1.6); ctx.line_to(ex + 1.6, ey); ctx.line_to(ex - 2.2, ey + 1.6); stroke(ctx, C_WHITE, 1.2)
    else:
        ctx.new_path(); ctx.move_to(ex - 2.4, ey); ctx.curve_to(ex - 1, ey + (-1.6 if expr == 'pet' else 1.4), ex + 1, ey + (-1.6 if expr == 'pet' else 1.4), ex + 2.4, ey)
        stroke(ctx, C_WHITE, 1.1)
    if expr == 'pet':
        blush(ctx, ex - 0.4, ey + 3.4, 2.2, 1.0, 0.6)
    mx, my = -2.4, 6.6
    ctx.new_path()
    if expr == 'wide':
        ctx.save(); ctx.translate(mx, my); ctx.scale(1.3, 1.5); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore(); ctx.set_source_rgba(*C_WHITE); ctx.fill()
    else:
        k = 1.0 if expr in ('pet',) else (0.0 if expr == 'annoyed' else 0.6)
        ctx.move_to(mx - 1.9, my); ctx.curve_to(mx - 0.8, my + k, mx + 0.8, my + k, mx + 1.9, my); stroke(ctx, C_WHITE, 0.95)
    ctx.restore()

def draw_yottsu_head(ctx, ch, xf, c, tilt, expr):
    ctx.save(); ctx.transform(xf.matrix()); ctx.translate(*c); ctx.rotate(tilt)
    HAIR, HAIRHI, SKIN, HORN = hx('15151b'), hx('3a3c4c'), hx('1b1b22'), hx('2b2b36')
    def outlined(fn, col):
        fn(); ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL); ctx.set_line_join(cairo.LINE_JOIN_ROUND)
        ctx.stroke_preserve(); ctx.set_source_rgba(*col); ctx.fill()
    # two tall horns
    for sgn in (-1, 1):
        def horn():
            bx = sgn * 4.6
            ctx.new_path(); ctx.move_to(bx - 2.0, -9.5); ctx.curve_to(bx - 1.2, -18, bx + sgn * 1.6, -26, bx + sgn * 3.4, -31.5)
            ctx.curve_to(bx + sgn * 1.4 + 1.2, -24, bx + 1.6, -17, bx + 2.2, -9.5); ctx.close_path()
        outlined(horn, HORN)
        ctx.new_path(); ctx.move_to(sgn * 4.6 - 0.6, -12); ctx.curve_to(sgn * 4.6 - 0.2, -18, sgn * 5.6, -24, sgn * 7.0, -28.5)
        stroke(ctx, hx('4a4b5c'), 0.6)
    def face():
        ctx.new_path(); ctx.save(); ctx.scale(9.6, 11.0); ctx.arc(0, 0.04, 1, 0, 2 * math.pi); ctx.restore()
    outlined(face, SKIN)
    # messy hair with anime-boy bangs and one strand between the eyes
    def hair():
        ctx.new_path(); ctx.move_to(-10.4, 1.5)
        ctx.curve_to(-12.8, -6, -9.5, -13.5, -2, -14.6); ctx.line_to(-0.5, -17); ctx.line_to(1.4, -14.4)
        ctx.curve_to(8.6, -14, 12.8, -8, 10.6, 1.5); ctx.line_to(8.6, -2.2); ctx.line_to(7.8, 2.2); ctx.line_to(5.6, -2.8)
        ctx.line_to(3.4, 0.4); ctx.line_to(2.0, -3.4); ctx.line_to(0.9, 2.8); ctx.line_to(-0.4, 3.6); ctx.line_to(-0.6, -3.0)  # the strand
        ctx.line_to(-2.6, 0.2); ctx.line_to(-4.2, -3.2); ctx.line_to(-6.2, 0.6); ctx.line_to(-7.6, -2.6); ctx.line_to(-9.0, 2.6)
        ctx.close_path()
    outlined(hair, HAIR)
    ctx.set_source_rgba(*HAIRHI); ctx.set_line_width(0.75); ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    for (a, b, cc, d) in (((-8, -9), (-5, -12), (-1, -12.6), (2, -11.6)), ((4, -11), (7, -9.5), (8.6, -6), (8.8, -2.5))):
        ctx.new_path(); ctx.move_to(*a); ctx.curve_to(*b, *cc, *d); ctx.stroke()
    for side in (-1, 1):
        ex, ey = side * 4.3 - 0.8, 3.0
        ctx.new_path()
        if expr in ('normal', 'wide', 'annoyed'):
            hgt = 1.9 if expr == 'normal' else (2.6 if expr == 'wide' else 1.1)
            ctx.move_to(ex - 2.6, ey); ctx.curve_to(ex - 1.4, ey - hgt * 1.1, ex + 1.4, ey - hgt * 1.1, ex + 2.6, ey - (0.4 if side > 0 else -0.4) * 0)
            ctx.curve_to(ex + 1.4, ey + hgt * 0.9, ex - 1.4, ey + hgt * 0.9, ex - 2.6, ey)
            ctx.close_path(); ctx.set_source_rgba(*C_WHITE); ctx.fill()
        elif expr == 'squint':
            ctx.move_to(ex - side * 2.2, ey - 1.6); ctx.line_to(ex + side * 1.4, ey); ctx.line_to(ex - side * 2.2, ey + 1.6); stroke(ctx, C_WHITE, 1.1)
        else:
            up = expr == 'pet'
            ctx.move_to(ex - 2.3, ey); ctx.curve_to(ex - 1, ey + (-1.6 if up else 1.4), ex + 1, ey + (-1.6 if up else 1.4), ex + 2.3, ey)
            stroke(ctx, C_WHITE, 1.0)
        if expr == 'pet':
            blush(ctx, ex, ey + 2.8, 2.0, 0.9, 0.55)
    mx, my = -0.8, 7.6
    ctx.new_path()
    if expr == 'wide':
        ctx.save(); ctx.translate(mx, my); ctx.scale(1.6, 1.6); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore(); ctx.set_source_rgba(*C_WHITE); ctx.fill()
    elif expr in ('sleep', 'annoyed'):
        ctx.move_to(mx - 1.6, my); ctx.line_to(mx + 1.6, my + (0.0 if expr == 'annoyed' else 0.4)); stroke(ctx, C_WHITE, 0.9)
    else:   # grin with teeth
        ctx.move_to(mx - 3.0, my - 0.6); ctx.curve_to(mx - 1.4, my - 0.2, mx + 1.4, my - 0.2, mx + 3.0, my - 0.6)
        ctx.curve_to(mx + 2.0, my + 2.4, mx - 2.0, my + 2.4, mx - 3.0, my - 0.6); ctx.close_path()
        ctx.set_source_rgba(*C_WHITE); ctx.fill()
        ctx.new_path(); ctx.move_to(mx - 2.4, my + 0.4); ctx.line_to(mx + 2.4, my + 0.4); stroke(ctx, hx('6a6a78'), 0.35)
    ctx.restore()

def draw_mina_head(ctx, ch, xf, c, tilt, expr, part):
    """part='back' draws the long hair behind the body, part='front' the face + bangs."""
    ctx.save(); ctx.transform(xf.matrix()); ctx.translate(*c); ctx.rotate(tilt)
    HAIR, HAIRHI, SKIN = hx('3a3143'), hx('5c4f6a'), hx('f6dcc8')
    def outlined(fn, col, w=OL):
        fn(); ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * w); ctx.set_line_join(cairo.LINE_JOIN_ROUND)
        ctx.stroke_preserve(); ctx.set_source_rgba(*col); ctx.fill()
    if part == 'back':
        sway = ch.get('_hair_sway', 0.0)
        def back():
            ctx.new_path(); ctx.move_to(-9, -10)
            ctx.curve_to(-20, -4, -22, 16, -25 + sway, 34); ctx.line_to(-20 + sway, 30); ctx.line_to(-23 + sway, 47)
            ctx.line_to(-16 + sway, 38); ctx.line_to(-14 + sway, 55); ctx.line_to(-9 + sway, 42); ctx.line_to(-4 + sway, 58)
            ctx.line_to(1 + sway, 44); ctx.line_to(6 + sway, 57); ctx.line_to(10 + sway, 41); ctx.line_to(15 + sway, 54)
            ctx.line_to(17 + sway, 37); ctx.line_to(24 + sway, 46); ctx.line_to(21 + sway, 30); ctx.line_to(26 + sway, 33)
            ctx.curve_to(22, 14, 21, -4, 9, -10); ctx.close_path()
        outlined(back, HAIR)
        ctx.set_source_rgba(*HAIRHI); ctx.set_line_width(0.8); ctx.set_line_cap(cairo.LINE_CAP_ROUND)
        for xx in (-17, -9, 9, 18):
            ctx.new_path(); ctx.move_to(xx * 0.7, 4); ctx.curve_to(xx * 0.9, 16, xx * 1.0 + sway * 0.5, 28, xx * 1.05 + sway, 38); ctx.stroke()
        ctx.restore(); return
    def face():
        ctx.new_path(); ctx.move_to(-8.4, -3); ctx.curve_to(-8.6, 4, -6, 9.2, 0.2, 11.2); ctx.curve_to(5.5, 9.4, 8.6, 4, 8.4, -3)
        ctx.curve_to(8, -10, -8, -10, -8.4, -3); ctx.close_path()
    outlined(face, SKIN)
    # visible (front-side) eye with purple iris
    ex, ey = -3.9, 1.6
    ctx.set_line_cap(cairo.LINE_CAP_ROUND); ctx.set_line_join(cairo.LINE_JOIN_ROUND)
    if expr in ('normal', 'annoyed', 'wide'):
        lid = {'normal': 0.0, 'annoyed': 0.7, 'wide': -0.6}[expr]
        ctx.new_path(); ctx.move_to(ex - 2.6, ey + lid); ctx.curve_to(ex - 1.4, ey - 1.4 + lid, ex + 1.6, ey - 1.4 + lid, ex + 2.6, ey + 0.2 + lid)
        ctx.curve_to(ex + 1.8, ey + 2.4, ex - 1.6, ey + 2.4, ex - 2.6, ey + lid); ctx.close_path()
        ctx.set_source_rgba(*C_WHITE); ctx.fill()
        ctx.new_path(); ctx.arc(ex + 0.1, ey + 0.8, 1.45, 0, 2 * math.pi); ctx.set_source_rgba(*hx('8a58bf')); ctx.fill()
        ctx.new_path(); ctx.arc(ex + 0.1, ey + 0.9, 0.7, 0, 2 * math.pi); ctx.set_source_rgba(*hx('2b1b3d')); ctx.fill()
        ctx.new_path(); ctx.arc(ex - 0.4, ey + 0.3, 0.35, 0, 2 * math.pi); ctx.set_source_rgba(*C_WHITE); ctx.fill()
        ctx.new_path(); ctx.move_to(ex - 3.0, ey + 0.4 + lid); ctx.curve_to(ex - 1.4, ey - 1.6 + lid, ex + 1.6, ey - 1.6 + lid, ex + 2.9, ey + lid)
        stroke(ctx, hx('1d1622'), 1.1)
        ctx.new_path(); ctx.move_to(ex - 3.0, ey + 0.4 + lid); ctx.line_to(ex - 3.7, ey + 1.4 + lid); stroke(ctx, hx('1d1622'), 0.6)
    elif expr == 'squint':
        ctx.new_path(); ctx.move_to(ex - 2.0, ey - 1.0); ctx.line_to(ex + 1.6, ey + 0.4); ctx.line_to(ex - 2.0, ey + 1.8); stroke(ctx, hx('1d1622'), 1.0)
    else:
        up = expr == 'pet'
        ctx.new_path(); ctx.move_to(ex - 2.6, ey + 0.6); ctx.curve_to(ex - 1.2, ey + (-0.8 if up else 1.8), ex + 1.2, ey + (-0.8 if up else 1.8), ex + 2.6, ey + 0.6)
        stroke(ctx, hx('1d1622'), 1.0)
    if expr == 'pet':
        blush(ctx, ex - 0.4, ey + 3.6, 2.2, 1.0, 0.5)
    # nose + mouth
    ctx.new_path(); ctx.move_to(-0.6, 4.2); ctx.line_to(-1.0, 5.4); stroke(ctx, hx('c79c88'), 0.6)
    ctx.new_path()
    if expr == 'wide':
        ctx.save(); ctx.translate(-1.2, 7.8); ctx.scale(1.0, 1.2); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore(); ctx.set_source_rgba(*hx('5a2a3a')); ctx.fill()
    elif expr == 'pet':
        ctx.move_to(-2.6, 7.4); ctx.curve_to(-1.6, 8.4, -0.4, 8.4, 0.6, 7.4); stroke(ctx, hx('6a3a44'), 0.75)
    else:
        ctx.move_to(-2.4, 7.9); ctx.line_to(0.2, 7.7); stroke(ctx, hx('6a3a44'), 0.7)
    # bangs covering the back-side eye + two little tufts on top
    def bangs():
        ctx.new_path(); ctx.move_to(-9.2, 2)
        ctx.curve_to(-11, -8, -6, -13.5, -1.5, -13.6); ctx.line_to(-2.4, -17.6); ctx.line_to(0.6, -13.8); ctx.line_to(2.6, -17.8)
        ctx.line_to(3.2, -13.2); ctx.curve_to(10, -12, 12, -5, 10.6, 6); ctx.line_to(11.4, 14); ctx.line_to(8.6, 9)
        ctx.curve_to(7.4, 11.5, 6.4, 13, 5.2, 14); ctx.curve_to(5.6, 8, 3.8, 2, -0.6, -1.4); ctx.line_to(-1.4, -6.8)
        ctx.line_to(-3.6, -2.4); ctx.line_to(-5.4, -6.2); ctx.line_to(-7.0, -1.4); ctx.close_path()
    outlined(bangs, HAIR)
    ctx.set_source_rgba(*HAIRHI); ctx.set_line_width(0.75); ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    for (a, b, cc, d) in (((-7, -9), (-4, -11.6), (0, -12), (3, -11)), ((5, -10), (8, -7), (9.2, -2), (9.2, 4))):
        ctx.new_path(); ctx.move_to(*a); ctx.curve_to(*b, *cc, *d); ctx.stroke()
    ctx.restore()

# ------------------------------------------------------------------ Yottsu's tail
def draw_tail(ctx, xf, R, phase, mode):
    ctx.save(); ctx.transform(xf.matrix())
    b = R(4.0, -3.0)
    sw = math.sin(phase) * 4
    if mode == 'hang':
        pts = [b, (b[0] + 8, b[1] + 10), (b[0] + 2 + sw, b[1] + 24), (b[0] + 6 + sw, b[1] + 34)]
    elif mode == 'sit':
        pts = [b, (b[0] + 10, b[1] + 6), (b[0] + 20 + sw * 0.5, b[1] + 9), (b[0] + 31 + sw * 0.5, b[1] + 7)]
    elif mode == 'up':
        pts = [b, (b[0] + 14, b[1] + 2), (b[0] + 20 + sw, b[1] - 14), (b[0] + 28 + sw, b[1] - 18)]
    else:
        pts = [b, (b[0] + 16, b[1] + 4), (b[0] + 18 + sw, b[1] + 26), (b[0] + 30 + sw * 0.6, b[1] + 30)]
    ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    for col, w in ((C_OUT, 3.4), (hx('4d4d58'), 1.5)):
        ctx.new_path(); ctx.move_to(*pts[0]); ctx.curve_to(*pts[1], *pts[2], *pts[3]); stroke(ctx, col, w)
    # spade tip
    tip = pts[3]; d = math.atan2(pts[3][1] - pts[2][1], pts[3][0] - pts[2][0])
    ctx.translate(*tip); ctx.rotate(d)
    ctx.new_path(); ctx.move_to(-0.8, 0); ctx.curve_to(0.5, -3.8, 3.0, -3.4, 5.6, 0); ctx.curve_to(3.0, 3.4, 0.5, 3.8, -0.8, 0)
    ctx.close_path(); ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL * 0.8); ctx.stroke_preserve()
    ctx.set_source_rgba(*hx('4d4d58')); ctx.fill()
    ctx.restore()

# ------------------------------------------------------------------ Mina's robe
SAKURA = [(-9, -26), (-11, -15), (-8, -6), (-12, 4), (-10, 14), (-13, 24), (-11, 33), (9, -25), (12, -14), (8, -5),
          (12, 6), (10, 16), (13, 26), (11, 35), (-6, 20), (6, 28)]

def flower(ctx, x, y, r, col, center):
    for i in range(5):
        a = i * 2 * math.pi / 5 - math.pi / 2
        ctx.save(); ctx.translate(x + math.cos(a) * r * 0.55, y + math.sin(a) * r * 0.55); ctx.rotate(a + math.pi / 2)
        ctx.scale(r * 0.42, r * 0.6); ctx.new_path(); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore()
        ctx.set_source_rgba(*col); ctx.fill()
    ctx.new_path(); ctx.arc(x, y, r * 0.22, 0, 2 * math.pi); ctx.set_source_rgba(*center); ctx.fill()

def hull(points):
    pts = sorted(set(points))
    if len(pts) < 3: return pts
    def cross(o, a, b): return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    lo, up = [], []
    for p in pts:
        while len(lo) >= 2 and cross(lo[-2], lo[-1], p) <= 0: lo.pop()
        lo.append(p)
    for p in reversed(pts):
        while len(up) >= 2 and cross(up[-2], up[-1], p) <= 0: up.pop()
        up.append(p)
    return lo[:-1] + up[:-1]

def path_poly(ctx, pts, smooth=False):
    ctx.new_path(); ctx.move_to(*pts[0])
    for p in pts[1:]: ctx.line_to(*p)
    ctx.close_path()

def draw_mina_body(ctx, ch, xf, R, legs, arms_draw_far, arms_draw_near, pose):
    th = ch['th']
    L = lambda x, y: R(x, y * th)
    HAORI, HAKAMA, TOP = hx('2d2633'), hx('563d63'), hx('efe5fb')
    ctx.save(); ctx.transform(xf.matrix())
    def fill_out(col, w=OL):
        ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * w); ctx.set_line_join(cairo.LINE_JOIN_ROUND)
        ctx.stroke_preserve(); ctx.set_source_rgba(*col); ctx.fill()
    # tabi + geta
    for (knee, ank) in legs:
        a = ank
        path_poly(ctx, [(a[0] + 2.4, a[1] - 2.2), (a[0] + 2.8, a[1] + 1.8), (a[0] - 6.4, a[1] + 1.8), (a[0] - 6.8, a[1] + 0.4), (a[0] - 2.0, a[1] - 2.4)])
        fill_out(hx('f4f2f6'), 0.8)
        path_poly(ctx, [(a[0] + 2.8, a[1] + 1.8), (a[0] + 2.8, a[1] + 4.6), (a[0] - 7.2, a[1] + 4.6), (a[0] - 7.2, a[1] + 1.8)])
        fill_out(hx('5b3a2c'), 0.8)
    # hakama: hull of the waist, knees and hem under the ankles
    pts = [L(-10.5, -8), L(10.5, -8), L(-11, -2), L(11, -2)]
    for (knee, ank) in legs:
        pts += [(knee[0] - 7, knee[1]), (knee[0] + 7, knee[1]), (ank[0] - 8.5, ank[1] + 1.4), (ank[0] + 7.5, ank[1] + 1.4)]
    hk = hull(pts)
    path_poly(ctx, hk); fill_out(HAKAMA)
    # pleats
    hem = sorted(hk, key=lambda p: -p[1])[:2]
    hx0 = min(p[0] for p in hk); hx1 = max(p[0] for p in hk); hy = max(p[1] for p in hk)
    ctx.set_source_rgba(*hx('3e2a49')); ctx.set_line_width(0.7); ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    for i in range(1, 6):
        t = i / 6
        top = L(-8 + 16 * t, -6)
        bot = (hx0 + (hx1 - hx0) * t, hy - 1.5)
        ctx.new_path(); ctx.move_to(*top); ctx.line_to(*bot); ctx.stroke()
    # lavender top + obi
    path_poly(ctx, [L(-6.5, -31), L(6.5, -31), L(7.5, -10), L(-7.5, -10)]); fill_out(TOP, 0.8)
    ctx.set_source_rgba(*hx('6b6078')); ctx.set_line_width(0.55)
    for xx in (-3, -1, 1, 3):
        ctx.new_path(); ctx.move_to(*L(xx, -23)); ctx.line_to(*L(xx * 1.05, -13)); ctx.stroke()
    path_poly(ctx, [L(-8.6, -12.5), L(8.6, -12.5), L(8.8, -5.5), L(-8.8, -5.5)]); fill_out(hx('c4a3dc'), 0.8)
    path_poly(ctx, [L(-8.0, -11.0), L(8.0, -11.0), L(8.0, -7.6), L(-8.0, -7.6)])
    ctx.set_source_rgba(*hx('f7f3fb')); ctx.fill()
    for i in range(5):
        cx_ = -6.4 + i * 3.2
        p = L(cx_, -8.6)
        ctx.new_path(); ctx.arc(p[0], p[1], 1.35, math.pi, 2 * math.pi); ctx.set_source_rgba(*hx('6b6078')); ctx.set_line_width(0.5); ctx.stroke()
    # haori: open coat, long panels down the sides
    hl = min(p[0] for p in hk); hr = max(p[0] for p in hk)
    hem_y = hy - 6
    for sgn in (-1, 1):
        outer_x = hl + 1.5 if sgn < 0 else hr - 1.5
        panel = [L(sgn * 3.0, -33.5), L(sgn * 9, -34.2), L(sgn * 13.5, -31), L(sgn * 14.0, -20),
                 (outer_x, hem_y), (outer_x - sgn * 9.5, hem_y + 1.0), L(sgn * 8.8, -4.0), L(sgn * 7.4, -12), L(sgn * 5.0, -24)]
        path_poly(ctx, panel)
        ctx.save(); fill_out(HAORI); ctx.restore()
        path_poly(ctx, panel); ctx.save(); ctx.clip()
        for (fx, fy) in SAKURA:
            if (fx < 0) != (sgn < 0): continue
            p = L(fx, fy) if fy < -4 else (L(fx, -4)[0] + (outer_x - L(sgn * 14, -4)[0]) * 0.6, L(0, -4)[1] + (fy + 4) * ((hem_y - L(0, -4)[1]) / 40.0))
            flower(ctx, p[0], p[1], 2.6, hx('9c54c6'), hx('e7c6f5'))
        for (fx, fy) in ((sgn * 10, -18), (sgn * 11, 10)):
            p = L(fx, fy)
            flower(ctx, p[0], p[1], 5.0, hx('3b3241', 0.9), hx('2d2633'))
        ctx.restore()
    # big lavender-grey collar
    for sgn in (-1, 1):
        path_poly(ctx, [L(sgn * 2.4, -35.5), L(sgn * 8.5, -35.0), L(sgn * 11.5, -31.5), L(sgn * 7.0, -27.0), L(sgn * 4.6, -22.5)])
        fill_out(hx('b9b2c8'), 0.8)
    ctx.restore()

def sleeve_arm(ctx, ch, xf, sh, a_up, a_fore, a_hand, near):
    """Mina's arm: a wide haori sleeve hanging from the forearm, with a pale hand peeking out."""
    UA, FA = 15.5, 13.5
    e = add(sh, u(a_up), UA); w = add(e, u(a_fore), FA)
    hand = add(w, u(a_hand), 2.6)
    ctx.save(); ctx.transform(xf.matrix())
    # sleeve outline: shoulder -> elbow -> wrist, plus a hanging drape below the forearm
    perp = lambda a: (math.cos(a + math.pi / 2), math.sin(a + math.pi / 2))
    p1 = perp(a_up); p2 = perp(a_fore)
    drape = 7.5
    pts = [add(sh, p1, 3.6), add(e, p1, 3.4), add(w, p2, 3.4), add(w, p2, -3.4),
           (w[0], w[1] + drape), ((e[0] + w[0]) / 2, max(e[1], w[1]) + drape + 1.5), add(e, p1, -3.6), add(sh, p1, -3.8)]
    pts = hull(pts)
    path_poly(ctx, pts)
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * OL); ctx.set_line_join(cairo.LINE_JOIN_ROUND); ctx.stroke_preserve()
    ctx.set_source_rgba(*hx('2d2633' if near else '251f2a')); ctx.fill()
    path_poly(ctx, pts); ctx.save(); ctx.clip()
    for k in (0.3, 0.7):
        p = ((e[0] * (1 - k) + w[0] * k), (e[1] * (1 - k) + w[1] * k) + 2.5)
        flower(ctx, p[0], p[1], 2.4, hx('9c54c6'), hx('e7c6f5'))
    ctx.restore()
    # white inner cuff + hand
    ctx.new_path(); ctx.arc(w[0], w[1], 2.4, 0, 2 * math.pi); ctx.set_source_rgba(*hx('f4f2f8')); ctx.fill()
    ctx.new_path(); ctx.save(); ctx.translate(*hand); ctx.rotate(a_hand); ctx.scale(3.0, 2.0); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore()
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(1.4); ctx.stroke_preserve(); ctx.set_source_rgba(*hx('f6dcc8')); ctx.fill()
    ctx.restore()

# ------------------------------------------------------------------ the whole character
HEADS.update(teen=draw_teen_head, yottsu=draw_yottsu_head)
LAST_HEAD = (60, 40)
LAST_HEAD_TOP = 20
LAST_JOINTS = {}
JOINT_ORDER = ('H', 'N', 'P', 'Ef', 'Wf', 'En', 'Wn', 'Kf', 'Af', 'Kn', 'An')
# coarse ragdoll layers (one rigid body each in the game): which fine part belongs to which
LAYER_OF = {'arm_far_u': 'arm_far', 'arm_far_l': 'arm_far', 'leg_far_u': 'leg_far', 'leg_far_l': 'leg_far',
            'leg_near_u': 'leg_near', 'leg_near_l': 'leg_near', 'arm_near_u': 'arm_near', 'arm_near_l': 'arm_near'}
LAYERS = ('torso', 'head', 'arm_far', 'arm_near', 'leg_far', 'leg_near')
def leg_len(ch): return ch.get('leg', (22.0, 22.0))

def head_metrics(ch):
    """(center y offset from neck top, extra above center for hair/horns, hit radius)"""
    k = ch['head']
    if k in HEAD_METRICS: return HEAD_METRICS[k]
    if k == 'clock': R = ch['clock']['R']; return (-R + 3.0, R, R)
    if k == 'teen': return (-13.0, 17.5 * TEEN_K, 13.5 * TEEN_K)
    if k == 'yottsu': return (-10.0, 31.5, 13.0)
    if k == 'mina': return (-10.0, 17.8, 13.0)

def render_pose(ch, pose, facing=-1, phase=0.0, only=None, canvas=None, offset=(0, 0)):
    """only: set of part names to draw (None = everything); canvas/offset: grid-unit canvas size and shift."""
    global LAST_HEAD, LAST_HEAD_TOP, LAST_JOINTS
    cw_, chh_ = canvas or (W, H)
    surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, int(cw_ * SS), int(chh_ * SS))
    ctx = cairo.Context(surf)
    ctx.scale(SS, SS)
    ctx.translate(*offset)
    want = lambda name: only is None or name in only or LAYER_OF.get(name) in only
    xf = Xf(facing, pose.get('rot', 0.0), pose.get('pivot', (60, 19)), ch.get('scale', 1.0))
    hip = pose['hip']; lean = pose.get('lean', 0.0); th = ch['th']
    if pose.get('hip_dy_ok', True):
        hip = (hip[0], hip[1] + ch.get('hip_dy', 0.0) * pose.get('hip_dy_k', 1.0))
    c_, s_ = math.cos(lean), math.sin(lean)
    R = lambda x, y: (hip[0] + x * c_ - y * s_, hip[1] + x * s_ + y * c_)
    shx, shy = ch['sh']; hjx, hjy = ch['hipj']
    tsx = ch.get('tsx', 1.0)
    sh_far, sh_near = R(-shx * tsx, shy * th), R(shx * tsx, shy * th)
    hip_far, hip_near = R(-hjx, hjy), R(hjx, hjy)
    sole = ch.get('sole', 5.0)

    def leg_joints(hp, spec):
        if 'ank' in spec:
            ank = (spec['ank'][0], spec['ank'][1] + (5.0 - sole))
            if ch['legs'] == 'digi':
                return digi_ik(hp, ank, spec.get('pref', None))
            k, a = solve_ik2(hp, ank, *leg_len(ch))
            return k, None, a
        k, hk, a = digi_fk(hp, spec['th'], spec['mt'], spec.get('sh', None))
        if ch['legs'] == 'digi':
            return k, hk, a
        a = (a[0], a[1] + (5.0 - sole))
        k, a2 = solve_ik2(hp, a, *leg_len(ch))
        return k, None, a2

    OUT = OUTFIT if ch.get('outfit') else None
    def leg_limb(hp, spec, part='all', side='far'):
        k, hk, a = leg_joints(hp, spec)
        if OUT: return OUT['leg'](ch, xf, hp, k, a, spec, part, side), k, a
        lb = Limb(xf)
        boot = spec.get('boot', 0.0)
        up_ok, lo_ok = part in ('all', 'upper'), part in ('all', 'lower')
        if ch['legs'] == 'digi':
            if up_ok: lb.cap(hp, DRAD[0], k, DRAD[1])
            if lo_ok:
                lb.cap(k, DRAD[2], hk, DRAD[3]); lb.cap(hk, DRAD[4], a, DRAD[5])
                lb.poly(rot_pts(BOOT_CW, a, boot, ch.get('boot_k', 1.0)))
        else:
            r = (3.2, 2.4, 1.6) if ch['arms'] == 'slim' else (3.7, 2.8, 1.9)
            if up_ok: lb.cap(hp, r[0], k, r[1])
            if lo_ok:
                lb.cap(k, r[1], a, r[2])
                lb.poly(rot_pts(ch['foot'], a, boot))
        return lb, k, a

    hm = head_metrics(ch)
    nt = ch['neck_top']
    hc = R(pose.get('head_dx', 0.0), nt + hm[0] + pose.get('head_dy', 0.0))
    tilt = pose.get('tilt', 0.0) + lean
    expr = pose.get('expr', 'normal')
    LAST_HEAD = xf(hc)
    LAST_HEAD_TOP = hm[1]

    def arm_limb(sh, spec, part='all', side='far'):
        if OUT: return OUT['arm'](ch, xf, sh, spec, part, side)
        lb = Limb(xf); add_arm(lb, ch, sh, *spec, part=part); return lb

    # ---- joint report (final coordinates, grid units), used to start a ragdoll from this frame
    UA_, FA_ = ARM_LEN[ch['arms']]
    J = {'H': hc, 'N': R(0, nt), 'P': R(0, 0)}
    for tag, shp, spec in (('f', sh_far, pose['arm_far']), ('n', sh_near, pose['arm_near'])):
        e_ = add(shp, u(spec[0]), UA_); J['E' + tag] = e_; J['W' + tag] = add(e_, u(spec[1]), FA_)
    for tag, hp_, spec in (('f', hip_far, pose['leg_far']), ('n', hip_near, pose['leg_near'])):
        k_, hk_, a_ = leg_joints(hp_, spec); J['K' + tag] = k_; J['A' + tag] = a_
    J['Sf'], J['Sn'], J['HPf'], J['HPn'] = sh_far, sh_near, hip_far, hip_near
    LAST_JOINTS = {k_: xf(v_) for k_, v_ in J.items()}

    tail_mode = pose.get('tail_mode', 'normal')
    if ch['legs'] == 'robe':
        legs = []
        for hp, spec in ((hip_far, pose['leg_far']), (hip_near, pose['leg_near'])):
            k, hk, a = leg_joints(hp, spec)
            legs.append((k, a))
        if want('head'): draw_mina_head(ctx, dict(ch, _hair_sway=pose.get('hair_sway', 0.0)), xf, hc, tilt, expr, 'back')
        near = lambda: sleeve_arm(ctx, ch, xf, sh_near, *pose['arm_near'][:3], near=True) if want('arm_near') else None
        if want('arm_far'): sleeve_arm(ctx, ch, xf, sh_far, *pose['arm_far'][:3], near=False)
        if want('torso'): draw_mina_body(ctx, ch, xf, R, legs, None, None, pose)
    else:
        if want('head') and ch['head'] in HEAD_BACK:
            HEADS[ch['head']](ctx, dict(ch, _hair_sway=pose.get('hair_sway', 0.0)), xf, hc, tilt, expr, part='back')
        if ch.get('tail') and want('torso'):
            draw_tail(ctx, xf, R, phase, tail_mode)
        if OUT and want('torso') and 'back' in OUT:
            OUT['back'](ctx, ch, xf, R, pose, phase, tail_mode)
        if only is None:
            arm_limb(sh_far, pose['arm_far']).draw(ctx, hx(ch['far']))
            lf, _, _ = leg_limb(hip_far, pose['leg_far']); lf.draw(ctx, hx(ch['far']))
            ln, kn, an = leg_limb(hip_near, pose['leg_near'], side='near'); ln.draw(ctx, hx(ch['near']))
        else:
            for nm, fn in (('arm_far_u', lambda: arm_limb(sh_far, pose['arm_far'], 'upper')), ('arm_far_l', lambda: arm_limb(sh_far, pose['arm_far'], 'lower')),
                           ('leg_far_u', lambda: leg_limb(hip_far, pose['leg_far'], 'upper')[0]), ('leg_far_l', lambda: leg_limb(hip_far, pose['leg_far'], 'lower')[0])):
                if want(nm): fn().draw(ctx, hx(ch['far']))
            for nm, fn in (('leg_near_u', lambda: leg_limb(hip_near, pose['leg_near'], 'upper', 'near')[0]), ('leg_near_l', lambda: leg_limb(hip_near, pose['leg_near'], 'lower', 'near')[0])):
                if want(nm): fn().draw(ctx, hx(ch['near']))
            _, kn, an = leg_limb(hip_near, pose['leg_near'], 'none', 'near')
        if ch['arms'] == 'slim' and only is None and not OUT:   # white rim light down her near leg
            ctx.save(); ctx.transform(xf.matrix())
            ctx.new_path(); hpn = hip_near
            ctx.move_to(hpn[0] + 2.6, hpn[1] + 2); ctx.curve_to(kn[0] + 3.6, kn[1] - 4, kn[0] + 2.4, kn[1] + 1, kn[0] + 2.2, kn[1] + 3)
            ctx.set_line_cap(cairo.LINE_CAP_ROUND); stroke(ctx, hx('e9e9f2', 0.85), 0.8)
            ctx.restore()
        if want('torso'):
            if OUT:
                OUT['torso'](ctx, ch, xf, R, pose, phase, dict(far=(hip_far,) + tuple(leg_joints(hip_far, pose['leg_far'])),
                                                                 near=(hip_near,) + tuple(leg_joints(hip_near, pose['leg_near']))))
            else: draw_torso(ctx, ch, xf, R, None)
    na = arm_limb(sh_near, pose['arm_near'], side='near') if ch['legs'] != 'robe' else None
    if only is not None and ch['legs'] != 'robe':
        for nm, part in (('arm_near_u', 'upper'), ('arm_near_l', 'lower')):
            if want(nm): arm_limb(sh_near, pose['arm_near'], part, 'near').draw(ctx, hx(ch['near']))
        if want('head'):
            if ch['head'] == 'clock': draw_clock_head(ctx, ch, xf, hc, tilt, expr)
            else: HEADS[ch['head']](ctx, ch, xf, hc, tilt, expr)
        surf.flush()
        return surf

    if ch['head'] == 'clock':
        if pose.get('arms_behind_head'):
            na.draw(ctx, hx(ch['near']))
            draw_clock_head(ctx, ch, xf, hc, tilt, expr)
        else:
            draw_clock_head(ctx, ch, xf, hc, tilt, expr)
            na.draw(ctx, hx(ch['near']))
    else:
        drawer = HEADS.get(ch['head'])
        if ch['head'] == 'mina':
            front = lambda: draw_mina_head(ctx, ch, xf, hc, tilt, expr, 'front') if want('head') else None
            if pose.get('arms_behind_head'):
                near(); front()
            else:
                front(); near()
        elif pose.get('arms_behind_head'):
            na.draw(ctx, hx(ch['near'])); drawer(ctx, ch, xf, hc, tilt, expr)
        else:
            drawer(ctx, ch, xf, hc, tilt, expr); na.draw(ctx, hx(ch['near']))

    if expr == 'pet' and only is None:
        c = LAST_HEAD; r = hm[2]
        k = pose.get('heart_phase', 0)
        for i, (dx, dy, sz) in enumerate(((-1.25, -0.55, 2.4), (1.2, -0.95, 1.9), (-0.7, -1.35, 1.5))):
            yy = c[1] + dy * r - k * 2.5 - i * 0.0
            heart(ctx, c[0] + dx * r, yy, sz, hx('ff6f91'))
    surf.flush()
    return surf
