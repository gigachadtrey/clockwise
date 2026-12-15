"""Frames, ragdoll layers and accessories for every character set -> frames.h, frames_data.c (tables), frames_z.c (the compressed frames, for the Linux/test builds)
and Clockwise.dat (the same compressed frames, read by the Windows exe).

Per set: one raw-deflate blob of RLE words holding
  * every animation frame, both facings (with the light halo baked in),
  * the six ragdoll layers (torso, head, arm_far, arm_near, leg_far, leg_near) of the falling, sitting and
    standing poses, both facings (no halo: the game adds it per part),
plus metadata: head centres and 11 joints per frame (wounds, accessories), layer joints (neck, shoulders, hips)
for the jointed ragdoll, accessory fit."""
import struct, zlib, sys
import numpy as np
from PIL import Image, ImageFilter
import render as R, poses as P, accessories as AC
try:
    import newchars  # registers the extra characters (Brandon, Gabrielle, Cici, Elia, No Name)
    EXTRA = newchars.SETS
except ImportError:
    EXTRA = []

SETS = ['clock', 'teen', 'ccw', 'mina', 'yottsu'] + EXTRA
HALF_W = {'clock': 20, 'teen': 20, 'ccw': 16, 'mina': 24, 'yottsu': 18}
JOINTS = R.JOINT_ORDER
LAYERS = list(R.LAYERS)
LJOINTS = [('NECK', 'N'), ('SH_FAR', 'Sf'), ('SH_NEAR', 'Sn'), ('HIP_FAR', 'HPf'), ('HIP_NEAR', 'HPn')]
LAYER_POSES = ['fall0', 'sit', 'stand']

def add_halo(buf, w, h):
    px = np.frombuffer(buf, dtype=np.uint8).reshape(h, w, 4).astype(np.float32)
    a = Image.fromarray(px[:, :, 3].astype(np.uint8))
    halo = np.asarray(a.filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.GaussianBlur(0.8)), dtype=np.float32) / 255.0 * 0.42
    hc = np.array([236, 222, 206], dtype=np.float32)
    fa = px[:, :, 3:4] / 255.0
    out = px.copy()
    out[:, :, :3] = px[:, :, :3] + hc * halo[:, :, None] * (1 - fa)
    out[:, :, 3] = px[:, :, 3] + 255 * halo * (1 - fa[:, :, 0])
    return np.clip(out + 0.5, 0, 255).astype(np.uint8)

def rle(words):
    out, lit, i, n = [], [], 0, len(words)
    def flush():
        if lit: out.append(0x80000000 | len(lit)); out.extend(lit); lit.clear()
    while i < n:
        j = i
        while j < n and words[j] == words[i]: j += 1
        if j - i >= 3: flush(); out.append(j - i); out.append(words[i])
        else: lit.extend(words[i:j])
        i = j
    flush()
    return out

def head_metrics(ch):
    hm = R.head_metrics(ch); k = ch.get('scale', 1.0)
    return (hm[0], hm[1] * k, hm[2] * k)

def pivot_for(ch):
    hm = R.head_metrics(ch)
    return P.HIP_Y + ch.get('hip_dy', 0.0) + ch['neck_top'] + hm[0] - hm[1] - 0.5

def crop(px, pad=2):
    a = px[:, :, 3]
    ys, xs = np.where(a > 0)
    y0, y1 = max(0, ys.min() - pad), min(px.shape[0], ys.max() + 1 + pad)
    x0, x1 = max(0, xs.min() - pad), min(px.shape[1], xs.max() + 1 + pad)
    return px[y0:y1, x0:x1], x0, y0

def words_of(px):
    return list(np.ascontiguousarray(px).view('<u4').reshape(-1))

def raw_words(s):
    buf = bytes(s.get_data())
    return list(struct.unpack('<%dI' % (len(buf) // 4), buf))

def export_set(key):
    ch = R.CH[key]
    pv = pivot_for(ch)
    words, offs, heads, joints = [], [], [], []
    WW, HH = R.W * R.SS, R.H * R.SS
    for fc in (-1, 1):
        fo, hd, jt = [], [], []
        for n, p in P.frame_list(key, fc, pv):
            s = R.render_pose(ch, p, fc, P.phase_of(n))
            px = add_halo(bytes(s.get_data()), WW, HH)
            fo.append(len(words)); hd.append(R.LAST_HEAD)
            jt.append([R.LAST_JOINTS[j] for j in JOINTS])
            words.extend(rle(words_of(px)))
        offs.append(fo); heads.append(hd); joints.append(jt)
    # ---- ragdoll layers: [facing] falling, [2+facing] sitting, [4+facing] standing
    loffs, ljoints = [], []
    for pname in LAYER_POSES:
        for fc in (-1, 1):
            pose = [p for n, p in P.frame_list(key, fc, pv) if n == pname][0]
            lo = []
            for lay in LAYERS:
                s = R.render_pose(ch, pose, fc, P.phase_of(pname), only={lay})
                lo.append(len(words)); words.extend(rle(raw_words(s)))
            loffs.append(lo)
            ljoints.append([R.LAST_JOINTS[j] for _, j in LJOINTS])
    raw = struct.pack('<%dI' % len(words), *words)
    co = zlib.compressobj(9, zlib.DEFLATED, -15, 9)
    z = co.compress(raw) + co.flush()
    hm = head_metrics(ch)
    return dict(key=key, words=len(words), z=z, offs=offs, heads=heads, joints=joints, grab=pv, head_r=hm[2],
                head_top=hm[1], half_w=HALF_W.get(key, ch.get('half_w', 18)), loffs=loffs, ljoints=ljoints,
                rigid=ch.get('legs') == 'robe')

def main():
    only = sys.argv[1:]          # optional: export only these sets (for quick previews); default all
    names = [n for n, _ in P.frame_list('clock', -1)]
    meta = []
    for key in SETS:
        if only and key not in only: continue
        m = export_set(key); meta.append(m)
        print(key, 'words', m['words'], 'deflated', len(m['z']), flush=True)
    t10 = lambda v: int(round(v * 10))
    with open('frames.h', 'w') as f:
        f.write('/* generated by art/export.py */\n#pragma once\n#include <stddef.h>\n')
        f.write('#define CW_GRID_W %d\n#define CW_GRID_H %d\n#define CW_SS %d\n#define CW_GROUND_Y %d\n' % (R.W, R.H, R.SS, R.GY))
        f.write('#define RD_NJOINT %d\n' % len(JOINTS))
        f.write('enum {\n' + ''.join('    F_%s,\n' % n.upper() for n in names) + '    F_COUNT\n};\n')
        f.write('enum {\n' + ''.join('    SET_%s,\n' % m['key'].upper() for m in meta) + '    SET_COUNT\n};\n')
        f.write('/* joints per frame: H N P Ef Wf En Wn Kf Af Kn An  (head centre, neck top, pelvis, elbows, wrists, knees, ankles) */\n')
        f.write('enum { J_H, J_N, J_P, J_EF, J_WF, J_EN, J_WN, J_KF, J_AF, J_KN, J_AN };\n')
        f.write('/* ragdoll layers (one rigid body each), back to front */\nenum {\n' + ''.join('    L_%s,\n' % l.upper() for l in LAYERS) + '    L_COUNT\n};\n')
        f.write('/* layer joints: where the limbs hinge on the torso */\nenum {\n' + ''.join('    LJ_%s,\n' % n for n, _ in LJOINTS) + '    LJ_COUNT\n};\n')
        f.write('typedef struct {\n    unsigned int zoff, zlen, words;\n    unsigned int off[2][F_COUNT];\n'
                '    short head[2][F_COUNT][2];          /* head centre, grid units x10 */\n'
                '    short grab_y10, head_r10, head_top10, half_w;\n'
                '    short joint[2][F_COUNT][RD_NJOINT][2]; /* grid units x10 */\n'
                '    unsigned int loff[6][L_COUNT];       /* ragdoll layers: [facing] falling pose, [2+facing] sitting, [4+facing] standing */\n'
                '    short ljoint[6][LJ_COUNT][2];        /* neck, shoulders, hips of those poses, grid units x10 */\n'
                '    unsigned char rigid;                 /* one-piece body (Mina\'s robe): no separate legs */\n'
                '    short acc_r10, acc_top10, acc_eye10; /* accessory fit: head radius, head top above centre, eye line below centre */\n'
                '} FrameSet;\n')
        f.write('#define ACC_RREF %d\n' % int(AC.RREF))
        f.write('enum { ACC_TOP, ACC_CENTER, ACC_SIDE, ACC_FACE, ACC_NECK };\n')
        f.write('typedef struct { const wchar_t *name; unsigned char kind, slot; unsigned short w, h; short ax10, ay10; unsigned int off; } AccSprite;\n')
        f.write('#define ACC_COUNT %d\n' % len(AC.ACCESSORIES))
        f.write('extern const AccSprite cw_acc[ACC_COUNT];\nextern const unsigned int cw_accw[];\n')
        allz = b''.join(m['z'] for m in meta)
        f.write('extern const FrameSet cw_sets[SET_COUNT];\n')
        f.write('/* the compressed frames: frames_z.c (built into the Linux/test builds); the Windows exe reads them from Clockwise.dat */\n')
        f.write('extern const unsigned char *cw_z;\n#define CW_Z_LEN %du\n#define CW_Z_CRC 0x%08xu\n' % (len(allz), zlib.crc32(allz) & 0xffffffff))
    with open('frames_data.c', 'w') as f:
        f.write('/* generated by art/export.py */\n#include "frames.h"\n')
        f.write('const FrameSet cw_sets[SET_COUNT] = {\n')
        zoff = 0
        for m in meta:
            f.write('  { %d, %d, %d,\n' % (zoff, len(m['z']), m['words']))
            f.write('    {' + ','.join('{' + ','.join(str(o) for o in m['offs'][i]) + '}' for i in range(2)) + '},\n')
            f.write('    {' + ','.join('{' + ','.join('{%d,%d}' % (t10(h[0]), t10(h[1])) for h in m['heads'][i]) + '}' for i in range(2)) + '},\n')
            f.write('    %d, %d, %d, %d,\n' % (t10(m['grab']), t10(m['head_r']), t10(m['head_top']), m['half_w']))
            f.write('    {' + ','.join('{' + ','.join('{' + ','.join('{%d,%d}' % (t10(j[0]), t10(j[1])) for j in fr) + '}'
                                                         for fr in m['joints'][i]) + '}' for i in range(2)) + '},\n')
            f.write('    {' + ','.join('{' + ','.join(str(o) for o in m['loffs'][i]) + '}' for i in range(6)) + '},\n')
            f.write('    {' + ','.join('{' + ','.join('{%d,%d}' % (t10(j[0]), t10(j[1])) for j in m['ljoints'][i]) + '}' for i in range(6)) + '},\n')
            fit = AC.FIT[m['key']]
            f.write('    %d, %d, %d, %d },\n' % (1 if m['rigid'] else 0, t10(fit['r']), t10(fit['top']), t10(fit['eye'])))
            zoff += len(m['z'])
        f.write('};\n')
        accw, accs = [], []
        for name, label, kind, fn in AC.ACCESSORIES:
            s, anc = AC.render_accessory(fn)
            px = add_halo(bytes(s.get_data()), s.get_width(), s.get_height())
            px, x0, y0 = crop(px)
            accs.append((label, AC.KIND[kind], AC.SLOT[kind], px.shape[1], px.shape[0], anc[0] - x0, anc[1] - y0, len(accw)))
            accw.extend(rle(words_of(px)))
        f.write('const AccSprite cw_acc[ACC_COUNT] = {\n')
        for (label, kind, slot, w, h, ax, ay, off) in accs:
            f.write('  { L"%s", %d, %d, %d, %d, %d, %d, %d },\n' % (label, kind, slot, w, h, t10(ax), t10(ay), off))
        f.write('};\n')
        f.write('const unsigned int cw_accw[%d] = {\n' % len(accw))
        for i in range(0, len(accw), 12):
            f.write(','.join('0x%x' % w for w in accw[i:i + 12]) + ',\n')
        f.write('};\n')
    with open('frames_z.c', 'w') as f:
        f.write('/* generated by art/export.py: the compressed frames, built in (Linux, tests). Windows reads Clockwise.dat instead */\n#include "frames.h"\n')
        f.write('static const unsigned char cw_z_data[%d] = {\n' % len(allz))
        for i in range(0, len(allz), 24):
            f.write(','.join(str(b) for b in allz[i:i + 24]) + ',\n')
        f.write('};\nconst unsigned char *cw_z = cw_z_data;\n')
    with open('Clockwise.dat', 'wb') as f:          # what the Windows exe loads (keep it next to Clockwise.exe)
        f.write(b'CWDAT1\0\0' + struct.pack('<II', len(allz), zlib.crc32(allz) & 0xffffffff) + allz)
    print('total deflated bytes', len(allz))

if __name__ == '__main__':
    main()
