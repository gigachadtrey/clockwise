"""Accessory sprites, drawn for a reference head radius of 20 units (scaled to each character at runtime).

Every accessory has an anchor (the point that gets pinned to the character) and a kind:
  top    - anchor = bottom centre, sits on the top of the head
  center - anchor = head centre (ears, halo, headphones)
  side   - anchor = its middle, sits on the back side of the head (bow, flower)
  face   - anchor = between the eyes
  neck   - anchor = middle of the neck
Slots: head (top/center/side), face, neck.
"""
import math
import cairocffi as cairo
from render import hx, OL, C_OUT, flower, heart

RREF = 20.0
KIND = {'top': 0, 'center': 1, 'side': 2, 'face': 3, 'neck': 4}
SLOT = {'top': 0, 'center': 0, 'side': 0, 'face': 1, 'neck': 2}

def outlined(ctx, col, w=OL):
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(2 * w); ctx.set_line_join(cairo.LINE_JOIN_ROUND)
    ctx.stroke_preserve(); ctx.set_source_rgba(*col); ctx.fill()

def santa(ctx):
    ctx.new_path(); ctx.move_to(-17, -4); ctx.curve_to(-15, -22, -4, -34, 10, -36); ctx.curve_to(18, -37, 23, -33, 24, -27)
    ctx.curve_to(16, -30, 10, -26, 8, -20); ctx.curve_to(10, -14, 14, -8, 17, -4); ctx.close_path(); outlined(ctx, hx('d22f3c'))
    ctx.new_path(); ctx.move_to(-4, -26); ctx.curve_to(2, -31, 8, -32, 14, -32)
    ctx.set_source_rgba(*hx('f2707a', 0.8)); ctx.set_line_width(1.4); ctx.stroke()
    ctx.new_path(); ctx.arc(24, -27, 5.2, 0, 2 * math.pi); outlined(ctx, hx('f8f8fb'))
    rr(ctx, -21, -7, 42, 9, 4.5); outlined(ctx, hx('f8f8fb'))
    ctx.set_source_rgba(*hx('d7dbe6')); ctx.set_line_width(0.9)
    for x in range(-17, 20, 5):
        ctx.new_path(); ctx.arc(x, -2.4, 1.3, 0, 2 * math.pi); ctx.stroke()

def rr(ctx, x, y, w, h, r):
    ctx.new_path(); ctx.move_to(x + r, y); ctx.line_to(x + w - r, y); ctx.arc(x + w - r, y + r, r, -math.pi / 2, 0)
    ctx.line_to(x + w, y + h - r); ctx.arc(x + w - r, y + h - r, r, 0, math.pi / 2); ctx.line_to(x + r, y + h)
    ctx.arc(x + r, y + h - r, r, math.pi / 2, math.pi); ctx.line_to(x, y + r); ctx.arc(x + r, y + r, r, math.pi, 1.5 * math.pi); ctx.close_path()

def party(ctx):
    ctx.save(); ctx.rotate(math.radians(8))
    ctx.new_path(); ctx.move_to(-13, 0); ctx.line_to(13, 0); ctx.line_to(0, -36); ctx.close_path(); outlined(ctx, hx('5ec3f2'))
    ctx.new_path(); ctx.move_to(-13, 0); ctx.line_to(13, 0); ctx.line_to(0, -36); ctx.close_path(); ctx.save(); ctx.clip()
    for i, y in enumerate((-6, -16, -26)):
        ctx.new_path(); ctx.move_to(-20, y + 4); ctx.line_to(20, y - 4); ctx.line_to(20, y - 8); ctx.line_to(-20, y); ctx.close_path()
        ctx.set_source_rgba(*hx(('ff6fa8', 'ffd84a', 'a46bff')[i])); ctx.fill()
    ctx.restore()
    for (x, y, c) in ((-5, -10, 'ffffff'), (5, -19, 'ffffff'), (-2, -27, 'ffffff')):
        ctx.new_path(); ctx.arc(x, y, 1.3, 0, 2 * math.pi); ctx.set_source_rgba(*hx(c)); ctx.fill()
    for a in range(0, 360, 45):
        ctx.new_path(); ctx.move_to(0, -36); ctx.line_to(math.cos(math.radians(a)) * 5.5, -36 + math.sin(math.radians(a)) * 5.5)
        ctx.set_source_rgba(*hx('ffd84a')); ctx.set_line_width(2.2); ctx.set_line_cap(cairo.LINE_CAP_ROUND); ctx.stroke()
    ctx.restore()

def crown(ctx):
    pts = [(-17, 0), (-18, -20), (-10, -11), (-4, -24), (0, -13), (4, -24), (10, -11), (18, -20), (17, 0)]
    ctx.new_path(); ctx.move_to(*pts[0])
    for p in pts[1:]: ctx.line_to(*p)
    ctx.close_path(); outlined(ctx, hx('f5c542'))
    rr(ctx, -17.5, -6, 35, 6, 2); outlined(ctx, hx('e0a92a'), 0.8)
    for (x, c) in ((-10, 'e0405a'), (0, '4aa3ff'), (10, '3fcf8e')):
        ctx.new_path(); ctx.arc(x, -3, 2.0, 0, 2 * math.pi); outlined(ctx, hx(c), 0.6)
    for (x, y) in ((-18, -20), (-4, -24), (4, -24), (18, -20)):
        ctx.new_path(); ctx.arc(x, y, 1.8, 0, 2 * math.pi); outlined(ctx, hx('fff1b0'), 0.6)

def tophat(ctx):
    ctx.new_path(); ctx.save(); ctx.scale(24, 4.2); ctx.arc(0, -0.2, 1, 0, 2 * math.pi); ctx.restore(); outlined(ctx, hx('1c1c24'))
    rr(ctx, -14, -33, 28, 32, 3); outlined(ctx, hx('22222c'))
    ctx.new_path(); ctx.rectangle(-14, -10, 28, 6); ctx.set_source_rgba(*hx('c23a4a')); ctx.fill()
    ctx.new_path(); ctx.move_to(-9, -30); ctx.line_to(-9, -13); ctx.set_source_rgba(*hx('4a4a5c')); ctx.set_line_width(1.6); ctx.stroke()

def beanie(ctx):
    ctx.new_path(); ctx.move_to(-21, 4); ctx.curve_to(-22, -18, -10, -27, 0, -27); ctx.curve_to(10, -27, 22, -18, 21, 4); ctx.close_path()
    outlined(ctx, hx('3aa58e'))
    ctx.set_source_rgba(*hx('2c8571')); ctx.set_line_width(1.0)
    for x in range(-15, 17, 5):
        ctx.new_path(); ctx.move_to(x, -2); ctx.curve_to(x * 0.9, -12, x * 0.6, -20, x * 0.3, -24); ctx.stroke()
    rr(ctx, -22.5, -3, 45, 9, 3.5); outlined(ctx, hx('47c2a6'))
    ctx.set_source_rgba(*hx('2c8571')); ctx.set_line_width(1.0)
    for x in range(-19, 22, 4):
        ctx.new_path(); ctx.move_to(x, -1.5); ctx.line_to(x, 4.5); ctx.stroke()
    ctx.new_path(); ctx.arc(0, -29, 5.5, 0, 2 * math.pi); outlined(ctx, hx('f2f2f6'))

def flowercrown(ctx):
    ctx.new_path(); ctx.move_to(-21, 2); ctx.curve_to(-14, -6, 14, -6, 21, 2)
    ctx.set_source_rgba(*hx('4c8c4a')); ctx.set_line_width(2.2); ctx.stroke()
    cols = ['ffb3cf', 'fff1a6', 'c9b3ff', 'ffb3cf', 'a6e3ff', 'fff1a6', 'c9b3ff']
    for i, c in enumerate(cols):
        t = i / (len(cols) - 1)
        x = -20 + 40 * t; y = 2 - 7.5 * math.sin(math.pi * t)
        for k in range(5):
            a = k * 2 * math.pi / 5 - math.pi / 2
            ctx.new_path(); ctx.arc(x + math.cos(a) * 2.6, y + math.sin(a) * 2.6, 2.4, 0, 2 * math.pi); outlined(ctx, hx(c), 0.5)
        ctx.new_path(); ctx.arc(x, y, 1.4, 0, 2 * math.pi); ctx.set_source_rgba(*hx('f5b342')); ctx.fill()

def catears(ctx):
    for sx in (-1, 1):
        ctx.new_path(); ctx.move_to(sx * 4, -18); ctx.line_to(sx * 15, -35); ctx.line_to(sx * 19, -13); ctx.close_path(); outlined(ctx, hx('262632'))
        ctx.new_path(); ctx.move_to(sx * 7.5, -18.5); ctx.line_to(sx * 14.5, -30); ctx.line_to(sx * 16.5, -16); ctx.close_path()
        ctx.set_source_rgba(*hx('f29ab6')); ctx.fill()

def halo(ctx):
    for w, col in ((5.5, hx('fff3a8', 0.35)), (3.0, hx('f5c542')), (1.2, hx('fff8d0'))):
        ctx.new_path(); ctx.save(); ctx.translate(0, -31); ctx.scale(15, 4.2); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore()
        ctx.set_source_rgba(*col); ctx.set_line_width(w); ctx.stroke()

def headphones(ctx):
    ctx.new_path(); ctx.arc(0, -1, 22.5, math.radians(198), math.radians(342))
    ctx.set_source_rgba(*C_OUT); ctx.set_line_width(5.6); ctx.stroke()
    ctx.new_path(); ctx.arc(0, -1, 22.5, math.radians(198), math.radians(342))
    ctx.set_source_rgba(*hx('ff6f91')); ctx.set_line_width(3.4); ctx.stroke()
    for sx in (-1, 1):
        rr(ctx, sx * 22 - 5, -9, 10, 15, 4); outlined(ctx, hx('ff6f91'))
        rr(ctx, sx * 22 - 3, -6, 6, 9, 2.5); ctx.set_source_rgba(*hx('ffd1dd')); ctx.fill()

def bow(ctx):
    for sx in (-1, 1):
        ctx.new_path(); ctx.move_to(0, 0); ctx.curve_to(sx * 4, -9, sx * 13, -10, sx * 13, -2); ctx.curve_to(sx * 13, 6, sx * 4, 8, 0, 0)
        ctx.close_path(); outlined(ctx, hx('ff6f9f'))
        ctx.new_path(); ctx.move_to(sx * 2, -1); ctx.curve_to(sx * 5, -5, sx * 9, -6, sx * 10, -2)
        ctx.set_source_rgba(*hx('ffb3cc')); ctx.set_line_width(1.0); ctx.stroke()
    for sx in (-1, 1):
        ctx.new_path(); ctx.move_to(sx * 1.5, 2); ctx.line_to(sx * 6, 12); ctx.line_to(sx * 3, 11); ctx.line_to(sx * 0.5, 3); ctx.close_path()
        outlined(ctx, hx('ff6f9f'), 0.7)
    ctx.new_path(); ctx.arc(0, 0, 3.2, 0, 2 * math.pi); outlined(ctx, hx('e04f82'), 0.8)

def sakura(ctx):
    for k in range(5):
        a = k * 2 * math.pi / 5 - math.pi / 2
        ctx.save(); ctx.translate(math.cos(a) * 5, math.sin(a) * 5); ctx.rotate(a + math.pi / 2); ctx.scale(4.2, 5.6)
        ctx.new_path(); ctx.arc(0, 0, 1, 0, 2 * math.pi); ctx.restore()
        outlined(ctx, hx('ffb8d4'), 0.6)
    ctx.new_path(); ctx.arc(0, 0, 2.4, 0, 2 * math.pi); ctx.set_source_rgba(*hx('f06a9a')); ctx.fill()
    for k in range(5):
        a = k * 2 * math.pi / 5 - math.pi / 2 + math.pi / 5
        ctx.new_path(); ctx.arc(math.cos(a) * 3.6, math.sin(a) * 3.6, 0.7, 0, 2 * math.pi); ctx.set_source_rgba(*hx('ffe08a')); ctx.fill()

def sunglasses(ctx):
    for sx in (-1, 1):
        rr(ctx, sx * 9 - 6, -3.5, 12, 8, 3.2); outlined(ctx, hx('15151c'), 0.9)
        ctx.new_path(); ctx.move_to(sx * 9 - 3.5, -1.5); ctx.line_to(sx * 9 - 0.5, -1.5)
        ctx.set_source_rgba(*hx('6a7090')); ctx.set_line_width(1.0); ctx.set_line_cap(cairo.LINE_CAP_ROUND); ctx.stroke()
    ctx.new_path(); ctx.move_to(-3, -1.5); ctx.curve_to(-1, -3, 1, -3, 3, -1.5)
    ctx.set_source_rgba(*hx('15151c')); ctx.set_line_width(1.8); ctx.stroke()

def roundglasses(ctx):
    for sx in (-1, 1):
        ctx.new_path(); ctx.arc(sx * 9, 0, 5.6, 0, 2 * math.pi)
        ctx.set_source_rgba(*hx('cfe3ff', 0.25)); ctx.fill_preserve()
        ctx.set_source_rgba(*hx('7a5530')); ctx.set_line_width(1.5); ctx.stroke()
    ctx.new_path(); ctx.move_to(-3.4, -0.6); ctx.curve_to(-1.5, -2.2, 1.5, -2.2, 3.4, -0.6)
    ctx.set_source_rgba(*hx('7a5530')); ctx.set_line_width(1.4); ctx.stroke()

def scarf(ctx):
    rr(ctx, -12, -4, 24, 9, 4); outlined(ctx, hx('d23b47'))
    ctx.save(); rr(ctx, -12, -4, 24, 9, 4); ctx.clip()
    for x in range(-12, 14, 6):
        ctx.new_path(); ctx.rectangle(x, -5, 2.5, 12); ctx.set_source_rgba(*hx('f4f1ea')); ctx.fill()
    ctx.restore()
    ctx.new_path(); ctx.move_to(5, 2); ctx.line_to(12, 3); ctx.line_to(14, 22); ctx.line_to(7, 21); ctx.close_path(); outlined(ctx, hx('d23b47'))
    for y in (8, 14):
        ctx.new_path(); ctx.move_to(5.8 + (y - 2) * 0.06, y); ctx.line_to(12.6 + (y - 2) * 0.08, y + 0.4)
        ctx.set_source_rgba(*hx('f4f1ea')); ctx.set_line_width(2.2); ctx.stroke()
    for x in (7.6, 10, 12.4):
        ctx.new_path(); ctx.move_to(x, 21.5); ctx.line_to(x + 0.3, 24.5); ctx.set_source_rgba(*hx('d23b47')); ctx.set_line_width(1.0); ctx.stroke()

def bowtie(ctx):
    for sx in (-1, 1):
        ctx.new_path(); ctx.move_to(0, 0); ctx.line_to(sx * 10, -5.5); ctx.line_to(sx * 10, 5.5); ctx.close_path(); outlined(ctx, hx('c23a4a'))
    ctx.new_path(); ctx.arc(0, 0, 2.6, 0, 2 * math.pi); outlined(ctx, hx('9e2838'), 0.7)

# name, menu label, kind, draw function
ACCESSORIES = [
    ('santa', 'Santa hat', 'top', santa), ('party', 'Party hat', 'top', party), ('crown', 'Crown', 'top', crown),
    ('tophat', 'Top hat', 'top', tophat), ('beanie', 'Beanie', 'top', beanie), ('flowercrown', 'Flower crown', 'top', flowercrown),
    ('catears', 'Cat ears', 'center', catears), ('halo', 'Halo', 'center', halo), ('headphones', 'Headphones', 'center', headphones),
    ('bow', 'Bow', 'side', bow), ('flower', 'Flower', 'side', sakura),
    ('sunglasses', 'Sunglasses', 'face', sunglasses), ('roundglasses', 'Round glasses', 'face', roundglasses),
    ('scarf', 'Scarf', 'neck', scarf), ('bowtie', 'Bowtie', 'neck', bowtie),
]

def render_accessory(fn, ss=2):
    """Render around the anchor (0,0) on a generous canvas; returns (cairo surface, anchor px)."""
    span = 50
    surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, 2 * span * ss, 2 * span * ss)
    ctx = cairo.Context(surf)
    ctx.scale(ss, ss); ctx.translate(span, span)
    ctx.set_line_cap(cairo.LINE_CAP_ROUND); ctx.set_line_join(cairo.LINE_JOIN_ROUND)
    fn(ctx)
    surf.flush()
    return surf, (span * ss, span * ss)

# where accessories sit on each character (grid units): head radius, head top above head centre, eye line (+ = below centre)
FIT = {
    'clock':  dict(r=13.5, top=13.0, eye=-1.8),
    'teen':   dict(r=10.5, top=14.5, eye=0.6),
    'ccw':    dict(r=12.5, top=12.0, eye=-1.2),
    'mina':   dict(r=10.0, top=13.2, eye=1.6),
    'yottsu': dict(r=10.5, top=13.8, eye=3.0),
    'brandon': dict(r=10.5, top=15.5, eye=1.8),
    'gabrielle': dict(r=10.5, top=13.4, eye=1.6),
    'cici':   dict(r=11.0, top=10.2, eye=-0.6),
    'elia':   dict(r=10.5, top=13.4, eye=1.6),
    'noname': dict(r=10.5, top=14.4, eye=0.8),
}
