import math
from render import D, GY

ANK_Y = GY - 5.0
HIP_Y = 101.6

def stand(expr='normal', breathe=0.0):
    return dict(
        hip=(60, HIP_Y + breathe), lean=D(-2), expr=expr,
        arm_far=(D(106), D(100), D(97), D(20), D(6)),
        arm_near=(D(76), D(81), D(85), D(20), D(-6)),
        leg_far=dict(ank=(51.5, ANK_Y)), leg_near=dict(ank=(64.5, ANK_Y)),
    )

def walk(i, n=6):
    p = i / n
    stride = 16.0
    legs = {}
    for name, off, hxp in (('far', 0.0, 54.4), ('near', 0.5, 65.6)):
        q = (p + off) % 1.0
        base = hxp - 2.5
        if q < 0.5:
            t = q / 0.5
            ax, ay, boot = base - stride / 2 + stride * t, ANK_Y, 0.0
        else:
            t = (q - 0.5) / 0.5
            ax = base + stride / 2 - stride * (0.5 - 0.5 * math.cos(math.pi * t))
            ay = ANK_Y - 5.0 * math.sin(math.pi * t)
            boot = D(-10) * math.sin(math.pi * t)
        legs[name] = dict(ank=(ax, ay), boot=boot)
    bob = -1.3 * abs(math.cos(2 * math.pi * p))
    sw = math.sin(2 * math.pi * p)
    return dict(
        hip=(60, HIP_Y + 1.0 + bob), lean=D(-5), expr='normal',
        arm_far=(D(105 - 7 * sw), D(99 - 12 * sw), D(96 - 14 * sw), D(20), D(6)),
        arm_near=(D(77 + 7 * sw), D(81 + 12 * sw), D(85 + 14 * sw), D(20), D(-6)),
        leg_far=legs['far'], leg_near=legs['near'], tilt=D(1.5) * sw, hair_sway=2.5 * sw,
    )

def sit(expr='normal'):
    return dict(
        hip=(70, GY - 10.0), lean=D(4), expr=expr, head_dy=0.5, tail_mode='sit', hip_dy_ok=False,
        arm_far=(D(118), D(160), D(150), D(18), D(18)),
        arm_near=(D(98), D(150), D(140), D(18), D(18)),
        leg_far=dict(th=D(212), sh=D(-150), mt=D(172)),
        leg_near=dict(th=D(204), sh=D(-146), mt=D(170)),
    )

def fall(k):
    a = 1 if k == 0 else -1
    return dict(
        hip=(60, 108), lean=D(3), expr='wide', arms_behind_head=True, tail_mode='up', hair_sway=-3 * a,
        arm_far=(D(-122 - 10 * a), D(-100 - 20 * a), D(-95 - 25 * a), D(28), D(0)),
        arm_near=(D(-58 + 10 * a), D(-80 + 20 * a), D(-85 + 25 * a), D(28), D(0)),
        leg_far=dict(th=D(118 + 8 * a), mt=D(105 + 10 * a)),
        leg_near=dict(th=D(104 - 8 * a), mt=D(96 - 10 * a)),
    )

def pop():
    return dict(
        hip=(60, 102), lean=D(-3), expr='wide', arms_behind_head=True, tail_mode='up',
        arm_far=(D(-140), D(-115), D(-105), D(26), D(0)),
        arm_near=(D(-40), D(-65), D(-75), D(26), D(0)),
        leg_far=dict(th=D(150), mt=D(120)), leg_near=dict(th=D(140), mt=D(112)),
    )

def land():
    return dict(
        hip=(60, HIP_Y + 7.0), lean=D(-12), expr='squint', head_dy=2.0, hip_dy_k=0.5,
        arm_far=(D(140), D(150), D(160), D(24), D(10)),
        arm_near=(D(40), D(30), D(20), D(24), D(-10)),
        leg_far=dict(ank=(46, ANK_Y), pref=D(140)), leg_near=dict(ank=(66, ANK_Y), pref=D(140)),
    )

def dangle(ang_deg, pivot_y):
    a = ang_deg / 15.0
    return dict(
        hip=(60, 101.5), lean=D(0), expr='annoyed', rot=D(ang_deg), pivot=(60, pivot_y), tail_mode='hang',
        hair_sway=-4 * a,
        arm_far=(D(104 + 6 * a), D(100 + 10 * a), D(98 + 12 * a), D(16), D(8)),
        arm_near=(D(78 + 6 * a), D(82 + 10 * a), D(86 + 12 * a), D(16), D(-8)),
        leg_far=dict(th=D(100 + 10 * a), mt=D(98 + 10 * a), sh=D(-118)),
        leg_near=dict(th=D(94 + 10 * a), mt=D(92 + 10 * a), sh=D(-118)),
    )

def wave(k):
    sw = 1 if k == 0 else -1
    p = stand()
    p['arm_near'] = (D(-28), D(-78 + 14 * sw), D(-80 + 22 * sw), D(26), D(0))
    return p

def surprised():
    p = stand('wide')
    p['hip'] = (60, HIP_Y - 1.0)
    p['arm_far'] = (D(130), D(-170), D(-150), D(26), D(0))
    p['arm_near'] = (D(50), D(-10), D(-30), D(26), D(0))
    return p

def pet(k):
    p = stand('pet', breathe=0.4 * k)
    p['tilt'] = D(6 if k == 0 else 2)
    p['arm_far'] = (D(100), D(62), D(50), D(18), D(10))
    p['arm_near'] = (D(80), D(118), D(130), D(18), D(-10))
    p['heart_phase'] = k
    return p

CLASP_FAR = (D(96), D(22), D(15), D(18), D(0))
CLASP_NEAR = (D(84), D(158), D(165), D(18), D(0))

def adjust(chkey, name, p):
    if chkey in ('clock', 'teen') and name in ('sit', 'sit_blink', 'sleep'):
        p['hip'] = (p['hip'][0] + 9, p['hip'][1])
    if chkey in ('clock', 'teen') and name in ('stand', 'stand_blink', 'idle2'):
        p['arm_far'] = (D(100), D(96), D(94), D(18), D(6))
        p['arm_near'] = (D(82), D(85), D(87), D(18), D(-6))
    if chkey == 'brandon' and name in ('stand', 'stand_blink', 'idle2'):
        p['arm_far'], p['arm_near'] = CLASP_FAR, CLASP_NEAR
        p['tilt'] = p.get('tilt', 0.0) + D(-5)
    if chkey == 'mina':
        if name.startswith(('stand', 'idle', 'walk', 'pet', 'sit', 'sleep')):
            p['arm_far'], p['arm_near'] = CLASP_FAR, CLASP_NEAR
        if name.startswith('wave'):
            p['arm_far'] = CLASP_FAR
    return p

def frame_list(chkey, facing=-1, pivot_y=19.0):
    F = [('stand', stand()), ('stand_blink', stand('blink')), ('idle2', stand(breathe=0.8))]
    for i in range(6):
        F.append((f'walk{i}', walk(i)))
    F += [('sit', sit()), ('sit_blink', sit('blink')), ('sleep', sit('sleep')),
          ('fall0', fall(0)), ('fall1', fall(1)), ('pop', pop()), ('land', land())]
    angs = (15, 7.5, 0, -7.5, -15) if facing < 0 else (-15, -7.5, 0, 7.5, 15)
    for i, a in enumerate(angs):
        F.append((f'dangle{i}', dangle(a, pivot_y)))
    F += [('wave0', wave(0)), ('wave1', wave(1)), ('surprised', surprised()), ('pet0', pet(0)), ('pet1', pet(1))]
    return [(n, adjust(chkey, n, p)) for n, p in F]

def phase_of(name):
    if name.startswith('walk'):
        return 2 * math.pi * int(name[4:]) / 6
    return {'idle2': 0.9, 'pet1': 0.6, 'wave1': 0.5}.get(name, 0.0)


def part_pose(chkey, sole=5.0, hipj=(5.6, -1.2)):
    """Neutral pose used to cut a character into ragdoll parts: torso upright, arms and legs hanging straight."""
    p = dict(hip=(60, HIP_Y), lean=0.0, expr='annoyed' if chkey == 'mina' else 'wide', tilt=0.0,
             arm_far=(D(90), D(90), D(90), D(18), D(0)), arm_near=(D(90), D(90), D(90), D(18), D(0)))
    if chkey in ('clock', 'teen'):
        p['leg_far'] = dict(th=D(90), sh=D(-120), mt=D(111.4))
        p['leg_near'] = dict(th=D(90), sh=D(-120), mt=D(111.4))
    else:
        for tag, sx in (('leg_far', -1), ('leg_near', 1)):
            p[tag] = dict(ank=(60 + sx * hipj[0], HIP_Y + hipj[1] + 43.6 - (5.0 - sole)))
    if chkey == 'mina':
        p = stand('annoyed'); p['arm_far'], p['arm_near'] = CLASP_FAR, CLASP_NEAR
    return p
